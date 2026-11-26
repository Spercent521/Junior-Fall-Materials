CXX := xcrun clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2
GROUP ?= all
.PHONY: all check clean
all: build/test
build/test: main.cpp $(wildcard ../common/*.hpp) Makefile
	mkdir -p build
	$(CXX) $(CXXFLAGS) main.cpp -o $@
check: build/test
	./build/test $(GROUP)
clean:
	rm -rf build
