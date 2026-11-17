CXX ?= g++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -fopenmp

# Set this to the parent directory passed with --scratch.
SCRATCH_DIR ?= hook_scratch

SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(patsubst src/%.cpp,build/%.o,$(SOURCES))
TARGET := build/checker

.PHONY: all checker clean

# Compile and link all sources, including src/main.cpp.
all: $(TARGET)

checker: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/%.o: src/%.cpp Makefile | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p $@

clean:
	$(RM) -r -- build "$(SCRATCH_DIR)"/run_* "$(SCRATCH_DIR)"/order_*

# Recompile affected objects when an included header changes.
-include $(OBJECTS:.o=.d)
