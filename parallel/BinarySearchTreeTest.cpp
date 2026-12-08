#include <gtest/gtest.h>
#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "BinarySearchTree.h"

TEST(BinarySearchTreeTest, PutGetAndUpdate) {
    BinarySearchTree<int, std::string> bst;
        /*
                5
             / \
            3   7
        */
    EXPECT_TRUE(bst.put(5, "five"));
    EXPECT_TRUE(bst.put(3, "three"));
    EXPECT_TRUE(bst.put(7, "seven"));
    EXPECT_TRUE(bst.put(5, "FIVE"));

    std::string value;
    EXPECT_TRUE(bst.get(5, value));
    EXPECT_EQ(value, "FIVE");

    EXPECT_TRUE(bst.get(3, value));
    EXPECT_EQ(value, "three");

    EXPECT_TRUE(bst.get(7, value));
    EXPECT_EQ(value, "seven");

    EXPECT_FALSE(bst.get(10, value));
}

TEST(BinarySearchTreeTest, Range) {
    BinarySearchTree<int, std::string> bst;
        /*
                        5
                    /   \
                 3     7
                / \   / \
             2   4 6   8
        */
    bst.put(5, "five");
    bst.put(3, "three");
    bst.put(7, "seven");
    bst.put(2, "two");
    bst.put(4, "four");
    bst.put(6, "six");
    bst.put(8, "eight");

    std::vector<std::pair<int, std::string>> expected = {
        {3, "three"},
        {4, "four"},
        {5, "five"},
        {6, "six"},
        {7, "seven"}
    };

    EXPECT_EQ(bst.range(3, 7), expected);
    EXPECT_TRUE(bst.range(9, 3).empty());
}

TEST(BinarySearchTreeTest, Delete) {
    BinarySearchTree<int, std::string> bst;
    /*
          10
         /  \
        5    20
            /  \
           15  25
          /
         12
    */
    bst.put(10, "ten");
    bst.put(5, "five");
    bst.put(20, "twenty");
    bst.put(15, "fifteen");
    bst.put(25, "twenty-five");
    bst.put(12, "twelve");

    EXPECT_TRUE(bst.del(5));
    EXPECT_TRUE(bst.del(15));
    EXPECT_TRUE(bst.del(10));

    std::string value;
    EXPECT_FALSE(bst.get(5, value));
    EXPECT_FALSE(bst.get(15, value));
    EXPECT_FALSE(bst.get(10, value));
    EXPECT_TRUE(bst.get(12, value));
    EXPECT_EQ(value, "twelve");
    EXPECT_TRUE(bst.get(20, value));
    EXPECT_TRUE(bst.get(25, value));
}

TEST(BinarySearchTreeTest, DeleteMissingKey) {
    BinarySearchTree<int, std::string> bst;
        /*
                5
             / \
            3   7
        */
    bst.put(5, "five");
    bst.put(3, "three");
    bst.put(7, "seven");

    EXPECT_FALSE(bst.del(4));
    EXPECT_EQ(bst.range(0, 10),
              (std::vector<std::pair<int, std::string>>{
                  {3, "three"}, {5, "five"}, {7, "seven"}}));
}

TEST(BinarySearchTreeTest, ConcurrentInsert) {
    BinarySearchTree<int, int> bst;
    // Shape varies with thread scheduling.
    const int numThreads = 6;
    const int keysPerThread = 100;
    std::atomic<bool> start(false);
    std::atomic<int> failures(0);
    std::vector<std::thread> workers;

    for (int workerIndex = 0; workerIndex < numThreads; ++workerIndex) {
        workers.emplace_back([&, workerIndex]() {
            while (!start.load()) {
                std::this_thread::yield();
            }
            for (int keyOffset = 0; keyOffset < keysPerThread; ++keyOffset) {
                const int key = workerIndex * keysPerThread + keyOffset;
                if (!bst.put(key, key * 10)) {
                    ++failures;
                }
            }
        });
    }

    start.store(true);
    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(failures.load(), 0);
    for (int key = 0; key < numThreads * keysPerThread; ++key) {
        int value = -1;
        if (!bst.get(key, value)) {
            ADD_FAILURE() << "Missing key " << key;
            continue;
        }
        EXPECT_EQ(value, key * 10);
    }
    EXPECT_EQ(bst.range(0, numThreads * keysPerThread - 1).size(),
              static_cast<size_t>(numThreads * keysPerThread));
}

