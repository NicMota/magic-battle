CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
.PHONY: all test clean
all: magic-battle
magic-battle: main.cpp
	$(CXX) $(CXXFLAGS) -pthread main.cpp -o $@
test: magic-battle
	./magic-battle --demo
clean:
	rm -f magic-battle
