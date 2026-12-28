#!/usr/bin/env python3
"""Run the benchmark several times and add the median times to bench.csv.

usage: python3 scripts/bench.py [depth]    (or: make bench)
"""
import csv
import datetime
import re
import statistics
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENGINE = ROOT / "chess-engine"
CSV = ROOT / "bench.csv"
RUNS = 5
HEADER = ["date", "commit", "depth", "search_nodes", "search_time", "search_nps",
          "perft_nodes", "perft_time", "perft_nps"]
LINE = re.compile(r"^(search|perft)(?: depth (\d+))? nodes (\d+) time (\S+) nps \d+$", re.M)


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, check=True,
                          capture_output=True, text=True).stdout.strip()


def commit_name():
    name = git("rev-parse", "--short", "HEAD")
    # only what goes into the binary counts, including new files not added yet
    if git("status", "--porcelain", "--", "src", "Makefile"):
        name += "-dirty"
    return name


def run_once(args):
    out = subprocess.run([ENGINE, "bench", *args], check=True,
                         stdout=subprocess.PIPE, text=True).stdout
    results = {m[1]: m for m in LINE.finditer(out)}
    if set(results) != {"search", "perft"}:
        sys.exit(f"unexpected benchmark output:\n{out}")
    search, perft = results["search"], results["perft"]
    counts = (int(search[2]), int(search[3]), int(perft[3]))  # depth, nodes, nodes
    return counts, float(search[4]), float(perft[4])


def main():
    commit = commit_name()
    runs = []
    for i in range(RUNS):
        runs.append(run_once(sys.argv[1:2]))
        print(f"run {i + 1}/{RUNS}: search {runs[-1][1]:.2f}s, perft {runs[-1][2]:.2f}s", flush=True)

    if len({counts for counts, _, _ in runs}) != 1:
        sys.exit("node counts differ between runs: the search is not deterministic, nothing saved")

    depth, search_nodes, perft_nodes = runs[0][0]
    search_time = statistics.median(r[1] for r in runs)
    perft_time = statistics.median(r[2] for r in runs)
    row = [datetime.date.today().isoformat(), commit, depth,
           search_nodes, f"{search_time:.3f}", round(search_nodes / search_time),
           perft_nodes, f"{perft_time:.3f}", round(perft_nodes / perft_time)]

    is_new = not CSV.exists()
    with CSV.open("a", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        if is_new:
            writer.writerow(HEADER)
        writer.writerow(row)
    for name, value in zip(HEADER, row):
        print(f"{name:13} {value}")


if __name__ == "__main__":
    main()
