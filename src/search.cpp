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
#include <algorithm>

using Time = std::chrono::steady_clock;
using ms = std::chrono::milliseconds;

constexpr int MateScore = 100000;

uint64_t nodeCount = 0;
static Time::time_point deadline;
static bool isTimed;
static bool stopped = false;

static TranspositionTable transpositionTable;

void clearTranspositionTable() {
	transpositionTable.clear();
}

TranspositionEntry TranspositionTable::lookup(const Position& position) const {
	ulong posHash = position.hash();
	TranspositionEntry storedEntry = entries[posHash % tableSize];
	if (storedEntry.fullHash == posHash)
		return storedEntry;
	else
		return TranspositionEntry {};
}

void TranspositionTable::store(const Position& position, int depth, SearchResult result, NodeType type){
	ulong posHash = position.hash();
	TranspositionEntry newEntry {
		.depth = depth,
		.result = result,
		.fullHash = posHash,
		.type = type
	};
	entries[posHash % tableSize] = newEntry;
}

void TranspositionTable::clear() {
	std::fill(entries.begin(), entries.end(), TranspositionEntry {});
}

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

static int scoreMove(const Position &position, Move move, Move firstMove, const SearchContext* context, int ply) {
	if (move == firstMove)
		return 10000000;
	if (move.isQuiet()) {
		if (!context) // quiescence: no killers, no history
			return 0;
		if (move == context->killers[ply][0])
			return 900000;
		if (move == context->killers[ply][1])
			return 800000;
		return context->quietHistory[position.getSideToMove()][move.from()][move.to()];
	}
	const Board &board = position.getBoard();
	int score = 0;
	if (move.isCapture()) {
		PieceType attacker = typeOf(board.pieceOn(move.from()));
		PieceType victim = move.flag() == EnPassant ? Pawn : typeOf(board.pieceOn(move.to()));
		score += 1000000 + 10 * searchValues[victim] -
		         searchValues[attacker]; // add so that captures are ahead of quiet moves
	}
	if (move.isPromotion()) {
		PieceType newPiece = move.promotionType();
		score += 1000000 + 10 * searchValues[newPiece];
	}
	return score;
}

