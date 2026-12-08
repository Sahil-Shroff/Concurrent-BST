## Experimental results

- 4,096 keys in shuffled order
- one million operations per sample
- Mixed workloads use 90% gets and 10% updates to existing keys
- High-contention workloads use one key near the middle of the tree's depth
- low-contention workloads choose keys uniformly at random
- Each configuration uses 1, 2, 4, or 8 threads, with throughput calculated from five or more saved samples.

The high-contention read medians from the current CSV are:

| Threads | Mutex ops/s | Reader-writer ops/s |
|---:|---:|---:|
| 1 | 4,055,500 | 3,610,120 |
| 2 | 1,658,260 | 1,669,820 |
| 4 | 1,100,720 | 409,067 |
| 8 | 1,133,820 | 469,250 |

The mutex version has higher median throughput at one, four, and eight threads. The reader-writer version is slightly faster at two threads. The other workload plots are in `benchmarks/plots/`.

## Analysis

At eight threads, throughput is the median of five runs. 

`perf stat -e cycles,instructions,cache-misses,context-switches` was run once per workload and lock version; the ratios below are rw divided by mutex.

- For same-key reads, the two-thread medians are nearly tied: rw is 0.7% faster. 
- At four and eight threads, mutex is 2.69x and 2.42x faster; every mutex repeat beats every rw repeat.


| Workload | Mutex M ops/s | RW M ops/s | Higher throughput | Cycles | Cache misses |
|---|---:|---:|---|---:|---:|
| Same-key read-only | 1.134 | 0.469 | Mutex 2.42x | 36.4x | 597x |
| Same-key mixed | 1.085 | 0.220 | Mutex 4.93x | 2.13x | 4.66x |
| Uniform read-only | 0.646 | 1.817 | RW 2.81x | 8.07x | 273x |
| Uniform mixed | 0.642 | 0.434 | Mutex 1.48x | 2.28x | 14.4x |

- Uniform reads show the clearest benefit from shared locks: rw is 1.14x, 2.43x, and 2.81x faster at two, four, and eight threads. 
- With mixed uniform access, rw wins only at four threads. 
- Both versions have their best throughput at one thread for every workload. 
- The high-contention is at key = 552 at depth 14. locking the same search path may increase cache-line traffic.

## Code organization

`parallel/` contains the concurrent BST and is the main focus here. `seq/` contains the sequential version. `benchmarks/` contains the common driver, CSV results, and plots. `scripts/` runs the benchmark and creates the plots. The Makefile builds and runs the BST programs and GTests.

## Files

- `parallel/BinarySearchTree.h` and `parallel/BinarySearchTree.cpp`: concurrent BST interface and operations.
- `parallel/TreeNode.h` and `parallel/TreeNode.cpp`: node fields, lock, constructor, and cleanup.
- `parallel/main.cpp`: parallel BST demo program.
- `parallel/BinarySearchTreeTest.cpp`: GTest cases, including concurrent operations.
- `seq/BinarySearchTree.h` and `seq/BinarySearchTree.cpp`: sequential BST interface and operations.
- `seq/TreeNode.h` and `seq/TreeNode.cpp`: sequential node definition and constructor.
- `seq/main.cpp`: sequential BST demo program.
- `seq/BinarySearchTreeTest.cpp`: sequential BST tests.
- `benchmarks/bst_benchmark.cpp`: shared workload driver for both lock versions.
- `benchmarks/results.csv`: raw timing samples.
- `benchmarks/results.csv.mutex.high_read.perf.txt`, `benchmarks/results.csv.mutex.high_mixed.perf.txt`, `benchmarks/results.csv.mutex.low_read.perf.txt`, and `benchmarks/results.csv.mutex.low_mixed.perf.txt`: perf counters for the four mutex workloads.
- `benchmarks/results.csv.rw.high_read.perf.txt`, `benchmarks/results.csv.rw.high_mixed.perf.txt`, `benchmarks/results.csv.rw.low_read.perf.txt`, and `benchmarks/results.csv.rw.low_mixed.perf.txt`: perf counters for the four reader-writer workloads.
- `benchmarks/plots/throughput_*.png`: throughput plots for the four workloads.
- `scripts/run_benchmarks.sh`: compiles and runs a selected lock version; `--perf` adds the counter run.
- `scripts/plot_benchmarks.py`: plots median throughput from the CSV.
- `makefile`: build, run, clean, and test targets.
- `README.md`: project and assignment overview.
- `WRITEUP.md`: experiment results and instructions.

## Compilation

The project uses C++17 and pthreads. Build the parallel BST with:

```bash
make build-parallel
```

## Execution

Run the parallel BST demo with `make run-parallel`. Run the GoogleTest suite with `make test GTEST_ROOT="$HOME/.local/gtest"`

Run the benchmark once for each lock implementation, switching the lock code between runs:

```bash
bash scripts/run_benchmarks.sh --version mutex --perf
bash scripts/run_benchmarks.sh --version rw --perf
```

Both runs append to `benchmarks/results.csv` and regenerate the plots.

## Extant issues

None