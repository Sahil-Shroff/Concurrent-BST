## Experimental results

- 4,096 keys in shuffled order
- one million operations per sample
- Mixed workloads use 90% gets and 10% updates to existing keys
- High-contention workloads use one key near the middle of the tree's depth
- low-contention workloads choose keys uniformly at random
- Each configuration uses 1, 2, 4, or 8 threads, with throughput calculated from five or more saved samples.

The high-contention read medians (from CSV) are:

| Threads | Mutex ops/s | Reader-writer ops/s |
|---:|---:|---:|
| 1 | 4,077,410 | 3,613,570 |
| 2 | 1,182,320 | 1,561,270 |
| 4 | 1,078,720 | 504,472 |
| 8 | 1,103,790 | 504,558 |

The reader-writer version is faster at two threads in this workload, but slower at one, four, and eight. The other workload plots are in `benchmarks/plots/`.

## Analysis using `perf`

No `perf` counter output is currently saved with the results. Use the script's `--perf` option to run `perf stat -e cycles,instructions,cache-misses,context-switches` once for each workload. It measures cycles, instructions, cache misses, and context switches, saving one file per workload and lock version. It profiles the whole benchmark process, including preload work, not only the timed operations.

## Code organization

`parallel/` contains the concurrent BST and is the main focus here. `seq/` contains the sequential version. `benchmarks/` contains the common driver, CSV results, and plots. `scripts/` runs the benchmark and creates the plots. The Makefile builds and runs the BST programs and GTests.

## Files

- `parallel/BinarySearchTree.h` and `parallel/BinarySearchTree.cpp`: concurrent BST interface and operations.
- `parallel/TreeNode.h` and `parallel/TreeNode.cpp`: node fields, lock, constructor, and cleanup.
- `parallel/main.cpp`: parallel BST demo program.
- `parallel/BinarySearchTreeTest.cpp`: GoogleTest cases, including concurrent operations.
- `seq/BinarySearchTree.h` and `seq/BinarySearchTree.cpp`: sequential BST interface and operations.
- `seq/TreeNode.h` and `seq/TreeNode.cpp`: sequential node definition and constructor.
- `seq/main.cpp`: sequential BST demo program.
- `seq/BinarySearchTreeTest.cpp`: sequential BST tests.
- `benchmarks/bst_benchmark.cpp`: shared workload driver for both lock versions.
- `benchmarks/results.csv`: raw timing samples.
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
bash scripts/run_benchmarks.sh --version mutex
bash scripts/run_benchmarks.sh --version rw
```

Both runs append to `benchmarks/results.csv` and regenerate the plots. Add `--perf` to each command to also collect counters for all four workloads at the largest selected thread count.

## Extant issues

The saved sample counts are uneven, as noted above. The concurrent-insert test has also failed intermittently in earlier runs, so that behavior should be rechecked before treating the implementation as fully reliable.