#pragma once
#include "types.h"

namespace Zobrist {

static constexpr ulong splitMix64(ulong& state) {
	state += 0x9e3779b97f4a7c15;
	ulong z = state;
	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9;
	z = (z ^ (z >> 27)) * 0x94d049bb133111eb;
	return z ^ (z >> 31);
}
struct Keys {
	ulong pieces[12][64];
	ulong castling[16];
	ulong enPassant[8];
	ulong blackToMove;
};

constexpr Keys fill() {
	ulong state = 0xfc9a01de758b2f34;
	Keys keys {};
	for (int pc = 0; pc < 12; pc++){
		for (int sq = 0; sq < 64; sq++){
			keys.pieces[pc][sq] = splitMix64(state);
		}
	}
	for (int c = 0; c < 16; c++)
		keys.castling[c] = splitMix64(state);
	for (int c = 0; c < 8; c++)
		keys.enPassant[c] = splitMix64(state);
	keys.blackToMove = splitMix64(state);
	return keys;
}

inline constexpr Keys keys = fill();

} // namespace Zobrist
