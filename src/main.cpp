#include "bench.h"
#include "evaluate.h"
#include "uci.h"
#include <cstdlib>
#include <iostream>
#include <string>

constexpr int BenchDepth = 5;

int main(int argc, char **argv) {
	initTables();
	if (argc > 1 && std::string(argv[1]) == "bench") {
		int depth = argc > 2 ? std::atoi(argv[2]) : BenchDepth;
		if (depth < 1) {
			std::cerr << "usage: chess-engine bench [depth]\n";
			return 1;
		}
		bench(depth);
		return 0;
	}
	uciLoop();
}
