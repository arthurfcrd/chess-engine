#pragma once
#include "board.h"
#include "move.h"
#include <cstdint>

constexpr int NoSquare = -1;

enum CastlingRight : uint8_t {
        WhiteKingside = 1,
        WhiteQueenside = 2,
        BlackKingside = 4,
        BlackQueenside = 8
};

class Position {
private:
	Board board;
	Color sideToMove = White;
	uint8_t castling = 0;
	int enPassant = NoSquare;
	int halfMoveClock = 0;
	int fullMoveNumber = 1;
public:
        static Position fromFen(const std::string &fen);
        void print() const;

        void makeMove(Move move);
};

