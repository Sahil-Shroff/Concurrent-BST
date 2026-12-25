# Concurrent Ordered Map in C++17

## Overview

This concurrent binary search tree implements an ordered key-value map. Each node has its own lock. The `std::mutex` version allows one thread at a time to access a node. With `std::shared_mutex`, multiple readers can hold the same node lock concurrently. Writers acquire it exclusively.

**When do shared reads help?** With eight threads reading uniformly distributed keys, reader-writer locks delivered **2.81×** the median throughput of mutexes. When all threads read the same key, mutexes delivered **2.42×** the throughput of reader-writer locks.

## Supported operations

The [tree implementation](parallel/BinarySearchTree.cpp) uses **hand-over-hand locking** for single-key operations. A thread locks the next node before releasing the lock that protects the link to it. A separate lock protects the root pointer.

| Operation | Behavior |
| --- | --- |
| `get(key, result)` | Copies the value into `result` and returns `true`. On a miss, resets `result` to its default value and returns `false`. |
| `put(key, value)` | Inserts a new key or updates its existing value. Returns `true` in either case. |
| `del(key)` | Removes the key and returns `true`, or returns `false` if absent. For a node with two children, it uses the in-order successor. |
| `range(lo, hi)` | Returns key-value pairs in ascending key order, including both endpoints. Returns an empty vector if `lo > hi`. |

A range query skips subtrees outside the interval and holds the locks on visited nodes until traversal finishes. It then releases the locks and sorts the collected pairs. A wide range can therefore delay writers.

Run `make run-parallel` to see a range query followed by deletion of the root. The [GoogleTest suite](parallel/BinarySearchTreeTest.cpp) covers the four operations and concurrent inserts, reads, deletes, and updates.

## Experimental setup

The [benchmark driver](benchmarks/bst_benchmark.cpp) preloads a fresh tree and generates the operations before starting the timer. Throughput is the total operation count divided by the elapsed time from the first worker's start to the last worker's finish.

| Parameter | Configuration |
| --- | --- |
| Tree | 4,096 keys inserted in shuffled order with seed `4313` |
| Threads | 1, 2, 4, and 8 |
| Key selection | Uniform random selection across all keys or repeated access to key `552` at depth 14 |
| Operation mix | 100% reads or 90% reads and 10% updates to existing keys |
| Measurement | Five runs per configuration, each with 1,000,000 operations split across the workers |

The two lock types, four workloads, and four thread counts produced **160 timed runs** totaling **160 million operations**. Only lookups and updates to existing keys were timed.

<details>
<summary>Run both lock versions locally</summary>

Use a full Git clone with Bash, tar, a C++17 compiler with pthreads, Python 3, and Matplotlib. Run the commands from the repository root.

The [benchmark script](scripts/run_benchmarks.sh) uses `--version` to label the output. The source directory determines which locks it compiles. These commands extract the [mutex implementation](https://github.com/Sahil-Shroff/Concurrent-BST/tree/1a997407cc4df0396a94781e9f8a705d050bfb03/parallel) into a temporary directory and use [the current tree](parallel/) for reader-writer locks. Both runs write to a fresh CSV, leaving the published measurements untouched.

```bash
run=$(mktemp -d)
git archive 1a997407cc4df0396a94781e9f8a705d050bfb03 parallel | tar -x -C "$run"
args=(--threads 1,2,4,8 --csv "$run/results.csv" --plot-dir "$run/plots")

bash scripts/run_benchmarks.sh --version mutex --source-dir "$run/parallel" "${args[@]}"
bash scripts/run_benchmarks.sh --version rw --source-dir parallel "${args[@]}"
echo "Results saved in $run"
```

For a quick check, add `--operations 10000 --repeats 1` to the `args` array. On Linux, add `--perf` to collect cycles, instructions, cache misses, and context switches if performance counters are available.

</details>

## Results

The table shows **median throughput at eight threads** in operations per second. Each ratio compares the two medians for the same workload.

| Workload | Mutex | Reader-writer | Higher throughput |
| --- | ---: | ---: | --- |
| Uniform reads | 646,430 | 1,817,490 | Reader-writer **2.81×** |
| Same-key reads | 1,133,820 | 469,250 | Mutex **2.42×** |
| Uniform reads and updates | 642,491 | 433,601 | Mutex **1.48×** |
| Same-key reads and updates | 1,085,400 | 220,285 | Mutex **4.93×** |

The plots show all four thread counts. `rw` denotes the reader-writer implementation.

| Uniform key selection | Repeated access to one key |
| --- | --- |
| ![Uniform reads. Reader-writer locks lead at 2, 4, and 8 threads.](benchmarks/plots/throughput_low_read.png) | ![Same-key reads. The two versions nearly tie at 2 threads, then mutexes lead at 4 and 8.](benchmarks/plots/throughput_high_read.png) |
| ![Uniform reads and updates. Reader-writer locks lead only at 4 threads.](benchmarks/plots/throughput_low_mixed.png) | ![Same-key reads and updates. Mutexes lead at all four thread counts.](benchmarks/plots/throughput_high_mixed.png) |

[Raw measurements](benchmarks/results.csv) · [Plotting script](scripts/plot_benchmarks.py) · [Experiment write-up](WRITEUP.md)

## Analysis

- **Search paths matter.** Uniform reads can share locks near the root and then follow different branches. Same-key reads repeatedly acquire and release locks along the same path. The extra coordination on those locks may explain why shared reads lost their advantage.
- **Updates changed which lock performed better.** With eight threads and uniform keys, replacing 10% of reads with updates shifted the lead from reader-writer locks to mutexes. Updates take exclusive locks as they descend the tree, limiting how often readers can proceed together.
- **Throughput peaked at one thread** for both implementations in every workload. Every traversal begins at the root, so even threads accessing different keys share part of the path. The eight-thread ratios measure the effect of lock choice at a fixed thread count.

Linux `perf stat` recorded one additional run per workload and lock type at eight threads. The counters include setup, so they give context for the timing results without isolating a specific cause.
