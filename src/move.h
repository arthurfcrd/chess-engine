#pragma once
#include "types.h"
#include <string>
#include <cassert>
#include <cstdint>

enum MoveFlag : uint8_t {
	Quiet = 0,
	DoublePush = 1,
	KingCastle = 2,
	QueenCastle = 3,
	Capture = 4,
	EnPassant = 5,
	// 6 and 7 unused
	PromoKnight = 8,
	PromoBishop = 9,
	PromoRook = 10,
	PromoQueen = 11,
	PromoCaptureKnight = 12,
	PromoCaptureBishop = 13,
	PromoCaptureRook = 14,
	PromoCaptureQueen = 15
};

class Move {
private:
	uint16_t data = 0; // bits 0-5: from, 6-11: to, 12-15: flag
public:
	constexpr Move() = default;
	constexpr Move(int from, int to, MoveFlag flag = Quiet)
	    : data(from | (to << 6) | (flag << 12)) {
		assert(0 <= from && from < 64);
		assert(0 <= to && to < 64);
	}

	constexpr bool operator== (const Move& other) const { return data == other.data; }

	constexpr int from() const { return data & 0x3f; }
	constexpr int to() const { return (data >> 6) & 0x3f; }
	constexpr MoveFlag flag() const { return MoveFlag(data >> 12); }
	
	constexpr bool isCapture() const { return flag() & 4; }
	constexpr bool isPromotion() const { return flag() & 8; }
	constexpr bool isQuiet() const { return !isCapture() && !isPromotion(); }
	constexpr PieceType promotionType() const { 
		assert(isPromotion());
		return PieceType(Knight + (flag() & 0b11)); 
	}
	
	std::string toString() const; // "e2e4", "e7e8q"
};

static_assert(Move(SQ_E2, SQ_E4, DoublePush).from() == SQ_E2);
static_assert(Move(SQ_E2, SQ_E4, DoublePush).to() == SQ_E4);
static_assert(Move(SQ_E2, SQ_E4, DoublePush).flag() == DoublePush);
static_assert(Move(SQ_A7, SQ_B8, PromoCaptureQueen).promotionType() == Queen);
