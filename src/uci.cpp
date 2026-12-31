#include "uci.h"
#include "position.h"
#include "search.h"
#include "types.h"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>

constexpr const char *startFen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
constexpr int latencyMargin = 50;

struct MetaState {
	int wtime = -1;
	int btime = -1;
	int winc = 0;
	int binc = 0;
	int movesToGo = -1;
	int depth = -1;
};

static void handlePosition(std::istringstream &stream, Position &position, PositionHistory& history) {
	std::string word;

	stream >> word;
	if (word == "startpos") {
			position = Position::fromFen(startFen);
			stream >> word; // "moves" or nothing
	} else if (word == "fen") {
		std::string fen;
		while (stream >> word && word != "moves")
			fen += word + ' ';
		try {
			position = Position::fromFen(fen);
		} catch (const std::invalid_argument &) {
			std::cout << "info string invalid FEN" << std::endl;
			return;
		}
	}
	history.clear();
	if (word != "moves")
		return;
	while (stream >> word) {
		std::vector<Move> moves = position.legalMoves();
		for (Move move : moves) {
			if (move.toString() == word) {
				history.push_back(position.hash());
				position.makeMove(move);
				break;
			}
		}
	}
}

static int timeForMove(int remaining, int increment, int movesToGo) {
	int minTime = 1;
	int maxTime = remaining - latencyMargin;
	int time = remaining / (movesToGo == -1 ? 20 : movesToGo);
	time += increment / 2;
	if (time > maxTime)
		time = maxTime;
	if (time < minTime)
		time = minTime;
	return time;
}

static SearchLimits parseGo(std::istringstream &stream, Color sideToMove) {
	SearchLimits limits;
	std::string word;
	MetaState state;
	int value;
	while (stream >> word) {
		if (word == "wtime") {
			stream >> value;
			if (value < 0)
				value = 0;
			state.wtime = value;
		} else if (word == "btime") {
			stream >> value;
			if (value < 0)
				value = 0;
			state.btime = value;
		} else if (word == "movetime") {
			stream >> value;
			if (value > 0) {
				limits.moveTimeMs = value - latencyMargin > 1 ? value - latencyMargin : 1;
				// take latency into account to not answer late
			}
		} else if (word == "infinite") {
			limits.moveTimeMs = -1; // no time limit
		} else if (word == "winc") {
			stream >> value;
			if (value > 0)
				state.winc = value;
		} else if (word == "binc") {
			stream >> value;
			if (value > 0)
				state.binc = value;
		} else if (word == "depth") {
			stream >> value;
			if (value >= 1)
				state.depth = value;
		} else if (word == "movestogo") {
			stream >> value;
			if (value < 1)
				value = -1;
			state.movesToGo = value;
		}
	}
	int remaining = sideToMove == White ? state.wtime : state.btime;
	int increment = sideToMove == White ? state.winc : state.binc;
	if (limits.moveTimeMs == -1 && remaining != -1)
		limits.moveTimeMs = timeForMove(remaining, increment, state.movesToGo);
	if (state.depth != -1)
		limits.maxDepth = state.depth;
	else if (limits.moveTimeMs != -1)
		limits.maxDepth = 64;
	// else keep default of 5

	return limits;
}

static void handleGo(std::istringstream &stream, const Position &position, const PositionHistory& history) {
	SearchLimits limits = parseGo(stream, position.getSideToMove());
	limits.printInfo = true;
	if (position.legalMoves().empty())
		std::cout << "bestmove 0000" << std::endl;
	else {
		Move bestMove = findBestMoveIterative(position, limits, history);
		std::cout << "bestmove " << bestMove.toString() << std::endl;
	}
}

void uciLoop() {
	Position position = Position::fromFen(startFen);
	PositionHistory history = {};
	std::string line;
	while (std::getline(std::cin, line)) {
		std::istringstream stream(line);
		std::string command;
		stream >> command;

		if (command == "uci") {
			std::cout << "id name TildeEngine\n";
			std::cout << "id author Ouloug\n";
			std::cout << "uciok" << std::endl;
		} else if (command == "isready") {
			std::cout << "readyok" << std::endl;
		} else if (command == "position") {
			handlePosition(stream, position, history);
		} else if (command == "go") {
			handleGo(stream, position, history);
		} else if (command == "ucinewgame") {
			clearTranspositionTable();
			history.clear();
			position = Position::fromFen(startFen);
		} else if (command == "quit") {
			break;
		}
	}
}
