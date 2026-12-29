#include "search.h"
#include "evaluate.h"
#include "move.h"
#include "types.h"
#include <cassert>
#include <cstddef>
#include <vector>
#include <chrono>

constexpr int MateScore = 100000;

uint64_t nodeCount = 0;
static std::chrono::steady_clock::time_point deadline;
static bool isTimed;
static bool stopped = false;

static bool shouldStop(){
	if (stopped) return true;
	if (nodeCount % 1024 != 0) return false;
	if (std::chrono::steady_clock::now() >= deadline) {
		stopped = true;
	}
	return stopped;
}

static int scoreMove(const Position &position, Move move, Move firstMove) {
	if (move == firstMove) return 1000000;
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
                      std::vector<Move> &moves,
					  Move tryFirst) { // sort moves in place by score
	int scores[256]; // there won't be more legal moves than that for any given position
	for (size_t i = 0; i < moves.size(); i++) {
		Move move = moves[i];
		int score = scoreMove(position, move, tryFirst);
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

int quiescence(const Position &position, int ply, int alpha, int beta) {
	nodeCount++;
	if (isTimed && shouldStop()) return 0;

	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()) {
		if (position.isInCheck(position.getSideToMove()))
			return -MateScore + ply; // to favor shorter mates
		else
			return 0;
	}

	int staticEval = evaluate(position);
	// stand pat
	int bestEval = staticEval;
	if (bestEval >= beta) // doing nothing is already too good for opponent to allow
		return bestEval;
	if (bestEval > alpha)
		alpha = bestEval;

	sortMoves(position, legalMoves, Move());
	for (const auto &move : legalMoves) {
		if (!move.isCapture() && !move.isPromotion())
			continue;
		Position next = position;
		next.makeMove(move);
		int score = -quiescence(next, ply + 1, -beta, -alpha);
		if (isTimed && shouldStop()) return 0;
		if (score >= beta)
			return score;
		alpha = alpha > score ? alpha : score;
		bestEval = bestEval > score ? bestEval : score;
	}
	return bestEval;
}

int negamax(const Position &position, int depth, int ply, int alpha, int beta) {
	if (depth == 0)
		return quiescence(position, ply, alpha, beta); // still look through possible captures to avoid leaving pieces hanging and limit horizon effect
	nodeCount++;
	if (isTimed && shouldStop()) return 0;
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()) {
		if (position.isInCheck(position.getSideToMove()))
			return -MateScore + ply; // to favor shorter mates
		else
			return 0;
	}
	sortMoves(position, legalMoves, Move()); // look at 'better' moves first to prune more branches
	int value = -MateScore;
	for (const auto &move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int score = -negamax(next, depth - 1, ply + 1, -beta, -alpha);
		if (stopped) return 0;
		if (score > value)
			value = score;
		alpha = alpha > value ? alpha : value;
		if (alpha >= beta)
			break;
	}
	return value;
}

static Move findBestMoveAtDepth(const Position &position, int depth, Move previousBest) {
	assert(depth >= 1);
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty())
		return Move();
	sortMoves(position, legalMoves, previousBest);
	Move best;
	int bestEval = -MateScore;
	for (Move move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int score = -negamax(next, depth - 1, 1, -MateScore, -bestEval);
		if (stopped) return Move();
		if (score > bestEval) {
			best = move;
			bestEval = score;
		}
	}
	return best;
}

Move findBestMoveIterative(const Position& position, SearchLimits limits) {
	isTimed = false;
	stopped = false;
	if (limits.moveTimeMs != -1) {
		deadline = std::chrono::steady_clock::now() + 
			std::chrono::milliseconds (limits.moveTimeMs);
	}
	int maxDepth = limits.maxDepth;
	Move bestMove = findBestMoveAtDepth(position, 1, Move()); // run depth 1 with no deadline
	if (limits.moveTimeMs != -1)
		isTimed = true;
	Move searchResult;
	for (int depth = 2; depth <= maxDepth; depth++){
		searchResult = findBestMoveAtDepth(position, depth, bestMove);
		if (stopped)
			break;
		bestMove = searchResult;
	}
	return bestMove;
}
