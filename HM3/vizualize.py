
#!/usr/bin/env python3

import csv
import os
from collections import defaultdict

import matplotlib.pyplot as plt


# =========================
# Configuration
# =========================

CSV_FILE = "cannon_benchmark.csv"
OUTPUT_DIR = "outputs"

PROCESSES = [1, 4, 9, 16]


# =========================
# Load benchmark results
# =========================

def load_results():
    if not os.path.exists(CSV_FILE):
        raise FileNotFoundError(
            f"Benchmark file not found: {CSV_FILE}"
        )

    results = []

    with open(CSV_FILE, "r", encoding="utf-8") as file:
        reader = csv.DictReader(file)

        for row in reader:
            results.append({
                "matrix_size": int(row["matrix_size"]),
                "processes": int(row["processes"]),
                "avg": float(row["parallel_avg"]),
                "speedup": float(row["speedup"]),
                "efficiency": float(row["efficiency"]),
            })

    if not results:
        raise ValueError("Benchmark file is empty")

    return results


# =========================
# Prepare data
# =========================

def prepare_data(results):
    data = defaultdict(dict)

    for row in results:
        data[row["matrix_size"]][row["processes"]] = row

    matrix_sizes = sorted(data.keys())

    return data, matrix_sizes


def get_matrix_labels(matrix_sizes):
    return [str(size) + "x" + str(size) for size in matrix_sizes]


# =========================
# Runtime graph
# =========================

def save_runtime_graph(data, matrix_sizes):
    labels = get_matrix_labels(matrix_sizes)

    plt.figure(figsize=(12, 7))

    for processes in PROCESSES:
        values = []

        for size in matrix_sizes:
            if processes not in data[size]:
                raise ValueError(
                    f"Missing data: matrix={size}, "
                    f"processes={processes}"
                )

            values.append(data[size][processes]["avg"])

        plt.plot(
            labels,
            values,
            marker="o",
            label=f"{processes} processes",
        )

    plt.title("Cannon Algorithm — Execution Time")
    plt.xlabel("Matrix size")
    plt.ylabel("Execution time (seconds)")

    plt.yscale("log")
    plt.grid(True, which="both", linestyle="--", alpha=0.5)
    plt.legend()
    plt.xticks(rotation=30)
    plt.tight_layout()

    filename = os.path.join(
        OUTPUT_DIR,
        "runtime_cannon.png",
    )

    plt.savefig(filename, dpi=300)
    plt.close()

    print(f"Saved: {filename}")


# =========================
# Speedup graph
# =========================

def save_speedup_graph(data, matrix_sizes):
    labels = get_matrix_labels(matrix_sizes)

    plt.figure(figsize=(12, 7))

    for processes in PROCESSES:
        values = []

        for size in matrix_sizes:
            values.append(
                data[size][processes]["speedup"]
            )

        plt.plot(
            labels,
            values,
            marker="o",
            label=f"{processes} processes",
        )

    plt.title("Cannon Algorithm — Speedup")
    plt.xlabel("Matrix size")
    plt.ylabel("Relative speedup (T1 / Tp)")

    plt.grid(True, linestyle="--", alpha=0.5)
    plt.legend()
    plt.xticks(rotation=30)
    plt.tight_layout()

    filename = os.path.join(
        OUTPUT_DIR,
        "speedup_cannon.png",
    )

    plt.savefig(filename, dpi=300)
    plt.close()

    print(f"Saved: {filename}")


# =========================
# Efficiency graph
# =========================

def save_efficiency_graph(data, matrix_sizes):
    labels = get_matrix_labels(matrix_sizes)

    plt.figure(figsize=(12, 7))

    for processes in PROCESSES:
        values = []

        for size in matrix_sizes:
            values.append(
                data[size][processes]["efficiency"]
            )

        plt.plot(
            labels,
            values,
            marker="o",
            label=f"{processes} processes",
        )

    plt.title("Cannon Algorithm — Efficiency")
    plt.xlabel("Matrix size")
    plt.ylabel("Relative efficiency")

    plt.grid(True, linestyle="--", alpha=0.5)
    plt.legend()
    plt.xticks(rotation=30)
    plt.tight_layout()

    filename = os.path.join(
        OUTPUT_DIR,
        "efficiency_cannon.png",
    )

    plt.savefig(filename, dpi=300)
    plt.close()

    print(f"Saved: {filename}")


# =========================
# Main
# =========================

def main():
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    results = load_results()
    data, matrix_sizes = prepare_data(results)

    print("Generating Cannon benchmark graphs...")

    save_runtime_graph(data, matrix_sizes)
    save_speedup_graph(data, matrix_sizes)
    save_efficiency_graph(data, matrix_sizes)

    print(f"\nAll graphs saved to: {OUTPUT_DIR}/")


if __name__ == "__main__":
    main()
