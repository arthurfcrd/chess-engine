#include "position.h"
#include "board.h"
#include "types.h"
#include <iostream>
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <string_view>

constexpr std::string_view castlingChars = "KQkq";

Position Position::fromFen(const std::string &fen) {
	Position position;
	std::istringstream stream(fen);
	std::string pieces, side, castlingField, enPassantField;
	int halfMove, fullMove;
	if (!(stream >> pieces >> side >> castlingField >> enPassantField >> halfMove >> fullMove) ||
	    halfMove < 0 || fullMove < 0)
		throw std::invalid_argument("Invalid FEN");
	// board
	position.board = position.board.fromFen(pieces);

	// side to move
	if (side != "w" && side != "b")
		throw std::invalid_argument("Invalid FEN");
	position.sideToMove = side == "w" ? White : Black;

	// castling
	if (castlingField != "-") {
		for (char c : castlingField) {
			size_t i = castlingChars.find(c);
			if (i == std::string_view::npos)
				throw std::invalid_argument("Invalid FEN");
			position.castling |= 1 << i;
		}
	}

	// en passant
	if (enPassantField != "-") {
		int sq = squareFromString(enPassantField);
        if (rankOf(sq) != (position.sideToMove == White ? 5 : 2))
                throw std::invalid_argument("Invalid FEN");
        position.enPassant = sq;
	}

	// halfmove clock
	position.halfMoveClock = halfMove;

	// full move number
	position.fullMoveNumber = fullMove;

	return position;
}

void Position::print() const {
	board.print();

	std::cout << (sideToMove == White ? "White" : "Black") << " to move\n";

	std::cout << "Castling: ";
	if (castling == 0) std::cout << '-';
	else {
		for (int i = 0; i < 4; i++) {
			if (1 & (castling >> i))
				std::cout << castlingChars[i];
		}
	}
	std::cout << "\n";

	std::cout << "En passant: " << (enPassant == NoSquare ? "-" : squareToString(enPassant)) << "\n";

	std::cout << "Half move clock: " << halfMoveClock << "\n";

	if (fullMoveNumber != 0) std::cout << "Move " << fullMoveNumber << "\n";
	std::cout << std::endl;
}
