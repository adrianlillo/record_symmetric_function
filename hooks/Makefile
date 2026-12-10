# Build the hook-coefficient checker. Run from this directory, or use
# `make -C hooks <target>` from the repository root.
CXX ?= g++
HOOKS_FLAGS := -std=c++20 -O2 -Wall -Wextra -fopenmp

SCRATCH_DIR ?= hook_scratch

SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(patsubst src/%.cpp,build/%.o,$(SOURCES))
TARGET := build/hooks_checker

TEST := build/selftest
TEST_OBJECTS := $(filter-out build/main.o,$(OBJECTS))

.PHONY: all hooks_checker test clean

all: $(TARGET)

hooks_checker: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(HOOKS_FLAGS) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/%.o: src/%.cpp Makefile | build
	$(CXX) $(CPPFLAGS) $(HOOKS_FLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

test: $(TEST)
	./$(TEST)

$(TEST): test/selftest.cpp $(TEST_OBJECTS) Makefile | build
	$(CXX) $(CPPFLAGS) $(HOOKS_FLAGS) $(CXXFLAGS) -MMD -MP $(LDFLAGS) test/selftest.cpp $(TEST_OBJECTS) $(LDLIBS) -o $@

build:
	mkdir -p $@

clean:
	$(RM) -r -- build "$(SCRATCH_DIR)"/run_*
	-rmdir -- "$(SCRATCH_DIR)" 2>/dev/null

# Recompile affected objects when an included header changes.
-include $(OBJECTS:.o=.d) $(TEST).d
