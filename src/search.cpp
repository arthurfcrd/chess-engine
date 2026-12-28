#include "search.h"
#include "evaluate.h"
#include <cassert>
#include <vector>

constexpr int MateScore = 100000;

uint64_t nodeCount = 0;

int negamax(const Position &position, int depth, int ply, int alpha, int beta){
	nodeCount++;
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()){
		if (position.isInCheck(position.getSideToMove())) return -MateScore + ply;
		else return 0;
	}
	if (depth == 0) return evaluate(position);
	int value = -MateScore;
	for (const auto& move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int score = -negamax(next, depth - 1, ply + 1, -beta, -alpha);
		if (score > value) value = score;
		alpha = alpha > value ? alpha : value;
		if (alpha >= beta) break;
	}
	return value;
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
		int score = -negamax(next, depth - 1, 1, -MateScore, -bestEval);
		if (score > bestEval) {
			best = move;
			bestEval = score;
		}
	}
	return best;
}
