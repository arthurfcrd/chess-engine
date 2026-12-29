#include "perft.h"
#include "position.h"
#include "zobrist.h"
#include <cstdint>
#include <iostream>

struct Test {
	const char *fen;
	int depth;
	uint64_t expected;
};

constexpr Test tests[] = {
	{"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281},
	{"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862},
	{"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4, 43238},
	{"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 3, 9467},
	{"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3, 62379},
};

// piece hash computed from scratch, to check the one updated by putPiece and removePiece
ulong computePieceHash(const Board &board) {
	ulong hash = 0;
	for (int sq = 0; sq < 64; sq++) {
		Piece piece = board.pieceOn(sq);
		if (piece != NoPiece) hash ^= Zobrist::keys.pieces[piece][sq];
	}
	return hash;
}

// is the piece hash right in every position up to this depth?
bool checkHash(const Position &position, int depth) {
	if (position.getBoard().getHash() != computePieceHash(position.getBoard())) return false;
	if (depth == 0) return true;
	for (Move move : position.legalMoves()) {
		Position next = position;
		next.makeMove(move);
		if (!checkHash(next, depth - 1)) return false;
	}
	return true;
}

int main() {
	int failed = 0;
	for (const Test &test : tests) {
		uint64_t nodes = perft(Position::fromFen(test.fen), test.depth);
		bool ok = nodes == test.expected;
		if (!ok) failed++;

		std::cout << (ok ? "ok    " : "FAILED") << "  depth " << test.depth
			  << "  " << nodes << " nodes  " << test.fen << "\n";
		if (!ok) std::cout << "        expected " << test.expected << "\n";

		if (!checkHash(Position::fromFen(test.fen), 3)) {
			failed++;
			std::cout << "FAILED  wrong piece hash  " << test.fen << "\n";
		}
	}

	if (failed) {
		std::cout << failed << " test(s) failed\n";
		return 1;
	}
	std::cout << "All tests passed\n";
	return 0;
}
