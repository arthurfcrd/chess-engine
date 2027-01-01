#include "position.h"
#include "attacks.h"
#include "board.h"
#include "move.h"
#include "types.h"
#include "zobrist.h"
#include <cassert>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>

constexpr std::string_view castlingChars = "KQkq";

Position Position::fromFen(const std::string &fen) {
	Position position;
	std::istringstream stream(fen);
	std::string pieces, side, castlingField, enPassantField;
	int halfMove = 0, fullMove = 1;
	if (!(stream >> pieces >> side >> castlingField >> enPassantField))
        throw std::invalid_argument("Invalid FEN");
	// the counters are optional
	if (stream >> halfMove)
		stream >> fullMove;
	if (halfMove < 0 || fullMove < 0)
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
	if (castling == 0)
		std::cout << '-';
	else {
		for (int i = 0; i < 4; i++) {
			if (1 & (castling >> i))
				std::cout << castlingChars[i];
		}
	}
	std::cout << "\n";

	std::cout << "En passant: " << (enPassant == NoSquare ? "-" : squareToString(enPassant))
	          << "\n";

	std::cout << "Half move clock: " << halfMoveClock << "\n";

	if (fullMoveNumber != 0)
		std::cout << "Move " << fullMoveNumber << "\n";
	std::cout << std::endl;
}

void Position::makeNullMove() {
	enPassant = NoSquare; // the right to capture en passant only lasts one move
	halfMoveClock = 0;    // don't look for repetitions across a null move
	if (sideToMove == Black) fullMoveNumber++;
	sideToMove = opposite(sideToMove);
}

void Position::makeMove(Move move) {
	// save the moving piece
	Piece piece = board.pieceOn(move.from());
	assert(piece != NoPiece && colorOf(piece) == sideToMove);

	// remove the moving piece
	board.removePiece(move.from());
	
	// remove the captured piece
	if (move.isCapture()) {
		int target = move.to();
		if (move.flag() == EnPassant) {
			if (sideToMove == White) target -= 8;
			else target += 8;
		}
		board.removePiece(target);
	}
	
	// put the piece on to
	if (move.isPromotion()) board.putPiece(makePiece(sideToMove, move.promotionType()), move.to());
	else board.putPiece(piece, move.to());

	// castling
	if (move.flag() == KingCastle) {
		board.removePiece(sideToMove == White ? SQ_H1 : SQ_H8);
		board.putPiece(makePiece(sideToMove, Rook), sideToMove == White ? SQ_F1 : SQ_F8);
	}
	else if (move.flag() == QueenCastle) {
		board.removePiece(sideToMove == White ? SQ_A1 : SQ_A8);
		board.putPiece(makePiece(sideToMove, Rook), sideToMove == White ? SQ_D1 : SQ_D8);
	}

	// update castling rights
	if (piece == WhiteKing) castling &= ~(WhiteKingside | WhiteQueenside);
	if (piece == BlackKing) castling &= ~(BlackKingside | BlackQueenside);
	if (move.from() == SQ_H1 || move.to() == SQ_H1) castling &= ~WhiteKingside;
	if (move.from() == SQ_A1 || move.to() == SQ_A1) castling &= ~WhiteQueenside;
	if (move.from() == SQ_H8 || move.to() == SQ_H8) castling &= ~BlackKingside;
	if (move.from() == SQ_A8 || move.to() == SQ_A8) castling &= ~BlackQueenside;

	// update en passant square
	if (move.flag() == DoublePush) enPassant = (move.to() + move.from()) / 2;
	else enPassant = NoSquare;

	// clocks
	if (move.isCapture() || piece == WhitePawn || piece == BlackPawn) halfMoveClock = 0;
	else halfMoveClock++;

	if (sideToMove == Black) fullMoveNumber++;

	sideToMove = opposite(sideToMove);
}

void Position::addMoves(int from, ulong targets, std::vector<Move>& moves) const {
	while (targets) {
		int target = popLsb(targets);
		moves.push_back(Move(from, target, board.pieceOn(target) == NoPiece ? Quiet : Capture));
	}
}

void Position::generateKnightMoves(std::vector<Move>& moves, ulong squareFilter) const {
	ulong knights = board.piecesOf(makePiece(sideToMove, Knight));
	while (knights) {
		int knightSq = popLsb(knights);
		ulong attacked = knightAttacks(knightSq) & squareFilter; // don't capture your own pieces...
		addMoves(knightSq, attacked, moves);
	}
}

void Position::generateKingMoves(std::vector<Move>& moves, ulong squareFilter) const {
	int kingSq = board.kingSquare(sideToMove);
	ulong attacked = kingAttacks(kingSq) & squareFilter;
	addMoves(kingSq, attacked, moves);
}

void Position::generateBishopMoves(std::vector<Move>& moves, ulong squareFilter) const {
	ulong bishops = board.piecesOf(makePiece(sideToMove, Bishop));
	while (bishops) {
		int bishopSq = popLsb(bishops);
		ulong attacked = bishopAttacks(bishopSq, board.occupied()) & squareFilter;
		addMoves(bishopSq, attacked, moves);
	}
}

void Position::generateRookMoves(std::vector<Move> &moves, ulong squareFilter) const {
	ulong rooks = board.piecesOf(makePiece(sideToMove, Rook));
	while (rooks) {
		int rookSq = popLsb(rooks);
		ulong attacked = rookAttacks(rookSq, board.occupied()) & squareFilter;
		addMoves(rookSq, attacked, moves);
	}
}

