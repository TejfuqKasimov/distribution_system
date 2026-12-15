#!/usr/bin/env python3

import subprocess
import re
import statistics
import os

import matplotlib.pyplot as plt

MACHINE = "Macbook air M4, MacOS 26.5.2, Chip M4, ARM64"

THREADS = ["2", "4", "8", "10"]

INPUT = [
    "100 100",
    "100 500",
    "500 100",
    "1000 1000",
    "5000 1000",
    "1000 5000",
    "5000 5000",
    "10000 10000",
]

PROGRAM = "./build/task1"
METHODS = ["Rows", "Columns", "Blocks"]
ATTEMPTS = 100

OUTPUT_DIR = "outputs"


def run_once(program, threads, params):
    result = subprocess.run(
        ["mpiexec", "-n", threads, program],
        input=params + "\n",
        text=True,
        capture_output=True,
        check=True,
    )

    times = {}
    for method in METHODS:
        match = re.search(
            rf"{method}\s+time\s*=\s*([0-9.eE+-]+)",
            result.stdout,
        )
        if not match:
            raise RuntimeError(
                f"Could not find '{method} time' in output:\n"
                f"{result.stdout}"
            )
        times[method] = float(match.group(1))

    return times


def format_params(threads, params):
    values = params.strip().split()
    return f"{threads}, {', '.join(values)}"


def get_matrix_labels():
    return [
        params.replace(" ", "x")
        for params in INPUT
    ]


def save_runtime_graph(results):
    matrix_labels = get_matrix_labels()

    for method in METHODS:
        plt.figure(figsize=(12, 7))

        for threads in THREADS:
            values = []

            for params in INPUT:
                result = next(
                    r for r in results
                    if r["realization"] == method
                    and r["threads"] == threads
                    and r["input"] == params
                )

                values.append(result["avg"])

            plt.plot(
                matrix_labels,
                values,
                marker="o",
                label=f"{threads} processes",
            )

        plt.title(f"Execution time — {method}")
        plt.xlabel("Matrix size")
        plt.ylabel("Execution time (seconds)")
        plt.yscale("log")
        plt.grid(True, which="both", linestyle="--", alpha=0.5)
        plt.legend()
        plt.xticks(rotation=30)
        plt.tight_layout()

        filename = os.path.join(
            OUTPUT_DIR,
            f"runtime_{method.lower()}.png",
        )

        plt.savefig(filename, dpi=300)
        plt.close()

        print(f"Saved: {filename}")


def calculate_relative_metrics(results):
    metrics = []

    for method in METHODS:
        for params in INPUT:
            baseline = next(
                r["avg"] for r in results
                if r["realization"] == method
                and r["threads"] == "2"
                and r["input"] == params
            )

            for threads in THREADS:
                current = next(
                    r["avg"] for r in results
                    if r["realization"] == method
                    and r["threads"] == threads
                    and r["input"] == params
                )

                process_ratio = int(threads) / 2

                speedup = baseline / current
                efficiency = speedup / process_ratio

                metrics.append({
                    "realization": method,
                    "threads": threads,
                    "input": params,
                    "speedup": speedup,
                    "efficiency": efficiency,
                })

    return metrics


def save_metric_graph(metrics, metric_name, ylabel, filename):
    matrix_labels = get_matrix_labels()

    for method in METHODS:
        plt.figure(figsize=(12, 7))

        for threads in THREADS:
            values = []

            for params in INPUT:
                result = next(
                    r for r in metrics
                    if r["realization"] == method
                    and r["threads"] == threads
                    and r["input"] == params
                )

                values.append(result[metric_name])

            plt.plot(
                matrix_labels,
                values,
                marker="o",
                label=f"{threads} processes",
            )

        plt.title(f"{ylabel} — {method}")
        plt.xlabel("Matrix size")
        plt.ylabel(ylabel)
        plt.grid(True, linestyle="--", alpha=0.5)
        plt.legend()
        plt.xticks(rotation=30)
        plt.tight_layout()

        output_filename = os.path.join(
            OUTPUT_DIR,
            f"{filename}_{method.lower()}.png",
        )

        plt.savefig(output_filename, dpi=300)
        plt.close()

        print(f"Saved: {output_filename}")


def save_combined_runtime_graph(results):
    matrix_labels = get_matrix_labels()

    for threads in THREADS:
        plt.figure(figsize=(12, 7))

        for method in METHODS:
            values = []

            for params in INPUT:
                result = next(
                    r for r in results
                    if r["realization"] == method
                    and r["threads"] == threads
                    and r["input"] == params
                )

                values.append(result["avg"])

            plt.plot(
                matrix_labels,
                values,
                marker="o",
                label=method,
            )

        plt.title(f"Algorithm comparison — {threads} processes")
        plt.xlabel("Matrix size")
        plt.ylabel("Execution time (seconds)")
        plt.yscale("log")
        plt.grid(True, which="both", linestyle="--", alpha=0.5)
        plt.legend()
        plt.xticks(rotation=30)
        plt.tight_layout()

        filename = os.path.join(
            OUTPUT_DIR,
            f"comparison_{threads}_processes.png",
        )

        plt.savefig(filename, dpi=300)
        plt.close()

        print(f"Saved: {filename}")


def main():
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    results = []

    for threads in THREADS:
        for params in INPUT:
            collected_times = {
                method: [] for method in METHODS
            }

            for i in range(ATTEMPTS):
                run_times = run_once(
                    PROGRAM,
                    threads,
                    params,
                )

                for method in METHODS:
                    collected_times[method].append(
                        run_times[method]
                    )

                print(
                    f"[Processes: {threads} | Matrix: {params}] "
                    f"Run {i + 1}/{ATTEMPTS}: "
                    f"Rows={run_times['Rows']:.9f}s, "
                    f"Columns={run_times['Columns']:.9f}s, "
                    f"Blocks={run_times['Blocks']:.9f}s"
                )

            for method in METHODS:
                t_list = collected_times[method]

                results.append({
                    "machine": MACHINE,
                    "realization": method,
                    "threads": threads,
                    "input": params,
                    "attempts": ATTEMPTS,
                    "params": format_params(threads, params),
                    "min": min(t_list),
                    "max": max(t_list),
                    "avg": statistics.mean(t_list),
                    "median": statistics.median(t_list),
                })

    print(
        "\n| Machine | Realization | Attempts | Params | "
        "Min(sec) | Max(sec) | Avg(sec) | Median(sec) |"
    )
    print(
        "|---------|-------------|----------|--------|"
        "----------|----------|----------|-------------|"
    )

    for res in results:
        print(
            f"| {res['machine']} "
            f"| {res['realization']} "
            f"| {res['attempts']} "
            f"| {res['params']} "
            f"| {res['min']:.9f} "
            f"| {res['max']:.9f} "
            f"| {res['avg']:.9f} "
            f"| {res['median']:.9f} |"
        )

    print("\nGenerating graphs...")

    save_runtime_graph(results)
    save_combined_runtime_graph(results)

    metrics = calculate_relative_metrics(results)

    save_metric_graph(
        metrics,
        metric_name="speedup",
        ylabel="Relative speedup (T2 / Tp)",
        filename="speedup",
    )

    save_metric_graph(
        metrics,
        metric_name="efficiency",
        ylabel="Relative efficiency",
        filename="efficiency",
    )

    print(f"\nAll graphs saved to: {OUTPUT_DIR}/")


if __name__ == "__main__":
    main()
