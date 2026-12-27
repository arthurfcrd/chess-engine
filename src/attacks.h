#pragma once
#include "types.h"

ulong knightAttacks(int sq); // bitboard of the squares threatened by a knight on sq
ulong bishopAttacks(int sq, ulong occupied);
ulong rookAttacks(int sq, ulong occupied);
ulong queenAttacks(int sq, ulong occupied);
ulong pawnAttacks(int sq, Color color);
ulong kingAttacks(int sq);
