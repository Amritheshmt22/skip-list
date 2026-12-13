CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Iinclude

.PHONY: all test bench clean

all: test

build/test_skip_list: tests/test_skip_list.cpp include/skip_list.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) tests/test_skip_list.cpp -o $@

build/bench: bench/bench.cpp include/skip_list.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) bench/bench.cpp -o $@

test: build/test_skip_list
	./build/test_skip_list

bench: build/bench
	./build/bench

clean:
	rm -rf build
