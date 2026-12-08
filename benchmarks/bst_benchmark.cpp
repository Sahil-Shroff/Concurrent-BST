#include "BinarySearchTree.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <mutex>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

struct Options {
    std::string version;
    std::string csvPath;
    std::string onlyWorkload;
    std::vector<int> threadCounts{1, 2, 4, 8};
    std::uint64_t operations = 1000000;
    std::uint64_t seed = 4313;
    int repeats = 5;
    int treeSize = 4096;
};

struct Operation {
    int key;
    int value;
    bool write;
};

struct Workload {
    const char* name;
    bool highContention;
    bool mixed;
};

struct Timing {
    Clock::time_point start;
    Clock::time_point finish;
};

const std::vector<Workload> workloads = {
    {"high_read", true, false},
    {"high_mixed", true, true},
    {"low_read", false, false},
    {"low_mixed", false, true},
};

std::vector<int> parseThreads(const std::string& value) {
    std::vector<int> result;
    std::size_t begin = 0;
    while (begin < value.size()) {
        const std::size_t end = value.find(',', begin);
        const std::string part = value.substr(begin, end - begin);
        const int count = std::stoi(part);
        if (count < 1) {
            throw std::invalid_argument("thread counts must be positive");
        }
        result.push_back(count);
        if (end == std::string::npos) {
            break;
        }
        begin = end + 1;
    }
    if (result.empty()) {
        throw std::invalid_argument("at least one thread count is required");
    }
    return result;
}

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help") {
            std::cout << "Usage: bst-benchmark --version LABEL --csv FILE [options]\n"
                         "  --threads 1,2,4,8\n"
                         "  --operations N   total operations per sample (default 1000000)\n"
                         "  --repeats N      samples per configuration (default 5)\n"
                         "  --tree-size N    preloaded keys (default 4096)\n"
                         "  --seed N         shared preload/workload seed (default 4313)\n"
                         "  --workload NAME  run only one workload\n";
            std::exit(0);
        }
        if (i + 1 >= argc) {
            throw std::invalid_argument("missing value for " + arg);
        }
        const std::string value = argv[++i];
        if (arg == "--version") {
            options.version = value;
        } else if (arg == "--csv") {
            options.csvPath = value;
        } else if (arg == "--threads") {
            options.threadCounts = parseThreads(value);
        } else if (arg == "--operations") {
            options.operations = std::stoull(value);
        } else if (arg == "--repeats") {
            options.repeats = std::stoi(value);
        } else if (arg == "--tree-size") {
            options.treeSize = std::stoi(value);
        } else if (arg == "--seed") {
            options.seed = std::stoull(value);
        } else if (arg == "--workload") {
            options.onlyWorkload = value;
        } else {
            throw std::invalid_argument("unknown option: " + arg);
        }
    }

    if (options.version.empty() || options.csvPath.empty()) {
        throw std::invalid_argument("--version and --csv are required");
    }
    if (options.operations == 0 || options.repeats < 1 || options.treeSize < 2) {
        throw std::invalid_argument("operations/repeats must be positive and tree-size must be at least 2");
    }
    for (const int count : options.threadCounts) {
        if (options.operations < static_cast<std::uint64_t>(count)) {
            throw std::invalid_argument("operations must be at least the largest thread count");
        }
    }
    if (!options.onlyWorkload.empty() &&
        std::none_of(workloads.begin(), workloads.end(), [&](const Workload& workload) {
            return options.onlyWorkload == workload.name;
        })) {
        throw std::invalid_argument("unknown workload: " + options.onlyWorkload);
    }
    return options;
}

void collectDepths(TreeNode<int, int>* node, int depth,
                   std::vector<std::pair<int, int>>& depths) {
    if (node == nullptr) {
        return;
    }
    depths.emplace_back(depth, node->key);
    collectDepths(node->leftChild, depth + 1, depths);
    collectDepths(node->rightChild, depth + 1, depths);
}

