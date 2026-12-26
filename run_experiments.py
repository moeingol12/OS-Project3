#!/usr/bin/env python3
"""Runs the report experiments and prints the median of every metric.

Usage (from the project root, after `make`):  python3 run_experiments.py
"""
import csv
import statistics
import subprocess
from pathlib import Path

REPEATS = 3
OUT = Path("runs/experiments")

SLOTS = "--mode slots --board global"
LIGHT = f"--input workloads/light.csv {SLOTS} --readers 0 --queue 4 --slots 3"
BUSY = "--input workloads/gpu_busy.csv --mode multi --board global"
READ = "--mode multi --readers 6"

GROUPS = {
    "A": {
        "q1": f"--input workloads/burst.csv --queue 1 --workers 8 {SLOTS}",
        "w1": f"{LIGHT} --workers 1",
        "w4": f"{LIGHT} --workers 4",
        "w8": f"{LIGHT} --workers 8",
    },
    "B": {
        "gpu1": f"{BUSY} --gpu 1",
        "gpu2": f"{BUSY} --gpu 2",
        "cpu16": f"{BUSY} --gpu 1 --cpu 16",
        "mixed": "--input workloads/mixed.csv --mode multi --board rw",
    },
    "C": {
        "global15": f"{READ} --board global --read-ms 15",
        "rw15": f"{READ} --board rw --read-ms 15",
        "global0": f"{READ} --board global --read-ms 0",
        "rw0": f"{READ} --board rw --read-ms 0",
    },
}

COMMON = ["completed", "elapsed_ms", "throughput"]
METRICS = {
    "A": COMMON + ["mean_resource_ms", "max_queue", "max_active"],
    "B": COMMON + ["mean_resource_ms"],
    "C": COMMON + ["max_readers", "bad_reads", "mean_commit_wait_ms"],
}


def read_csv(path):
    with open(path, newline="") as file:
        return list(csv.DictReader(file))


def run_once(name, args, folder):
    command = ["./minijudge", *args.split(), "--out", str(folder)]
    subprocess.run(command, check=True, timeout=120)

    metrics = {key: float(value)
               for key, value in read_csv(folder / "summary.csv")[0].items()
               if key not in ("mode", "board")}

    peaks = {"max_queue": 0, "max_active": 0, "max_readers": 0}
    for event in read_csv(folder / "events.csv"):
        kind = {"enqueue": "max_queue", "slot_acquire": "max_active",
                "read_enter": "max_readers"}.get(event["event"])
        if kind:
            peaks[kind] = max(peaks[kind], int(event["a"]))
    metrics.update(peaks)

    if name == "mixed":
        rows = read_csv(folder / "results.csv")
        for label, need in (("light", ("1", "2", "0")), ("heavy", ("2", "6", "1"))):
            waits = [float(r["resource_ms"]) for r in rows
                     if (r["cpu"], r["mem"], r["gpu"]) == need]
            metrics[f"{label}_resource_ms"] = statistics.mean(waits)
    return metrics


def table(names, keys, medians):
    lines = ["| metric | " + " | ".join(names) + " |",
             "|---" * (len(names) + 1) + "|"]
    for key in keys:
        cells = [f"{medians[name][key]:.3f}".rstrip("0").rstrip(".")
                 for name in names]
        lines.append(f"| {key} | " + " | ".join(cells) + " |")
    return "\n".join(lines)


def main():
    report = []
    for group, configs in GROUPS.items():
        medians = {}
        for name, args in configs.items():
            runs = [run_once(name, args, OUT / name / f"run{i}")
                    for i in range(1, REPEATS + 1)]
            medians[name] = {key: statistics.median(r[key] for r in runs)
                             for key in runs[0]}
            print(f"done: {name}")

        report.append(f"## Group {group}\n\n"
                      + table(list(configs), METRICS[group], medians))
        if group == "B":
            keys = ["light_resource_ms", "heavy_resource_ms"]
            report.append("### mixed: resource wait by job type\n\n"
                          + table(["mixed"], keys, medians))

    report.append("## Commands\n\n" + "\n".join(
        f"- `{name}`: `./minijudge {args} --out {OUT}/{name}/runN`"
        for configs in GROUPS.values() for name, args in configs.items()))

    OUT.mkdir(parents=True, exist_ok=True)
    text = "\n\n".join(report) + "\n"
    (OUT / "medians.md").write_text(text, encoding="utf-8")
    print("\n" + text)


if __name__ == "__main__":
    main()
