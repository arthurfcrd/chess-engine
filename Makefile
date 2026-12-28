FLAGS = -std=c++20 -Wall -Wextra
# everything except main.cpp, so that tests can have their own main
SOURCES = $(filter-out src/main.cpp, $(wildcard src/*.cpp))

debug:
	g++ $(FLAGS) -g -fsanitize=address,undefined src/*.cpp -o chess-engine

release:
	g++ $(FLAGS) -O3 -DNDEBUG src/*.cpp -o chess-engine

test:
	g++ $(FLAGS) -O2 -Isrc tests/perft.cpp $(SOURCES) -o perft.out
	./perft.out
	g++ $(FLAGS) -O2 -Isrc tests/search.cpp $(SOURCES) -o search.out
	./search.out

.PHONY: debug release test
