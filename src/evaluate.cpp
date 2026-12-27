#include "evaluate.h"
#include "board.h"
#include "types.h"

constexpr int materialValues[6] = {
	100, // pawn
	320, // knight
	330, // bishop
	500, // rook
	900, // queen
	0    // king
};

int evaluate(const Position &position) {
	int eval = 0;
	for (Color color : {White, Black}) {
		for (int i = 0; i < 6; i++) {
			int pieceCount = popCount(position.getBoard().piecesOf(makePiece(color, (PieceType) i)));
			int sign = (color == position.getSideToMove() ? 1 : -1);
			eval += pieceCount * materialValues[i] * sign;
		}
	}
	return eval;
}
