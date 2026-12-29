#pragma once
#include "position.h"
#include <cstdint>

extern uint64_t nodeCount; // positions visited by negamax, reset by the caller

struct SearchLimits {
	int moveTimeMs = -1; // -1 for no limit
	int maxDepth   =  5;
	bool printInfo = false;
};

int quiescence(const Position &position, int ply, int alpha, int beta);
int negamax(const Position& position, int depth, int ply, int alpha, int beta); // best score for the side to move
Move findBestMoveIterative(const Position& position, SearchLimits limits);
