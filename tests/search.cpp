#include "evaluate.h"
#include "search.h"
#include <iostream>
#include <vector>

constexpr int MateScore = 100000;

// negamax without pruning: slow, but simple enough to be the reference
// (the leaves use the real quiescence search, so this does not test quiescence itself)
static int plainNegamax(const Position &position, int depth, int ply) {
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()) {
		if (position.isInCheck(position.getSideToMove())) return -MateScore + ply;
		else return 0;
	}
	if (depth == 0) return quiescence(position, ply, -MateScore, MateScore);
	int max = -MateScore;
	for (const auto &move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int score = -plainNegamax(next, depth - 1, ply + 1);
		if (score > max) max = score;
	}
	return max;
}

struct Test {
	const char *fen;
	int maxDepth; // the reference is too slow to go deeper on busy positions
};

constexpr Test tests[] = {
	{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 2},
	{"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2},
	{"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 2},
	{"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 2},
	{"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 2},
	{"7k/8/8/8/8/8/R7/1R2K3 w - - 0 1", 3}, // mate in 2
};

int main() {
	initTables();
	int failed = 0;
	for (const Test &test : tests) {
		Position position = Position::fromFen(test.fen);
		for (int depth = 1; depth <= test.maxDepth; depth++) {
			int expected = plainNegamax(position, depth, 0);
			PositionHistory history;
			int actual = negamax(position, history, depth, 0, -MateScore, MateScore);

			// the chosen move must reach the best score too
			Position next = position;
			next.makeMove(findBestMoveIterative(position, SearchLimits {.maxDepth = depth}));
			int best = -plainNegamax(next, depth - 1, 1);

			bool ok = actual == expected && best == expected;
			if (!ok) failed++;

			std::cout << (ok ? "ok    " : "FAILED") << "  depth " << depth
			          << "  score " << actual << "  " << test.fen << "\n";
			if (!ok) std::cout << "        expected " << expected << ", best move gives " << best << "\n";
		}
	}

	if (failed) {
		std::cout << failed << " test(s) failed\n";
		return 1;
	}
	std::cout << "All tests passed\n";
	return 0;
}
