CXX ?= g++
CXXFLAGS = -std=c++11 -Wall -Wextra -Werror

all: test sim

build:
	mkdir -p build

build/test_gate: test/test_gate.cpp gate_firmware/gate_logic.h | build
	$(CXX) $(CXXFLAGS) -o $@ test/test_gate.cpp

build/simulate: sim/simulate_gate.cpp gate_firmware/gate_logic.h | build
	$(CXX) $(CXXFLAGS) -o $@ sim/simulate_gate.cpp

test: build/test_gate
	./build/test_gate

sim: build/simulate
	./build/simulate > results/gate_simulation.csv
	python3 sim/plot_gate.py results/gate_simulation.csv results/gate_simulation.png

clean:
	rm -rf build

.PHONY: all test sim clean
