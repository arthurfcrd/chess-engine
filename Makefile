FLAGS = -std=c++20 -Wall -Wextra

debug:
	g++ $(FLAGS) -g -fsanitize=address,undefined src/*.cpp -o chess-engine

release:
	g++ $(FLAGS) -O3 -DNDEBUG src/*.cpp -o chess-engine

.PHONY: debug release
