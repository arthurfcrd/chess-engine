#pragma once
#include "types.h"
#include <string>

constexpr int makeSquare(int file, int rank) { return rank * 8 + file; }
constexpr int fileOf(int sq) { return sq % 8; }
constexpr int rankOf(int sq) { return sq / 8; }

constexpr bool isOnBoard(int file, int rank) {
	return 0 <= file && file < 8 && 0 <= rank && rank < 8;
}

constexpr int popLsb(ulong &b) {
	int sq = __builtin_ctzll(b); // number of trailing zeros = index of the lowest set bit
	b &= b - 1;
	return sq;
}
constexpr ulong bit(int sq) { return 1ULL << sq; }

int squareFromString(const std::string &s);
std::string squareToString(int sq);

void printBitboard(ulong b);
int popCount(ulong b);

class Board {
private:
	ulong pieces[12] = {};
	ulong occupancy[2] = {};
	Piece mailbox[64];
	ulong hash = 0;
public:
	Board();

	static Board fromFen(const std::string& placement);

	void print() const;
	void putPiece(Piece p, int sq);
	void removePiece(int sq);

	ulong piecesOf(Piece p) const { return pieces[p]; }
	ulong occupancyOf(Color c) const { return occupancy[c]; }
	ulong occupied() const { return occupancyOf(White) | occupancyOf(Black); }

	ulong getHash() const { return hash; }
	Piece pieceOn(int sq) const { return mailbox[sq]; }
	int kingSquare(Color c) const;

	bool hasPieces(Color c) const;
	bool isSquareAttacked(int sq, Color by) const; // is sq attacked by any piece of color by?
};
