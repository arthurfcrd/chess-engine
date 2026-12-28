#include "search.h"
#include "evaluate.h"
#include <cassert>
#include <vector>

constexpr int MateScore = 100000;

int negamax(const Position &position, int depth, int ply){
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()){
		if (position.isInCheck(position.getSideToMove())) return -MateScore + ply;
		else return 0;
	}
	if (depth == 0) return evaluate(position);
	int max = -MateScore;
	for (const auto& move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int score = -negamax(next, depth - 1, ply + 1);
		if (score > max) max = score;
	}
	return max;
}

Move findBestMove(const Position &position, int depth){
	assert(depth >= 1);
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()) return Move();
	Move best;
	int bestEval = -MateScore;
	for (Move move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int score = -negamax(next, depth - 1, 1);
		if (score > bestEval) {
			best = move;
			bestEval = score;
		}
	}
	return best;
}
