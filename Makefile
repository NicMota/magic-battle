CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude
SOURCES := $(wildcard src/*.cpp)
HEADERS := $(wildcard include/*.hpp)
.PHONY: all test clean
all: magic-battle
magic-battle: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -pthread $(SOURCES) -o $@
test: magic-battle
	./magic-battle --demo
clean:
	rm -f magic-battle
