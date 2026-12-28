#include "search.h"
#include "evaluate.h"
#include "move.h"
#include "types.h"
#include <cassert>
#include <cstddef>
#include <vector>

constexpr int MateScore = 100000;

uint64_t nodeCount = 0;

static int scoreMove(const Position &position, Move move) {
	const Board &board = position.getBoard();
	int score = 0;
	if (move.isCapture()) {
		PieceType attacker = typeOf(board.pieceOn(move.from()));
		PieceType victim = move.flag() == EnPassant ? Pawn : typeOf(board.pieceOn(move.to()));
		score += 100 + 10 * searchValues[victim] -
		         searchValues[attacker]; // add 100 so that captures are ahead of quiet moves
	}
	if (move.isPromotion()) {
		PieceType newPiece = move.promotionType();
		score += 100 + 10 * searchValues[newPiece];
	}
	return score;
}

static void sortMoves(const Position &position,
                      std::vector<Move> &moves) { // sort moves in place by score
	int scores[256]; // there won't be more legal moves than that for any given position
	for (size_t i = 0; i < moves.size(); i++) {
		Move move = moves[i];
		int score = scoreMove(position, move);
		size_t j = i;
		while (j > 0 && scores[j - 1] < score) {
			moves[j] = moves[j - 1];
			scores[j] = scores[j - 1];
			j--;
		}
		scores[j] = score;
		moves[j] = move;
	}
}

int negamax(const Position &position, int depth, int ply, int alpha, int beta) {
	nodeCount++;
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()) {
		if (position.isInCheck(position.getSideToMove()))
			return -MateScore + ply;
		else
			return 0;
	}
	if (depth == 0)
		return evaluate(position);
	sortMoves(position, legalMoves);
	int value = -MateScore;
	for (const auto &move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int score = -negamax(next, depth - 1, ply + 1, -beta, -alpha);
		if (score > value)
			value = score;
		alpha = alpha > value ? alpha : value;
		if (alpha >= beta)
			break;
	}
	return value;
}

Move findBestMove(const Position &position, int depth) {
	assert(depth >= 1);
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty())
		return Move();
	sortMoves(position, legalMoves);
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
