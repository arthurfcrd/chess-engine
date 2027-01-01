#include "board.h"
#include "attacks.h"
#include "types.h"
#include "zobrist.h"
#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdexcept>

int squareFromString(const std::string &s) {
	if ((s.size() != 2) || (s[0] < 'a' || s[0] > 'h') || (s[1] < '1' || s[1] > '8'))
		throw std::invalid_argument("Invalid square string");

	return makeSquare(s[0] - 'a', s[1] - '1');
}

std::string squareToString(int sq) {
	if (sq < 0 || sq >= 64)
		throw std::invalid_argument("Square out of range");
	std::string s;
	s.push_back(fileOf(sq) + 'a');
	s.push_back(rankOf(sq) + '1');
	return s;
}

int popCount(ulong b) {
	int count = 0;
	while (b) {
		count++;
		b &= b - 1; // reset LS1B
	}
	return count;
}

void printBitboard(ulong b) {
	for (int rank = 7; rank >= 0; rank--) {
		std::cout << rank + 1 << "  ";
		for (int file = 0; file < 8; file++) {
			int sq = makeSquare(file, rank);
			char c = (b >> sq) & 1 ? 'x' : '.';
			std::cout << c << ' ';
		}
		std::cout << '\n';
	}
	std::cout << "\n   a b c d e f g h" << std::endl;
}

Board::Board() {
	for (int sq = 0; sq < 64; sq++) {
		mailbox[sq] = NoPiece;
	}
}

Board Board::fromFen(const std::string &placement) {
	Board board;
	int file = 0, rank = 7;
	for (char c : placement) {
		if ('1' <= c && c <= '8') {
			int empty = c - '0';
			if (empty + file > 8)
				throw std::invalid_argument("Invalid FEN");
			file += empty;
		} else if (c == '/') {
			if (file != 8 || rank == 0)
				throw std::invalid_argument("Invalid FEN");
			rank--;
			file = 0;
		} else {
			size_t p = PieceChars.find(c);
			if (p >= 12 || file >= 8)
				throw std::invalid_argument("Invalid FEN");
			int sq = makeSquare(file, rank);
			board.putPiece((Piece)p, sq);
			file++;
		}
	}
	if (file != 8 || rank != 0)
		throw std::invalid_argument("Invalid FEN");
	return board;
}

void Board::print() const {
	for (int rank = 7; rank >= 0; rank--) {
		std::cout << rank + 1 << "  ";
		for (int file = 0; file < 8; file++) {
			int sq = makeSquare(file, rank);
			std::cout << pieceToChar(mailbox[sq]) << ' ';
		}
		std::cout << "\n";
	}
	std::cout << "\n   a b c d e f g h" << std::endl;
}

void Board::putPiece(Piece p, int sq) {
	if (mailbox[sq] != NoPiece)
		throw std::runtime_error("Square already occupied");
	pieces[p] |= bit(sq);
	occupancy[colorOf(p)] |= bit(sq);
	mailbox[sq] = p;
	hash ^= Zobrist::keys.pieces[p][sq];
}

void Board::removePiece(int sq) {
	Piece p = mailbox[sq];
	if (p == NoPiece)
		return;
	pieces[p] ^= bit(sq);
	occupancy[colorOf(p)] ^= bit(sq);
	mailbox[sq] = NoPiece;
	hash ^= Zobrist::keys.pieces[p][sq];
}

bool Board::isSquareAttacked(int sq, Color by) const {
	ulong occupied = occupancy[White] | occupancy[Black];
	if (knightAttacks(sq) & pieces[makePiece(by, Knight)])
		return true;
	ulong queens = pieces[makePiece(by, Queen)];
	if (bishopAttacks(sq, occupied) & (pieces[makePiece(by, Bishop)] | queens))
		return true;
	if (rookAttacks(sq, occupied) & (pieces[makePiece(by, Rook)] | queens))
		return true;
	if (pawnAttacks(sq, opposite(by)) & pieces[makePiece(by, Pawn)])
		return true;
	if (kingAttacks(sq) & pieces[makePiece(by, King)])
		return true;
	return false;
}

bool Board::hasPieces(Color c) const {
	return piecesOf(makePiece(c, Knight)) | piecesOf(makePiece(c, Bishop))
	 | piecesOf(makePiece(c, Rook)) | piecesOf(makePiece(c, Queen));
}

int Board::kingSquare(Color c) const {
	ulong king = piecesOf(makePiece(c, King));
	assert(king);
	return popLsb(king);
}
