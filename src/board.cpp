#include "board.h"
#include "types.h"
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
}

void Board::removePiece(int sq) {
	Piece p = mailbox[sq];
	if (p == NoPiece) return;
	pieces[p] ^= bit(sq);
	occupancy[colorOf(p)] ^= bit(sq);
	mailbox[sq] = NoPiece;
}
