#!/usr/bin/env python3

import subprocess
import re
import statistics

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
                f"Could not find '{method} time' in output:\n{result.stdout}"
            )
        times[method] = float(match.group(1))

    return times


def format_params(threads, params):
    values = params.strip().split()
    return f"{threads}, {', '.join(values)}"


def main():
    results = []

    for threads in THREADS:
        for params in INPUT:
            # Словарь для накопления замеров по каждому методу за один прогон
            collected_times = {method: [] for method in METHODS}

            for i in range(ATTEMPTS):
                run_times = run_once(PROGRAM, threads, params)
                for method in METHODS:
                    collected_times[method].append(run_times[method])

                print(
                    f"[Threads: {threads} | Params: {params}] "
                    f"Run {i + 1}/{ATTEMPTS}: "
                    f"Rows={run_times['Rows']:.9f}s, "
                    f"Cols={run_times['Columns']:.9f}s, "
                    f"Blocks={run_times['Blocks']:.9f}s"
                )

            for method in METHODS:
                t_list = collected_times[method]
                results.append({
                    "machine": MACHINE,
                    "realization": method,
                    "attempts": ATTEMPTS,
                    "params": format_params(threads, params),
                    "min": min(t_list),
                    "max": max(t_list),
                    "avg": statistics.mean(t_list),
                    "median": statistics.median(t_list),
                })

    print("\n| Machine | Realization | Attempts | Params | Min(sec) | Max(sec) | Avg(sec) | Median(sec) |")
    print("|---------|-------------|----------|--------|----------|----------|----------|-------------|")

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


if __name__ == "__main__":
    main()
