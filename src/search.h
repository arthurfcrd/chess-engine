#pragma once
#include "position.h"

int negamax(const Position& position, int depth, int ply, int alpha, int beta); // best score for the side to move
Move findBestMove(const Position& position, int depth);
