CXX ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
BUILD := build
HEADERS := $(wildcard bench/IskraBench/*.h)

.PHONY: test bench walkthrough

test: bench hall walkthrough

bench: $(BUILD)/check $(BUILD)/sim
	./$(BUILD)/check
	cd $(BUILD) && ./sim

$(BUILD)/%: bench/test/%.cpp $(HEADERS)
	mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -UNDEBUG $< -o $@

walkthrough:
	python3 -B -m unittest discover -s experiments -p 'test_*.py' -v
	python3 -B experiments/walk.py --demo

.PHONY: hall
hall: $(BUILD)/hall-test
	./$(BUILD)/hall-test

$(BUILD)/hall-test: hall/tests/test.cpp hall/src/observer.hpp
	mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -UNDEBUG $< -o $@
