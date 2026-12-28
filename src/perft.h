#pragma once
#include "position.h"
#include <cstdint>

uint64_t perft(Position position, int depth); // number of legal move sequences of this length
