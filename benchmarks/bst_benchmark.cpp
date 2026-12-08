#include "BinarySearchTree.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

struct Operation {
    int key;
    int value;
    bool write;
};

struct Workload {
    const char* name;
    bool hotKey;
    bool mixed;
    int seedOffset;
};

const Workload workloads[] = {
    {"high_read", true, false, 1},
    {"high_mixed", true, true, 2},
    {"low_read", false, false, 3},
    {"low_mixed", false, true, 4},
};

// Turn a comma-separated list such as "1,2,4,8" into thread counts.
std::vector<int> parseThreads(const std::string& text) {
    std::vector<int> threads;
    std::stringstream input(text);
    std::string part;
    while (std::getline(input, part, ',')) {
        threads.push_back(std::stoi(part));
    }
    return threads;
}

// Collect each key with its depth so the hot key can be chosen from the middle.
void collectDepths(TreeNode<int, int>* node, int depth,
                   std::vector<std::pair<int, int>>& nodes) {
    if (node == nullptr) {
        return;
    }
    nodes.emplace_back(depth, node->key);
    collectDepths(node->leftChild, depth + 1, nodes);
    collectDepths(node->rightChild, depth + 1, nodes);
}

// Pick an existing key near the middle of the tree's depth distribution.
std::pair<int, int> findHotKey(TreeNode<int, int>* root) {
    std::vector<std::pair<int, int>> nodes;
    collectDepths(root, 0, nodes);
    std::sort(nodes.begin(), nodes.end());
    return nodes[nodes.size() / 2];
}

// Build one worker's operations before timing starts.
std::vector<Operation> makeOperations(const Workload& workload, int worker,
                                      int threadCount, int repeat,
                                      std::uint64_t firstOperation,
                                      std::uint64_t count, int treeSize,
                                      int hotKey, std::uint64_t seed) {
    const std::uint64_t randomSeed = seed + workload.seedOffset * 100000ULL +
        static_cast<std::uint64_t>(repeat * 100 + worker * 10 + threadCount);
    std::mt19937_64 random(randomSeed);
    std::uniform_int_distribution<int> pickKey(0, treeSize - 1);

    std::vector<Operation> operations;
    operations.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t offset = 0; offset < count; ++offset) {
        const std::uint64_t index = firstOperation + offset;
        const int key = workload.hotKey ? hotKey : pickKey(random);
        const bool write = workload.mixed && index % 10 == 9;
        const int value = static_cast<int>(index % 1000000000ULL);
        operations.push_back({key, value, write});
    }
    return operations;
}

// Add the CSV column names if the output file is new or empty.
void writeCsvHeader(const std::string& path) {
    std::ifstream input(path);
    const bool empty = !input || input.peek() == std::ifstream::traits_type::eof();
    input.close();
    if (empty) {
        std::ofstream output(path, std::ios::app);
        output << "version,workload,threads,repeat,operations,seconds,throughput,tree_size,hot_key,hot_depth,errors,checksum,seed\n";
    }
}