std::pair<int, int> chooseHotKey(TreeNode<int, int>* root) {
    std::vector<std::pair<int, int>> depths;
    collectDepths(root, 0, depths);
    std::sort(depths.begin(), depths.end());
    return depths[depths.size() / 2];
}

std::uint64_t mixedSeed(std::uint64_t seed, std::uint64_t value) {
    value += 0x9e3779b97f4a7c15ULL;
    value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
    value ^= value >> 31;
    return seed ^ value;
}

std::vector<Operation> makeOperations(const Workload& workload, int workerIndex,
                                      int threadCount, std::uint64_t firstOperation,
                                      std::uint64_t count, int treeSize, int hotKey,
                                      int repeat, std::uint64_t seed) {
    const std::uint64_t workloadIndex = static_cast<std::uint64_t>(
        std::find_if(workloads.begin(), workloads.end(), [&](const Workload& candidate) {
            return candidate.name == std::string(workload.name);
        }) - workloads.begin());
    std::uint64_t randomSeed = mixedSeed(seed, workloadIndex + 1);
    randomSeed = mixedSeed(randomSeed, static_cast<std::uint64_t>(threadCount));
    randomSeed = mixedSeed(randomSeed, static_cast<std::uint64_t>(repeat + 1));
    randomSeed = mixedSeed(randomSeed, static_cast<std::uint64_t>(workerIndex + 1));
    std::mt19937_64 random(randomSeed);
    std::uniform_int_distribution<int> keyDistribution(0, treeSize - 1);

    std::vector<Operation> operations;
    operations.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t offset = 0; offset < count; ++offset) {
        const std::uint64_t globalIndex = firstOperation + offset;
        const int key = workload.highContention ? hotKey : keyDistribution(random);
        const bool write = workload.mixed && globalIndex % 10 == 9;
        const int value = static_cast<int>(globalIndex % static_cast<std::uint64_t>(
            std::numeric_limits<int>::max()));
        operations.push_back({key, value, write});
    }
    return operations;
}

void writeHeaderIfNeeded(const std::string& csvPath) {
    std::ifstream existing(csvPath);
    const bool empty = !existing.good() || existing.peek() == std::ifstream::traits_type::eof();
    existing.close();
    if (empty) {
        std::ofstream output(csvPath, std::ios::app);
        if (!output) {
            throw std::runtime_error("cannot open CSV output: " + csvPath);
        }
        output << "version,workload,threads,repeat,operations,seconds,throughput,tree_size,hot_key,hot_depth,errors,checksum,seed\n";
    }
}

