#include "attacks.h"
#include "board.h"

constexpr int knightJumps[8][2] = 
	{	{-2,-1}, {-2,1}, {-1,-2}, {-1,2},
		{ 2,-1}, { 2,1}, { 1,-2}, { 1,2}
	};

constexpr int kingJumps[8][2] = 
	{	{-1,-1}, {-1, 0}, {-1,1}, {0,-1},
		{ 0, 1}, { 1,-1}, { 1,0}, { 1,1}
	};

static ulong jumpAttacks(int sq, const int (&jumps)[8][2]) {
	ulong attacked = 0;
	int file = fileOf(sq);
	int rank = rankOf(sq);
	for (const auto &[df, dr] : jumps) {
			if (isOnBoard(file + df, rank + dr))
					attacked |= bit(makeSquare(file + df, rank + dr));
	}
	return attacked;
}

ulong knightAttacks(int sq) { return jumpAttacks(sq, knightJumps); }
ulong kingAttacks(int sq) { return jumpAttacks(sq, kingJumps); }

static ulong slidingAttacks(int sq, ulong occupied, const int (&directions)[4][2]) {
	ulong attacked = 0;
	int file = fileOf(sq);
	int rank = rankOf(sq);
	for (const auto& [df, dr] : directions) {
		int tf = file, tr = rank;
		while (isOnBoard(tf + df, tr + dr)){
			tf += df;
			tr += dr;
			attacked |= bit(makeSquare(tf, tr));
			if ((occupied >> makeSquare(tf, tr)) & 1) break; // don't look further
		}
	}
	return attacked;
}

constexpr int bishopSlides[4][2] = {{-1,-1}, {-1,1}, {1,-1}, {1,1}};
constexpr int rookSlides[4][2] = {{-1,0}, {1,0}, {0,-1}, {0,1}};

ulong bishopAttacks(int sq, ulong occupied) { return slidingAttacks(sq, occupied, bishopSlides); }
ulong rookAttacks(int sq, ulong occupied) { return slidingAttacks(sq, occupied, rookSlides); }
ulong queenAttacks(int sq, ulong occupied) { return bishopAttacks(sq, occupied) | rookAttacks(sq, occupied); }

ulong pawnAttacks(int sq, Color color) {
	ulong attacked = 0;
	int file = fileOf(sq);
	int rank = rankOf(sq);
	int dr = color == White ? 1 : -1;
	for (auto df : {-1, 1}) {
		if (isOnBoard(file + df, rank + dr)) attacked |= bit(makeSquare(file + df, rank + dr));
	}
	return attacked;
}
