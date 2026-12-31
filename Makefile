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

# 5 runs of the benchmark, the medians are added to bench.csv
bench: release
	python3 scripts/bench.py

# play two versions against each other, the result is added to matches.csv
# make match, or: make match NEW=3c6e1ac OLD=3ef4ef5, with GAMES=500 for a fixed length
match:
	python3 scripts/match.py $(if $(NEW),--new $(NEW)) $(if $(OLD),--old $(OLD)) $(if $(GAMES),--games $(GAMES))

# play the milestones listed in scripts/history.py against each other (hours, can be resumed)
history:
	python3 scripts/history.py

play: check-gui release
	xboard -fcp ./chess-engine -fd "$(CURDIR)" -fUCI -mode MachineBlack -tc 10 -inc 5

check-gui:
	@command -v xboard > /dev/null && command -v polyglot > /dev/null || { \
		echo "make play needs xboard and polyglot:"; \
		echo "  Ubuntu/Debian: sudo apt install xboard polyglot"; \
		echo "  macOS: brew install --cask xquartz && brew install xboard polyglot"; \
		exit 1; }

.PHONY: debug release test bench match history play check-gui