void runSample(const Options& options, const Workload& workload,
               int threadCount, int repeat, std::ofstream& csv) {
    BinarySearchTree<int, int> tree;
    std::vector<int> keys(static_cast<std::size_t>(options.treeSize));
    for (int key = 0; key < options.treeSize; ++key) {
        keys[static_cast<std::size_t>(key)] = key;
    }
    std::mt19937_64 preloadRandom(options.seed);
    std::shuffle(keys.begin(), keys.end(), preloadRandom);
    for (const int key : keys) {
        if (!tree.put(key, key)) {
            throw std::runtime_error("failed to preload key " + std::to_string(key));
        }
    }

    const std::pair<int, int> hot = chooseHotKey(tree.root);
    std::vector<std::vector<Operation>> operations(static_cast<std::size_t>(threadCount));
    std::uint64_t firstOperation = 0;
    const std::uint64_t baseCount = options.operations / static_cast<std::uint64_t>(threadCount);
    const std::uint64_t remainder = options.operations % static_cast<std::uint64_t>(threadCount);
    for (int workerIndex = 0; workerIndex < threadCount; ++workerIndex) {
        const std::uint64_t count = baseCount +
            (static_cast<std::uint64_t>(workerIndex) < remainder ? 1 : 0);
        operations[static_cast<std::size_t>(workerIndex)] = makeOperations(
            workload, workerIndex, threadCount, firstOperation, count,
            options.treeSize, hot.second, repeat, options.seed);
        firstOperation += count;
    }

    std::mutex gateMutex;
    std::condition_variable gateCondition;
    int readyWorkers = 0;
    bool startWorkers = false;
    std::atomic<std::uint64_t> errors{0};
    std::vector<Timing> timings(static_cast<std::size_t>(threadCount));
    std::vector<std::uint64_t> checksums(static_cast<std::size_t>(threadCount), 0);
    std::vector<std::thread> workers;
    workers.reserve(static_cast<std::size_t>(threadCount));

    for (int workerIndex = 0; workerIndex < threadCount; ++workerIndex) {
        workers.emplace_back([&, workerIndex]() {
            {
                std::unique_lock<std::mutex> lock(gateMutex);
                ++readyWorkers;
                gateCondition.notify_all();
                gateCondition.wait(lock, [&]() { return startWorkers; });
            }

            Timing& timing = timings[static_cast<std::size_t>(workerIndex)];
            timing.start = Clock::now();
            std::uint64_t checksum = 0;
            for (const Operation& operation : operations[static_cast<std::size_t>(workerIndex)]) {
                if (operation.write) {
                    if (!tree.put(operation.key, operation.value)) {
                        errors.fetch_add(1, std::memory_order_relaxed);
                    }
                    checksum += static_cast<std::uint64_t>(operation.key) +
                                static_cast<std::uint64_t>(operation.value);
                } else {
                    int value = -1;
                    if (!tree.get(operation.key, value)) {
                        errors.fetch_add(1, std::memory_order_relaxed);
                    } else {
                        checksum += static_cast<std::uint64_t>(operation.key) +
                                    static_cast<std::uint64_t>(value);
                    }
                }
            }
            timing.finish = Clock::now();
            checksums[static_cast<std::size_t>(workerIndex)] = checksum;
        });
    }

    {
        std::unique_lock<std::mutex> lock(gateMutex);
        gateCondition.wait(lock, [&]() { return readyWorkers == threadCount; });
        startWorkers = true;
    }
    gateCondition.notify_all();

    for (std::thread& worker : workers) {
        worker.join();
    }

    Clock::time_point firstStart = timings.front().start;
    Clock::time_point lastFinish = timings.front().finish;
    for (const Timing& timing : timings) {
        firstStart = std::min(firstStart, timing.start);
        lastFinish = std::max(lastFinish, timing.finish);
    }
    const double seconds = std::chrono::duration<double>(lastFinish - firstStart).count();
    const double throughput = static_cast<double>(options.operations) / seconds;
    std::uint64_t checksum = 0;
    for (const std::uint64_t workerChecksum : checksums) {
        checksum += workerChecksum;
    }
    const std::uint64_t errorCount = errors.load(std::memory_order_relaxed);

    csv << options.version << ',' << workload.name << ',' << threadCount << ',' << repeat << ','
        << options.operations << ',' << std::setprecision(17) << seconds << ',' << throughput << ','
        << options.treeSize << ',' << hot.second << ',' << hot.first << ',' << errorCount << ','
        << checksum << ',' << options.seed << '\n';
    csv.flush();

    std::cout << options.version << ' ' << workload.name << " threads=" << threadCount
              << " repeat=" << repeat << " ops=" << options.operations
              << " seconds=" << seconds << " throughput=" << throughput
              << " hot_key=" << hot.second << " hot_depth=" << hot.first
              << " errors=" << errorCount << '\n';
    if (errorCount != 0) {
        throw std::runtime_error("operation failures occurred; sample was recorded with errors");
    }
}

} // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        writeHeaderIfNeeded(options.csvPath);
        std::ofstream csv(options.csvPath, std::ios::app);
        if (!csv) {
            throw std::runtime_error("cannot open CSV output: " + options.csvPath);
        }

        for (const Workload& workload : workloads) {
            if (!options.onlyWorkload.empty() && options.onlyWorkload != workload.name) {
                continue;
            }
            for (const int threadCount : options.threadCounts) {
                for (int repeat = 1; repeat <= options.repeats; ++repeat) {
                    runSample(options, workload, threadCount, repeat, csv);
                }
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "benchmark error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
