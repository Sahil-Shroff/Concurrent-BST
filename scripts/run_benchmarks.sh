#!/usr/bin/env bash
set -euo pipefail

usage() {
    cat <<'EOF'
Usage:
  bash scripts/run_benchmarks.sh --version mutex|rw [options]

Run once with --version mutex after switching the selected BST source to std::mutex,
then again with --version rw after switching it to std::shared_mutex. Both runs use
benchmarks/bst_benchmark.cpp and append to the same CSV so plots compare both lines.

Options:
  --source-dir DIR   directory containing BinarySearchTree.h (default: parallel)
  --csv FILE         raw samples CSV (default: benchmarks/results.csv)
  --plot-dir DIR     plot output directory (default: benchmarks/plots)
  --threads LIST     thread counts (default: 1,2,4,8 up to available CPUs)
  --operations N    total operations per sample (default: 1000000)
  --repeats N       samples per configuration (default: 5)
  --tree-size N     preloaded keys (default: 4096)
  --seed N          shared preload/workload seed (default: 4313)
    --perf            run perf stat once for each workload at the largest thread count
  --help            show this message

The four perf runs write counters to FILE.<version>.<workload>.perf.txt. They count the
whole benchmark process, including preload/setup, while reported throughput times only
worker operations. Python 3 and matplotlib are needed to generate plots.
EOF
}

version=""
source_dir="parallel"
csv_file="benchmarks/results.csv"
plot_dir="benchmarks/plots"
threads=""
operations=1000000
repeats=5
tree_size=4096
seed=4313
run_perf=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --version) version="${2:?missing value for --version}"; shift 2 ;;
        --source-dir) source_dir="${2:?missing value for --source-dir}"; shift 2 ;;
        --csv) csv_file="${2:?missing value for --csv}"; shift 2 ;;
        --plot-dir) plot_dir="${2:?missing value for --plot-dir}"; shift 2 ;;
        --threads) threads="${2:?missing value for --threads}"; shift 2 ;;
        --operations) operations="${2:?missing value for --operations}"; shift 2 ;;
        --repeats) repeats="${2:?missing value for --repeats}"; shift 2 ;;
        --tree-size) tree_size="${2:?missing value for --tree-size}"; shift 2 ;;
        --seed) seed="${2:?missing value for --seed}"; shift 2 ;;
        --perf) run_perf=1; shift ;;
        --help|-h) usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
done

if [[ "$version" != "mutex" && "$version" != "rw" ]]; then
    echo "--version must be mutex or rw" >&2
    usage >&2
    exit 2
fi

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "$script_dir/.." && pwd)"
if [[ "$source_dir" != /* ]]; then
    source_dir="$repo_root/$source_dir"
fi
if [[ ! -f "$source_dir/BinarySearchTree.h" ]]; then
    echo "Cannot find $source_dir/BinarySearchTree.h" >&2
    exit 2
fi

cd "$repo_root"
if [[ -z "$threads" ]]; then
    if command -v nproc >/dev/null 2>&1; then
        cpu_count="$(nproc)"
    elif command -v getconf >/dev/null 2>&1; then
        cpu_count="$(getconf _NPROCESSORS_ONLN)"
    else
        cpu_count=1
    fi
    threads=1
    for count in 2 4 8; do
        if (( count <= cpu_count )); then
            threads+=" ,$count"
        fi
    done
    threads="${threads// /}"
fi

mkdir -p "$(dirname "$csv_file")" "$plot_dir"
build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT

compiler="${CXX:-g++}"
"$compiler" -std=c++17 -O3 -DNDEBUG -pthread -I"$source_dir" \
    "$repo_root/benchmarks/bst_benchmark.cpp" -o "$build_dir/bst-benchmark"

for workload in high_read high_mixed low_read low_mixed; do
    "$build_dir/bst-benchmark" \
        "$version" "$csv_file" "$threads" "$operations" \
        "$repeats" "$tree_size" "$seed" "$workload"
done

if (( run_perf )); then
    if ! command -v perf >/dev/null 2>&1; then
        echo "--perf requested but perf is not installed" >&2
        exit 2
    fi
    perf_threads=1
    IFS=',' read -r -a thread_list <<< "$threads"
    for count in "${thread_list[@]}"; do
        if (( count > perf_threads )); then
            perf_threads=$count
        fi
    done

    for workload in high_read high_mixed low_read low_mixed; do
        perf_output="$csv_file.$version.$workload.perf.txt"
        perf stat -e cycles,instructions,cache-misses,context-switches \
            -o "$perf_output" \
            "$build_dir/bst-benchmark" \
            "$version" /dev/null "$perf_threads" "$operations" \
            1 "$tree_size" "$seed" "$workload"
        echo "perf counters written to $perf_output"
    done
fi

python3 "$repo_root/scripts/plot_benchmarks.py" --input "$csv_file" --output-dir "$plot_dir"
