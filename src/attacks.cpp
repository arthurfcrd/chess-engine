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

constexpr static ulong jumpAttacks(int sq, const int (&jumps)[8][2]) {
	ulong attacked = 0;
	int file = fileOf(sq);
	int rank = rankOf(sq);
	for (const auto &[df, dr] : jumps) {
			if (isOnBoard(file + df, rank + dr))
					attacked |= bit(makeSquare(file + df, rank + dr));
	}
	return attacked;
}

struct AttackTable {
	ulong king[64];
	ulong pawn[2][64];
	ulong knight[64] ;
};

constexpr AttackTable fillAttackTable() {
	AttackTable attackTable;
	for (int sq = 0; sq < 64; sq++)
		attackTable.knight[sq] = jumpAttacks(sq, knightJumps);

	for (int sq = 0; sq < 64; sq++)
		attackTable.king[sq] = jumpAttacks(sq, kingJumps);

	for (int color = 0; color < 2; color++) {
		for (int sq = 0; sq < 64; sq++) {
			ulong attacked = 0;
			int file = fileOf(sq);
			int rank = rankOf(sq);
			int dr = color == White ? 1 : -1;
			for (auto df : {-1, 1}) {
				if (isOnBoard(file + df, rank + dr)) attacked |= bit(makeSquare(file + df, rank + dr));
			}
			attackTable.pawn[color][sq] = attacked;
		}
	}
	return attackTable;
}

constexpr AttackTable attackTable = fillAttackTable();

ulong knightAttacks(int sq) { return attackTable.knight[sq]; }
ulong kingAttacks(int sq) { return attackTable.king[sq]; }
ulong pawnAttacks(int sq, Color color) { return attackTable.pawn[color][sq]; }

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
