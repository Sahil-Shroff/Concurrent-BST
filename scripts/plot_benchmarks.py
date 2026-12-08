#!/usr/bin/env python3
import argparse
import csv
import statistics
from collections import defaultdict
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description="Plot median BST benchmark throughput.")
    parser.add_argument("--input", required=True, help="Raw benchmark CSV")
    parser.add_argument("--output-dir", required=True, help="Directory for PNG plots")
    args = parser.parse_args()

    try:
        import matplotlib.pyplot as plt
    except ImportError as error:
        raise SystemExit("matplotlib is required; install it with: python3 -m pip install matplotlib") from error

    samples = defaultdict(list)
    with open(args.input, newline="", encoding="utf-8") as source:
        for row in csv.DictReader(source):
            if int(row["errors"]) != 0:
                continue
            key = (row["workload"], row["version"], int(row["threads"]))
            samples[key].append(float(row["throughput"]))

    if not samples:
        raise SystemExit("No successful samples found in the CSV")

    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    workloads = ("high_read", "high_mixed", "low_read", "low_mixed")

    for workload in workloads:
        versions = sorted({version for name, version, _ in samples if name == workload})
        if not versions:
            continue

        figure, axis = plt.subplots(figsize=(7, 4.5))
        for version in versions:
            thread_counts = sorted(
                threads for name, sample_version, threads in samples
                if name == workload and sample_version == version
            )
            medians = [
                statistics.median(samples[(workload, version, threads)])
                for threads in thread_counts
            ]
            axis.plot(thread_counts, medians, marker="o", linewidth=2, label=version)

        axis.set_title(workload.replace("_", " ").title())
        axis.set_xlabel("Threads")
        axis.set_ylabel("Median throughput (operations/second)")
        axis.set_xticks(sorted({threads for name, _, threads in samples if name == workload}))
        axis.grid(True, alpha=0.3)
        axis.legend(title="Lock version")
        figure.tight_layout()
        path = output_dir / f"throughput_{workload}.png"
        figure.savefig(path, dpi=160)
        plt.close(figure)
        print(path)


if __name__ == "__main__":
    main()
