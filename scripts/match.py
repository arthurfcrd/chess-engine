#!/usr/bin/env python3
"""Play two versions of the engine against each other and add the result to matches.csv.

usage: python3 scripts/match.py [--new COMMIT] [--old COMMIT] [--games N]
   or: make match NEW=... OLD=... GAMES=...

By default:
  - with uncommitted changes in src: the working tree against HEAD
  - without: HEAD against the commit before it
  - the match stops when the SPRT is sure that new is stronger, or not
With --games, there is no SPRT: exactly N games are played, to measure the Elo difference.
"""
import argparse
import csv
import datetime
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILDS = ROOT / "builds"
OPENINGS = ROOT / "openings" / "noob_3moves.epd"
CSV = ROOT / "matches.csv"
HEADER = ["date", "new", "old", "tc", "games", "wins", "losses", "draws",
          "elo", "error", "verdict"]

TC = "8+0.08"  # seconds per game + seconds per move
CONCURRENCY = max(1, (os.cpu_count() or 2) // 2)  # games played at the same time
MAX_ROUNDS = 10000  # 2 games each, the SPRT normally stops the match long before
SPRT = ["elo0=0", "elo1=10", "alpha=0.05", "beta=0.05", "model=logistic"]

WORKING_TREE = "working-tree"


# git and builds

def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, check=True,
                          capture_output=True, text=True).stdout.strip()


def resolve(commit):
    """Short hash of a commit, given as a hash, a branch, HEAD~2..."""
    try:
        return git("rev-parse", "--short", "--verify", commit + "^{commit}")
    except subprocess.CalledProcessError:
        sys.exit(f"unknown commit: {commit}")


def choose_versions(new, old):
    """Replace the versions that were not given (None) by the default ones."""
    if new:
        new = resolve(new)
    else:
        changed = git("status", "--porcelain", "--", "src")
        new = WORKING_TREE if changed else resolve("HEAD")
    if old:
        old = resolve(old)
    else:
        old = resolve("HEAD" if new == WORKING_TREE else new + "~1")

    if new != WORKING_TREE and not git("diff", "--name-only", old, new, "--", "src"):
        sys.exit(f"{new} and {old} have the same source code, nothing to compare")
    return new, old


def make_release(folder, binary):
    result = subprocess.run(["make", "-C", folder, "release"], capture_output=True, text=True)
    if result.returncode != 0:
        sys.exit(f"could not build {binary.name}:\n{result.stderr}")
    shutil.copy2(folder / "chess-engine", binary)


def build(version):
    """Compile a version and return the path of its binary."""
    BUILDS.mkdir(exist_ok=True)
    binary = BUILDS / version
    if version == WORKING_TREE:
        print("building the working tree", flush=True)
        make_release(ROOT, binary)
    elif not binary.exists():  # a commit never changes, so its build can be reused
        print(f"building {version}", flush=True)
        with tempfile.TemporaryDirectory() as tmp:
            archive = subprocess.run(["git", "archive", version, "src", "Makefile"],
                                     cwd=ROOT, check=True, stdout=subprocess.PIPE).stdout
            subprocess.run(["tar", "-x", "-C", tmp], input=archive, check=True)
            make_release(Path(tmp), binary)
    return binary


# match

def fastchess_command(new, old, games=None):
    rounds = games // 2 if games else MAX_ROUNDS
    sprt = [] if games else ["-sprt", *SPRT]
    return [
        "fastchess",
        "-engine", f"cmd={build(new)}", f"name={new}",
        "-engine", f"cmd={build(old)}", f"name={old}",
        "-each", f"tc={TC}",
        "-openings", f"file={OPENINGS}", "format=epd", "order=random",
        "-repeat", "-rounds", str(rounds),
        "-concurrency", str(CONCURRENCY),
        *sprt,
        "-pgnout", f"file={BUILDS / 'last-match.pgn'}", "append=false",
    ]


def run_match(command):
    """Run fastchess, show its reports as they come and return its whole output."""
    lines = []
    interrupted = False
    # fastchess saves its state in the current folder, so run it in builds
    process = subprocess.Popen(command, cwd=BUILDS, text=True,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    while True:
        try:
            for line in process.stdout:
                lines.append(line)
                if not line.startswith(("Started game", "Finished game")):
                    print(line, end="", flush=True)
            break
        except KeyboardInterrupt:
            # Ctrl+C reaches fastchess too: let it stop by itself, the last report still counts
            interrupted = True
            print("\nstopping...", flush=True)
    if process.wait() != 0 and not interrupted:
        print(f"warning: fastchess exited with code {process.returncode}")
    return "".join(lines)


# result

def parse_result(output, wanted_games=None):
    """Read the last report. Returns games, wins, losses, draws, elo, error, verdict."""
    elo = re.findall(r"^Elo: (\S+) \+/- ([^\s,]+)", output, re.M)
    games = re.findall(r"^Games: (\d+), Wins: (\d+), Losses: (\d+), Draws: (\d+)", output, re.M)
    if not elo or not games:
        sys.exit("no result to save")
    if wanted_games:
        finished = int(games[-1][0]) >= wanted_games
        return [*games[-1], *elo[-1], "complete" if finished else "interrupted"]
    sprt = re.search(r"^SPRT .* completed - (H[01]) was accepted", output, re.M)
    if sprt:
        verdict = "stronger" if sprt[1] == "H1" else "not stronger"
    else:
        verdict = "inconclusive"
    return [*games[-1], *elo[-1], verdict]


def save(row):
    is_new = not CSV.exists()
    with CSV.open("a", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        if is_new:
            writer.writerow(HEADER)
        writer.writerow(row)
    for name, value in zip(HEADER, row):
        print(f"{name:8} {value}")


def check_tools():
    if not shutil.which("fastchess"):
        sys.exit("fastchess is not installed: https://github.com/Disservin/fastchess")
    if not OPENINGS.exists():
        sys.exit(f"missing {OPENINGS}\n"
                 "unzip noob_3moves.epd.zip there, from https://github.com/official-stockfish/books")


def play(new, old, games=None):
    """Play a match, save its result and return the verdict."""
    command = fastchess_command(new, old, games)
    length = f"{games} games" if games else "SPRT"
    print(f"{new} against {old}, {length}, {CONCURRENCY} at a time, Ctrl+C to stop", flush=True)
    output = run_match(command)

    problems = re.findall(r"^Finished game .*(?:on time|disconnect|stall|illegal).*$", output, re.M)
    if problems:
        print(f"\nwarning: {len(problems)} game(s) ended abnormally, for example:\n{problems[0]}")
    print()
    result = parse_result(output, games)
    save([datetime.date.today().isoformat(), new, old, TC, *result])
    return result[-1]


def main():
    parser = argparse.ArgumentParser(description="Play two versions of the engine against each other.")
    parser.add_argument("--new", help="commit to test (default: uncommitted changes, or HEAD)")
    parser.add_argument("--old", help="commit to compare with (default: the one before new)")
    parser.add_argument("--games", type=int, help="play exactly this many games, without SPRT")
    args = parser.parse_args()
    if args.games is not None and (args.games < 2 or args.games % 2):
        parser.error("--games must be even: each opening is played twice, with colors swapped")

    check_tools()
    play(*choose_versions(args.new, args.old), args.games)


if __name__ == "__main__":
    main()