// Preload one tree, release the workers together, and record a single sample.
void runSample(const std::string& version, const std::string& csvPath,
               const Workload& workload, int threadCount, int repeat,
               std::uint64_t operationCount, int treeSize, std::uint64_t seed) {
    BinarySearchTree<int, int> tree;
    std::vector<int> keys(static_cast<std::size_t>(treeSize));
    for (int key = 0; key < treeSize; ++key) {
        keys[static_cast<std::size_t>(key)] = key;
    }
    std::mt19937_64 preloadRandom(seed);
    std::shuffle(keys.begin(), keys.end(), preloadRandom);
    for (int key : keys) {
        tree.put(key, key);
    }

    const std::pair<int, int> hot = findHotKey(tree.root);
    std::vector<std::vector<Operation>> operations(static_cast<std::size_t>(threadCount));
    std::uint64_t firstOperation = 0;
    const std::uint64_t baseCount = operationCount / static_cast<std::uint64_t>(threadCount);
    const std::uint64_t extra = operationCount % static_cast<std::uint64_t>(threadCount);
    for (int worker = 0; worker < threadCount; ++worker) {
        const std::uint64_t count = baseCount + (worker < static_cast<int>(extra) ? 1 : 0);
        operations[static_cast<std::size_t>(worker)] = makeOperations(
            workload, worker, threadCount, repeat, firstOperation, count,
            treeSize, hot.second, seed);
        firstOperation += count;
    }

    std::atomic<int> ready{0};
    std::atomic<bool> start{false};
    std::atomic<std::uint64_t> errors{0};
    std::vector<std::uint64_t> checksums(static_cast<std::size_t>(threadCount), 0);
    std::vector<std::chrono::steady_clock::time_point> starts(static_cast<std::size_t>(threadCount));
    std::vector<std::chrono::steady_clock::time_point> finishes(static_cast<std::size_t>(threadCount));
    std::vector<std::thread> workers;

    for (int worker = 0; worker < threadCount; ++worker) {
        workers.emplace_back([&, worker]() {
            ready.fetch_add(1);
            while (!start.load()) {
                std::this_thread::yield();
            }

            starts[static_cast<std::size_t>(worker)] = std::chrono::steady_clock::now();
            std::uint64_t checksum = 0;
            for (const Operation& operation : operations[static_cast<std::size_t>(worker)]) {
                if (operation.write) {
                    if (!tree.put(operation.key, operation.value)) {
                        ++errors;
                    }
                    checksum += static_cast<std::uint64_t>(operation.value);
                } else {
                    int value = -1;
                    if (!tree.get(operation.key, value)) {
                        ++errors;
                    } else {
                        checksum += static_cast<std::uint64_t>(value);
                    }
                }
            }
            checksums[static_cast<std::size_t>(worker)] = checksum;
            finishes[static_cast<std::size_t>(worker)] = std::chrono::steady_clock::now();
        });
    }

    while (ready.load() != threadCount) {
        std::this_thread::yield();
    }
    start.store(true);
    for (std::thread& worker : workers) {
        worker.join();
    }

    const auto firstStart = *std::min_element(starts.begin(), starts.end());
    const auto lastFinish = *std::max_element(finishes.begin(), finishes.end());
    const double seconds = std::chrono::duration<double>(lastFinish - firstStart).count();
    const double throughput = static_cast<double>(operationCount) / seconds;
    std::uint64_t checksum = 0;
    for (std::uint64_t value : checksums) {
        checksum += value;
    }

    std::ofstream output(csvPath, std::ios::app);
    output << version << ',' << workload.name << ',' << threadCount << ',' << repeat << ','
           << operationCount << ',' << seconds << ',' << throughput << ',' << treeSize << ','
           << hot.second << ',' << hot.first << ',' << errors.load() << ',' << checksum << ','
           << seed << '\n';
    std::cout << version << ' ' << workload.name << " threads=" << threadCount
              << " repeat=" << repeat << " throughput=" << throughput
              << " errors=" << errors.load() << '\n';
}

} // namespace

// Run one workload across the requested thread counts and repeats.
int main(int argc, char** argv) {
    if (argc != 9) {
        std::cerr << "Usage: bst-benchmark VERSION CSV THREADS OPS REPEATS TREE_SIZE SEED WORKLOAD\n";
        return 2;
    }

    const std::string workloadName = argv[8];
    const Workload* selectedWorkload = nullptr;
    for (const Workload& workload : workloads) {
        if (workloadName == workload.name) {
            selectedWorkload = &workload;
            break;
        }
    }
    if (selectedWorkload == nullptr) {
        std::cerr << "Unknown workload: " << workloadName << '\n';
        return 2;
    }

    const std::string version = argv[1];
    const std::string csvPath = argv[2];
    const std::vector<int> threadCounts = parseThreads(argv[3]);
    const std::uint64_t operationCount = std::stoull(argv[4]);
    const int repeats = std::stoi(argv[5]);
    const int treeSize = std::stoi(argv[6]);
    const std::uint64_t seed = std::stoull(argv[7]);

    writeCsvHeader(csvPath);
    for (int threadCount : threadCounts) {
        for (int repeat = 1; repeat <= repeats; ++repeat) {
            runSample(version, csvPath, *selectedWorkload, threadCount, repeat,
                      operationCount, treeSize, seed);
        }
    }
    return 0;
}
