#include "bench.h"
#include "perft.h"
#include "position.h"
#include "search.h"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>

using Clock = std::chrono::steady_clock;

// Never change these positions: older results in bench.csv would stop being comparable.
constexpr const char *searchFens[] = {
	// openings
	"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
	"r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3",
	"r1bqkbnr/1ppp1ppp/p1n5/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 0 4",
	"rnbqkb1r/pp2pppp/3p1n2/8/3NP3/8/PPP2PPP/RNBQKB1R w KQkq - 1 5",
	"rnbqkb1r/ppp2ppp/4pn2/3p4/2PP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 2 4",
	"rnbqk2r/ppppppbp/5np1/8/2PP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 2 4",
	"rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
	"r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
	// middlegames
	"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
	"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
	"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
	"r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
	"r1bq1rk1/pp2bppp/2n1pn2/2pp4/3P1B2/2PBPN2/PP1N1PPP/R2QK2R w KQ - 4 8",
	"r2q1rk1/pp1bppbp/2np1np1/8/3NP3/2N1BP2/PPPQ2PP/2KR1B1R w - - 5 10",
	"2rq1rk1/pb1n1ppN/4p3/1pb5/3P1Pn1/P1N5/1PQ1B1PP/R1B2RK1 b - - 0 16",
	"r1bqr1k1/ppp2ppp/2np1n2/8/2PNP3/2N1B3/PP2BPPP/R2Q1RK1 b - - 0 10",
	// endgames
	"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
	"8/8/1p1k4/p1p2p2/P1P2P2/1P1K4/8/8 w - - 0 1",
	"8/5pk1/6p1/7p/7P/3r2P1/5PK1/R7 w - - 0 1",
	"8/pp3kpp/2p1bp2/8/3P4/2N2P2/PP3KPP/8 w - - 0 1",
	"8/5k2/3b2p1/2p1p2p/p1P1P2P/P2B2P1/5K2/8 w - - 0 1",
	"6k1/5ppp/8/3Q4/8/7q/5P1P/6K1 w - - 0 1",
	"4k3/8/8/8/8/8/4P3/4K3 w - - 0 1",
	"7k/8/8/8/8/8/R7/1R2K3 w - - 0 1",
};

struct PerftPosition {
	const char *fen;
	int depth;
};

// same positions as tests/perft.cpp, some of them deeper
constexpr PerftPosition perftPositions[] = {
	{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 5},
	{"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 4},
	{"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5},
	{"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4},
	{"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 5},
};

// scripts/bench.py reads these lines
static void printResult(const std::string &name, uint64_t nodes, Clock::time_point start) {
	std::chrono::duration<double> time = Clock::now() - start;
	std::cout << name << " nodes " << nodes << " time " << time.count()
	          << " nps " << uint64_t(nodes / time.count()) << std::endl;
}

void bench(int depth) {
	nodeCount = 0;
	auto start = Clock::now();
	for (const char *fen : searchFens) {
		clearTranspositionTable();
		findBestMoveIterative(Position::fromFen(fen), SearchLimits {.maxDepth = depth});
	}
	printResult("search depth " + std::to_string(depth), nodeCount, start);

	uint64_t nodes = 0;
	start = Clock::now();
	for (const PerftPosition &p : perftPositions)
		nodes += perft(Position::fromFen(p.fen), p.depth);
	printResult("perft", nodes, start);
}