TEST(BinarySearchTreeTest, ConcurrentGet) {
    BinarySearchTree<int, int> bst;
    // Ascending insertion order creates a right-skewed tree: 0 -> 1 -> ... -> 99.
    const int keyCount = 100;
    const int numThreads = 8;
    std::atomic<int> failures(0);
    std::vector<std::thread> workers;

    for (int key = 0; key < keyCount; ++key) {
        ASSERT_TRUE(bst.put(key, key + 1));
    }

    for (int workerIndex = 0; workerIndex < numThreads; ++workerIndex) {
        workers.emplace_back([&]() {
            for (int pass = 0; pass < 20; ++pass) {
                for (int key = 0; key < keyCount; ++key) {
                    int value = -1;
                    if (!bst.get(key, value) || value != key + 1) {
                        ++failures;
                    }
                }
            }
        });
    }

    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(failures.load(), 0);
}

TEST(BinarySearchTreeTest, ConcurrentDelete) {
    BinarySearchTree<int, int> bst;
    const int keyCount = 128;
    const int numThreads = 4;
    std::atomic<bool> start(false);
    std::atomic<int> failures(0);
    std::vector<std::thread> workers;

    // Ascending insertion order creates a right-skewed tree.
    for (int key = 0; key < keyCount; ++key) {
        ASSERT_TRUE(bst.put(key, key));
    }

    for (int workerIndex = 0; workerIndex < numThreads; ++workerIndex) {
        workers.emplace_back([&, workerIndex]() {
            while (!start.load()) {
                std::this_thread::yield();
            }
            for (int key = workerIndex; key < keyCount; key += numThreads) {
                if (!bst.del(key)) {
                    ++failures;
                }
            }
        });
    }

    start.store(true);
    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(failures.load(), 0);
    for (int key = 0; key < keyCount; ++key) {
        int value = -1;
        EXPECT_FALSE(bst.get(key, value));
    }
    EXPECT_TRUE(bst.range(0, keyCount - 1).empty());
}

TEST(BinarySearchTreeTest, ConcurrentGetAndUpdate) {
    BinarySearchTree<int, int> bst;
    const int keyCount = 32;
    const int writerCount = 4;
    const int readerCount = 4;
    const int numPasses = 100;
    std::atomic<bool> start(false);
    std::atomic<int> failures(0);
    std::vector<std::thread> workers;

    for (int key = 0; key < keyCount; ++key) {
        ASSERT_TRUE(bst.put(key, 0));
    }

    for (int workerIndex = 0; workerIndex < writerCount; ++workerIndex) {
        workers.emplace_back([&, workerIndex]() {
            while (!start.load()) {
                std::this_thread::yield();
            }
            for (int pass = 0; pass < numPasses; ++pass) {
                for (int key = 0; key < keyCount; ++key) {
                    if (!bst.put(key, workerIndex + 1)) {
                        ++failures;
                    }
                }
            }
        });
    }

    for (int readerIndex = 0; readerIndex < readerCount; ++readerIndex) {
        workers.emplace_back([&]() {
            while (!start.load()) {
                std::this_thread::yield();
            }
            for (int pass = 0; pass < numPasses; ++pass) {
                for (int key = 0; key < keyCount; ++key) {
                    int value = -1;
                    if (!bst.get(key, value) || value < 0 || value > writerCount) {
                        ++failures;
                    }
                }
            }
        });
    }

    start.store(true);
    for (std::thread& worker : workers) {
        worker.join();
    }

    EXPECT_EQ(failures.load(), 0);
    for (int key = 0; key < keyCount; ++key) {
        int value = -1;
        ASSERT_TRUE(bst.get(key, value));
        EXPECT_GE(value, 1);
        EXPECT_LE(value, writerCount);
    }
}