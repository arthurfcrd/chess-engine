#include "move.h"
#include <string>
#include "board.h"

constexpr std::string_view promotionChars = "nbrq";

std::string Move::toString() const {
	std::string res = squareToString(from()) + squareToString(to());
	if (isPromotion()) res += promotionChars[flag() & 0b11];
	return res;
}
