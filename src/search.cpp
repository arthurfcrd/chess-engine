#include "search.h"
#include "evaluate.h"
#include "move.h"
#include "types.h"
#include <cassert>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

using Time = std::chrono::steady_clock;
using ms = std::chrono::milliseconds;

constexpr int MateScore = 100000;

uint64_t nodeCount = 0;
static Time::time_point deadline;
static bool isTimed;
static bool stopped = false;

struct SearchResult {
	Move bestMove = Move();
	int eval = 0;
};

static bool shouldStop() {
	if (stopped)
		return true;
	if (nodeCount % 1024 != 0)
		return false;
	if (Time::now() >= deadline) {
		stopped = true;
	}
	return stopped;
}

static int scoreMove(const Position &position, Move move, Move firstMove) {
	if (move == firstMove)
		return 1000000;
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

static void sortMoves(const Position &position, std::vector<Move> &moves,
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
	if (isTimed && shouldStop())
		return 0;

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
		if (isTimed && shouldStop())
			return 0;
		if (score >= beta)
			return score;
		alpha = alpha > score ? alpha : score;
		bestEval = bestEval > score ? bestEval : score;
	}
	return bestEval;
}

int negamax(const Position &position, int depth, int ply, int alpha, int beta) {
	if (depth == 0)
		return quiescence(position, ply, alpha,
		                  beta); // still look through possible captures to avoid leaving pieces
		                         // hanging and limit horizon effect
	nodeCount++;
	if (isTimed && shouldStop())
		return 0;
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
		if (stopped)
			return 0;
		if (score > value)
			value = score;
		alpha = alpha > value ? alpha : value;
		if (alpha >= beta)
			break;
	}
	return value;
}

static SearchResult findBestMoveAtDepth(const Position &position, int depth, Move previousBest) {
	assert(depth >= 1);
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty())
		return SearchResult{};
	sortMoves(position, legalMoves, previousBest);
	SearchResult result;
	int bestEval = -MateScore;
	for (Move move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		int eval = -negamax(next, depth - 1, 1, -MateScore, -bestEval);
		if (stopped)
			return SearchResult{};
		if (eval > bestEval) {
			result.bestMove = move;
			result.eval = eval;
			bestEval = eval;
		}
	}
	return result;
}

static void printSearchInfo(int depth, SearchResult result, uint64_t nodes, int64_t elapsedMs) {
	int pliesToMate = MateScore - (result.eval > 0 ? result.eval : -result.eval);
	std::string scoreString;
	int scoreVal;
	if (pliesToMate < 100) {
		scoreString = "mate ";
		scoreVal = (pliesToMate + 1) / 2;
		if (result.eval < 0) scoreVal = -scoreVal;
	} else {
		scoreString = "cp ";
		scoreVal = result.eval;
	}
	std::cout << "info"
		<< " depth " << depth 
		<< " nodes " << nodes 
		<< " score " << scoreString << scoreVal
		<< " time " << elapsedMs;
	if (elapsedMs > 0)
		std::cout << " nps " << nodes * 1000 / elapsedMs;
	std::cout << " pv " << result.bestMove.toString();
	std::cout << std::endl;
}

Move findBestMoveIterative(const Position &position, SearchLimits limits) {
	Time::time_point startTime = Time::now();
	uint64_t startNodeCount = nodeCount;
	isTimed = false;
	stopped = false;
	if (limits.moveTimeMs != -1) {
		deadline = startTime + std::chrono::milliseconds(limits.moveTimeMs);
	}
	int maxDepth = limits.maxDepth;
	SearchResult result, bestResult;
	for (int depth = 1; depth <= maxDepth; depth++) {
		if (limits.moveTimeMs != -1 && depth > 1)
			isTimed = true;
		result = findBestMoveAtDepth(position, depth, result.bestMove);
		if (stopped)
			break;
		bestResult = result;
		if (limits.printInfo) {
			auto elapsed = Time::now() - startTime;
			int64_t elapsedMs = std::chrono::duration_cast<ms>(elapsed).count();
			printSearchInfo(depth, bestResult, nodeCount - startNodeCount, elapsedMs);
		}
	}
	return bestResult.bestMove;
}
