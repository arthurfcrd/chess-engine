#pragma once
#include <cstdint>
#include <string_view>

using ulong = uint64_t;

enum Color : int { White, Black };

enum PieceType : int { Pawn, Knight, Bishop, Rook, Queen, King };

constexpr std::string_view PieceChars = "PNBRQKpnbrqk.";

enum Piece : uint8_t {
	WhitePawn,
	WhiteKnight,
	WhiteBishop,
	WhiteRook,
	WhiteQueen,
	WhiteKing,
	BlackPawn,
	BlackKnight,
	BlackBishop,
	BlackRook,
	BlackQueen,
	BlackKing,
	NoPiece
};

constexpr char pieceToChar(Piece p) { return PieceChars[p]; }

constexpr Piece makePiece(Color c, PieceType t) { return Piece(c * 6 + t); }
constexpr Color colorOf(Piece p) { return Color(p / 6); }        // not valid for NoPiece
constexpr PieceType typeOf(Piece p) { return PieceType(p % 6); } // not valid for NoPiece
constexpr Color opposite(Color c) { return Color(c ^ 1); }
