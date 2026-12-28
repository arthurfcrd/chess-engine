#include "perft.h"
#include <vector>

uint64_t perft(Position position, int depth) {
	if (depth == 0) return 1ULL;
	uint64_t nodes = 0;
	std::vector<Move> moves = position.legalMoves();
	for (Move move : moves) {
		Position next = position;
		next.makeMove(move);
		nodes += perft(next, depth - 1);
	}
	return nodes;
}
