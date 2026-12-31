#pragma once
#include "position.h"
#include <cstdint>
#include <vector>

extern uint64_t nodeCount; // positions visited by negamax, reset by the caller

constexpr size_t tableSize = 1 << 20;

struct SearchLimits {
	int moveTimeMs = -1; // -1 for no limit
	int maxDepth   =  5;
	bool printInfo = false;
};

struct SearchResult {
	Move bestMove = Move();
	int eval = 0;
};

enum class NodeType : int {
	Exact,
	LowerBound,
	UpperBound
};

struct TranspositionEntry {
	int depth = 0; // 0 = not seen
	SearchResult result = SearchResult {};
	ulong fullHash = 0ULL;
	NodeType type = NodeType::Exact;
};

using PositionHistory = std::vector<ulong>; // hashes of the positions before the current one

class TranspositionTable {
private:
	std::vector<TranspositionEntry> entries;
public:
	TranspositionTable () : entries(tableSize) {};
	TranspositionEntry lookup(const Position& position) const; // lookup an entry in the table
	void store(const Position& position, int depth, SearchResult result, NodeType type); // store a result in the table
	void clear(); // empty the whole table
};

int quiescence(const Position &position, int ply, int alpha, int beta);
int negamax(const Position& position, PositionHistory& history, int depth, int ply, int alpha, int beta); // best score for the side to move
Move findBestMoveIterative(const Position& position, SearchLimits limits, PositionHistory history = {});

void clearTranspositionTable();
