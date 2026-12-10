# Build the record-polynomial checker. Run from this directory, or use
# `make -C record_polynomial <target>` from the repository root.
CXX      ?= g++
RECORDS_FLAGS := -std=c++20 -O3 -march=native -fopenmp
HEADERS  := $(wildcard src/*.hpp)

.PHONY: all record_polynomial_checker test clean
all: record_polynomial_checker
record_polynomial_checker: build/record_polynomial_checker

build:
	mkdir -p build

build/record_polynomial_checker: src/records.cpp $(HEADERS) | build
	$(CXX) $(RECORDS_FLAGS) $(CXXFLAGS) src/records.cpp -o $@

# A run of a few seconds of the self-checks of METHOD.md section 5: every tree and forest of
# order <= 12 is checked against its exact polynomial, and so is about one in 2^8 of the
# larger ones, up to order 18. Three passes, and the cache order 9, which makes the trees of
# order >= 10 large (section 2), make the multi-pass and large-tree code run too.
test: build/record_polynomial_checker
	./build/record_polynomial_checker --max-order 18 --cache-order 9 --self-test 12 --sample-shift 8 --passes 3 --no-progress

clean:
	rm -rf build
