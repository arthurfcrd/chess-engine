#pragma once
#include "board.h"
#include "move.h"
#include "types.h"
#include <cstdint>
#include <vector>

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

	void addMoves(int from, ulong targets, std::vector<Move>& moves) const;
	void generateKnightMoves(std::vector<Move>& moves, ulong squareFilter) const; // append to moves
	void generateKingMoves(std::vector<Move>& moves, ulong squareFilter) const; // append to moves
	void generateBishopMoves(std::vector<Move>& moves, ulong squareFilter) const; // append to moves
	void generateRookMoves(std::vector<Move>& moves, ulong squareFilter) const; // append to moves
	void generateQueenMoves(std::vector<Move>& moves, ulong squareFilter) const; // append to moves
	void generatePawnMoves(std::vector<Move>& moves, bool noisyOnly = false) const; // append to moves
	void generateCastlingMoves(std::vector<Move>& moves) const; // append to moves
public:
	static Position fromFen(const std::string &fen);
	void print() const;

	const Board& getBoard() const { return board; }
	Color getSideToMove() const { return sideToMove; }
	int getHalfMoveClock() const { return halfMoveClock; }

	bool isInCheck(Color c) const { return board.isSquareAttacked(board.kingSquare(c), opposite(c)); }
	void makeNullMove();
	void makeMove(Move move);
	std::vector<Move> legalMoves() const;
	std::vector<Move> legalNoisyMoves() const;
	ulong hash() const;
};

