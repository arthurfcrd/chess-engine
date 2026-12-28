#include "uci.h"
#include "position.h"
#include "search.h"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

constexpr const char *startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

void uciLoop() {
	Position position = Position::fromFen(startFen);
	std::string line;
	while (std::getline(std::cin, line)) {
		std::istringstream stream(line);
		std::string command;
		stream >> command;

		if (command == "uci") {
			std::cout << "id name Tilde\n";
			std::cout << "id author Ouloug\n";
			std::cout << "uciok" << std::endl;
		} else if (command == "isready") {
			std::cout << "readyok" << std::endl;
		} else if (command == "position") {
			std::string type;
			stream >> type;
			if (type == "startpos")
				position = Position::fromFen(startFen);
			else if (type == "fen") {
				std::string fen, field;
				for (int i = 0; i < 6 && stream >> field; i++) {
					if (i > 0)
						fen += ' ';
					fen += field;
				}
				position = Position::fromFen(fen);
			}

			std::string word;
			stream >> word; // "moves" or nothing
			if (word == "moves") {
				while (stream >> word) {
					std::vector<Move> moves = position.legalMoves();
					for (Move move : moves) {
						if (move.toString() == word) {
							position.makeMove(move);
							break;
						}
					}
				}
			}
		} else if (command == "go") {
			if (position.legalMoves().empty())
				std::cout << "bestmove 0000" << std::endl;
			else
				std::cout << "bestmove " << findBestMoveIterative(position, 5).toString() << std::endl;
		} else if (command == "quit") {
			break;
		}
	}
}