static void sortMoves(const Position &position, std::vector<Move> &moves,
                      Move tryFirst, const SearchContext* context = nullptr, int ply = 0) { // sort moves in place by score
	int scores[256]; // there won't be more legal moves than that for any given position
	for (size_t i = 0; i < moves.size(); i++) {
		Move move = moves[i];
		int score = scoreMove(position, move, tryFirst, context, ply);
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

constexpr int MateThreshold = MateScore - 1000; // beyond this, the score is a mate

// mate scores count plies from the root, but the table needs them from the position itself
static int scoreToTable(int score, int ply) {
	if (score > MateThreshold) return score + ply;
	if (score < -MateThreshold) return score - ply;
	return score;
}

static int scoreFromTable(int score, int ply) {
	if (score > MateThreshold) return score - ply;
	if (score < -MateThreshold) return score + ply;
	return score;
}

static bool isRepetition(const PositionHistory& history, ulong hash, int halfMoveClock) {
	int size = history.size();
	int limit = std::min(size, halfMoveClock);
	for (int i = 4; i <= limit; i += 2)
		// only look at the 2nd repetition because if a side can force a position once, it can usually do it again
		if (history[size - i] == hash)
			return true;
	return false;
}

int negamax(const Position &position, SearchContext& context, int depth, int ply, int alpha, int beta, bool allowNull) {
	if (depth == 0)
		return quiescence(position, ply, alpha,
		                  beta); // still look through possible captures to avoid leaving pieces
		                         // hanging and limit horizon effect
	nodeCount++;
	if (isTimed && shouldStop())
		return 0;

	ulong posHash = position.hash();
	if (isRepetition(context.history, posHash, position.getHalfMoveClock()))
		return 0;

	TranspositionEntry tableEntry = transpositionTable.lookup(position);
	int storedEval = scoreFromTable(tableEntry.result.eval, ply);
	if (position.getHalfMoveClock() < 100 && tableEntry.depth >= depth && (
		tableEntry.type == NodeType::Exact ||
		(tableEntry.type == NodeType::UpperBound && storedEval <= alpha) ||
		(tableEntry.type == NodeType::LowerBound && storedEval >= beta)
	))
		return storedEval;

	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty()) {
		if (position.isInCheck(position.getSideToMove()))
			return -MateScore + ply; // to favor shorter mates
		else
			return 0;
	}

	if (position.getHalfMoveClock() >= 100)
		return 0;

	Move storedBestMove = tableEntry.result.bestMove;
	sortMoves(position, legalMoves, storedBestMove, &context, ply); // look at 'better' moves first to prune more branches
	SearchResult bestResult = {
		.bestMove = Move {},
		.eval = -MateScore
	};

	Color us = position.getSideToMove();
	if (allowNull && depth >= 3 && !position.isInCheck(us) && position.getBoard().hasPieces(us)){
		Position next = position;
		next.makeNullMove();
		context.history.push_back(posHash);
		int nullEval = -negamax(next, context, depth - 3, ply + 1, -beta, -(beta - 1), false);
		context.history.pop_back();
		if (stopped)
			return 0;
		if (nullEval >= beta)
			return nullEval > MateThreshold ? beta : nullEval; // don't trust a mate found by passing
	}

	int savedAlpha = alpha;
	for (const auto &move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		context.history.push_back(posHash);
		int nextEval = -negamax(next, context, depth - 1, ply + 1, -beta, -alpha);
		context.history.pop_back();
		if (stopped)
			return 0;
		if (nextEval > bestResult.eval) {
			bestResult.eval = nextEval;
			bestResult.bestMove = move;
		}
		alpha = alpha > bestResult.eval ? alpha : bestResult.eval;
		if (alpha >= beta) {
			if (move.isQuiet()){
				Killers& killers = context.killers[ply];
				if (move != killers[0]){
					killers[1] = killers[0];
					killers[0] = move;
				}
				int &score = context.quietHistory[position.getSideToMove()][move.from()][move.to()];
				score = std::min(score + depth * depth, 700000); // stays below the killers
			}
			break;
		}
	}
	NodeType type = (
		bestResult.eval >= beta ? NodeType::LowerBound : (
		bestResult.eval <= savedAlpha ? NodeType::UpperBound :
		NodeType::Exact)
	);
	SearchResult resultToStore = SearchResult {.bestMove = bestResult.bestMove, .eval = scoreToTable(bestResult.eval, ply)};
	transpositionTable.store(position, depth, resultToStore, type);
	return bestResult.eval;
}

static SearchResult findBestMoveAtDepth(const Position &position, SearchContext& context, int depth, Move previousBest) {
	assert(depth >= 1);
	std::vector<Move> legalMoves = position.legalMoves();
	if (legalMoves.empty())
		return SearchResult{};
	sortMoves(position, legalMoves, previousBest, &context, 0);
	SearchResult result;
	int bestEval = -MateScore;
	ulong posHash = position.hash();
	for (Move move : legalMoves) {
		Position next = position;
		next.makeMove(move);
		context.history.push_back(posHash);
		int eval = -negamax(next, context, depth - 1, 1, -MateScore, -bestEval);
		context.history.pop_back();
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

Move findBestMoveIterative(const Position &position, SearchLimits limits, PositionHistory history) {
	Time::time_point startTime = Time::now();
	uint64_t startNodeCount = nodeCount;
	isTimed = false;
	stopped = false;
	if (limits.moveTimeMs != -1) {
		deadline = startTime + std::chrono::milliseconds(limits.moveTimeMs);
	}
	int maxDepth = std::min(limits.maxDepth, MaxPly);
	SearchResult result, bestResult;
	SearchContext context = {history, {}, {}};
	for (int depth = 1; depth <= maxDepth; depth++) {
		if (limits.moveTimeMs != -1 && depth > 1)
			isTimed = true;
		result = findBestMoveAtDepth(position, context, depth, result.bestMove);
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
