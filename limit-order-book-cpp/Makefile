CXXFLAGS ?= -std=c++20 -O3 -Wall -Wextra -Wpedantic -pthread
HEADERS := $(wildcard include/*.hpp src/*.hpp)
.PHONY: all demo test benchmark pipeline clean baseline baseline-benchmark sanitize
all: build/book build/pipeline build/benchmark build/cancel_bench
build results:
	mkdir -p $@
build/book: src/replay.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -Iinclude $< -o $@
build/%: src/%.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -Iinclude $< -o $@
build/unit: tests/unit.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -Iinclude $< -o $@
demo: build/book
	./build/book examples/six-events.txt
	./build/book examples/amend.txt
pipeline: build/pipeline
	./build/pipeline
test: build/book build/unit pipeline
	./build/unit
	./build/book examples/six-events.txt > build/actual.txt
	diff -u examples/expected.txt build/actual.txt
	python3 tests/edges.py
	python3 tests/oracle.py
benchmark: build/benchmark build/cancel_bench | results
	./build/benchmark > results/engines.csv
	./build/cancel_bench > results/cancel.csv
	cat results/engines.csv results/cancel.csv
# Smaller C++17 reference with string IDs and stored queue iterators.
BASE_FLAGS := -std=c++17 -O2 -g -Wall -Wextra -Wpedantic
build/baseline/book: baseline/replay.cpp baseline/book.hpp | build
	mkdir -p build/baseline
	$(CXX) $(BASE_FLAGS) $< -o $@
baseline: build/baseline/book
	./build/baseline/book examples/six-events.txt > build/baseline/actual.txt
	diff -u examples/expected.txt build/baseline/actual.txt
	python3 baseline/edges.py ./build/baseline/book
	python3 baseline/differential.py
build/cancel_cpp17: src/cancel_bench.cpp | build
	$(CXX) $(BASE_FLAGS) $< -o $@
baseline-benchmark: build/cancel_cpp17 | results
	./build/cancel_cpp17 > results/cancel-cpp17.csv
	cat results/cancel-cpp17.csv
sanitize: | build
	$(CXX) -std=c++20 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude src/replay.cpp -o build/checked
	python3 tests/oracle.py 10 ./build/checked
clean:
	rm -rf build
