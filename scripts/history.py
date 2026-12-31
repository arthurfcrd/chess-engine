#!/usr/bin/env python3
"""Measure the progress of the engine: each milestone against the previous one,
then the last one against the first. The results are added to matches.csv.

usage: python3 scripts/history.py    (or: make history)

Matches already in matches.csv are skipped, so it can be stopped and started again.
"""
import csv
import sys

import match

GAMES = 500
MILESTONES = [  # oldest first
    "96cc109",  # time management
    "e144bee",  # transposition table for move ordering
    "a90597b",  # transposition table scores
    "b9e3c5b",  # precomputed attacks
    "3c6e1ac",  # draws
    "e09d699",  # killer moves
]


def find_result(new, old):
    """The row of a complete match between these versions, or None."""
    if not match.CSV.exists():
        return None
    with match.CSV.open(newline="") as f:
        for row in csv.DictReader(f):
            if (row["new"], row["old"], row["tc"], row["verdict"]) == (new, old, match.TC, "complete") \
                    and int(row["games"]) >= GAMES:
                return row
    return None


def main():
    match.check_tools()
    versions = [match.resolve(commit) for commit in MILESTONES]
    pairs = list(zip(versions[1:], versions))  # (new, old)
    if len(versions) > 2:
        pairs.append((versions[-1], versions[0]))

    for i, (new, old) in enumerate(pairs):
        if find_result(new, old):
            continue
        print(f"\n=== match {i + 1}/{len(pairs)} ===", flush=True)
        if match.play(new, old, GAMES) != "complete":
            sys.exit("\nstopped: run it again to replay this match and continue")

    print(f"\n{'new':8} {'old':8} {'wins':>5} {'losses':>6} {'draws':>5}  elo")
    for new, old in pairs:
        row = find_result(new, old)
        print(f"{new:8} {old:8} {row['wins']:>5} {row['losses']:>6} {row['draws']:>5}"
              f"  {float(row['elo']):+.0f} +/- {float(row['error']):.0f}")


if __name__ == "__main__":
    main()