static void addPawnMoves(int from, int to, bool capture, std::vector<Move>& moves) {
	if (rankOf(to) == 0 || rankOf(to) == 7) {
		int first = capture ? PromoCaptureKnight : PromoKnight;
		for (int i = 0; i < 4; i++) {
			moves.push_back(Move(from, to, MoveFlag(first + i)));
		}
	}
	else {
		moves.push_back(Move(from, to, capture ? Capture : Quiet));
	}
}

void Position::generatePawnMoves(std::vector<Move> &moves, bool noisyOnly) const {
	ulong pawns = board.piecesOf(makePiece(sideToMove, Pawn));
	int forward = sideToMove == White ? 8 : -8;
	int startingRank = sideToMove == White ? 1 : 6;
	int promotionRank = sideToMove == White ? 7 : 0;
	while (pawns) {
		int pawnSq = popLsb(pawns);
		ulong attacked = pawnAttacks(pawnSq, sideToMove);
		ulong targets = attacked & board.occupancyOf(opposite(sideToMove));
		while (targets) {
			int to = popLsb(targets);
			addPawnMoves(pawnSq, to, true, moves);
		}

		// en passant
		if (enPassant != NoSquare && (attacked & bit(enPassant)))
			moves.push_back(Move(pawnSq, enPassant, EnPassant));

		// pushes
		if ((!noisyOnly || rankOf(pawnSq + forward) == promotionRank) && board.pieceOn(pawnSq + forward) == NoPiece) {
			addPawnMoves(pawnSq, pawnSq + forward, false, moves);
			if (rankOf(pawnSq) == startingRank && board.pieceOn(pawnSq + 2 * forward) == NoPiece)
				moves.push_back(Move(pawnSq, pawnSq + 2 * forward, DoublePush));
		}
	}
}

void Position::generateQueenMoves(std::vector<Move> &moves, ulong squareFilter) const {
	ulong queens = board.piecesOf(makePiece(sideToMove, Queen));
	while (queens) { // there can be multiple queens
		int queenSq = popLsb(queens);
		ulong attacked = queenAttacks(queenSq, board.occupied()) & squareFilter;
		addMoves(queenSq, attacked, moves);
	}
}

void Position::generateCastlingMoves(std::vector<Move>& moves) const {
	bool kingSide = (sideToMove == White ? WhiteKingside : BlackKingside) & castling;
	bool queenSide = (sideToMove == White ? WhiteQueenside : BlackQueenside) & castling;
	int kingSq = board.kingSquare(sideToMove);
	if (isInCheck(sideToMove)) return;
	Color enemy = opposite(sideToMove);
	if (kingSide) {
		ulong targetSquares = bit(kingSq + 1) | bit(kingSq + 2);
		if (!(board.occupied() & targetSquares) 
			&& !board.isSquareAttacked(kingSq + 1, enemy)
			&& !board.isSquareAttacked(kingSq + 2, enemy)
		)
			moves.push_back(Move(kingSq, kingSq + 2, KingCastle));
	}
	if (queenSide) {
		ulong targetSquares = bit(kingSq - 1) | bit(kingSq - 2) | bit(kingSq - 3);
		if (!(board.occupied() & targetSquares) 
			&& !board.isSquareAttacked(kingSq - 1, enemy)
			&& !board.isSquareAttacked(kingSq - 2, enemy)
		)
			moves.push_back(Move(kingSq, kingSq - 2, QueenCastle));
	}
}

std::vector<Move> Position::legalMoves() const {
	std::vector<Move> moves, legal;
	moves.reserve(64);
	legal.reserve(64);

	ulong squareFilter = ~board.occupancyOf(sideToMove);
	generatePawnMoves(moves);
	generateKnightMoves(moves, squareFilter);
	generateBishopMoves(moves, squareFilter);
	generateRookMoves(moves, squareFilter);
	generateQueenMoves(moves, squareFilter);
	generateKingMoves(moves, squareFilter);
	generateCastlingMoves(moves);

	for (Move move : moves) {
		Position after = *this;
		after.makeMove(move);
		if (!after.isInCheck(sideToMove))
			legal.push_back(move);
	}

	return legal;
}

std::vector<Move> Position::legalNoisyMoves() const {
	std::vector <Move> captures, legal;
	captures.reserve(32);
	legal.reserve(32);

	ulong captureFilter = board.occupancyOf(opposite(sideToMove));
	generatePawnMoves(captures, true);
	generateKnightMoves(captures, captureFilter);
	generateBishopMoves(captures, captureFilter);
	generateRookMoves(captures, captureFilter);
	generateQueenMoves(captures, captureFilter);
	generateKingMoves(captures, captureFilter);

	for (Move capture : captures) {
		Position after = *this;
		after.makeMove(capture);
		if (!after.isInCheck(sideToMove))
			legal.push_back(capture);
	}

	return legal;
}

ulong Position::hash() const {
	ulong h = board.getHash();
	h ^= Zobrist::keys.castling[castling];
	if (enPassant != NoSquare
		&& (pawnAttacks(enPassant, opposite(sideToMove)) & board.piecesOf(makePiece(sideToMove, Pawn)))
	)
		h ^= Zobrist::keys.enPassant[fileOf(enPassant)];
	if (sideToMove == Black)
		h ^= Zobrist::keys.blackToMove;
	return h;
}
