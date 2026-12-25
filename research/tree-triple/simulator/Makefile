CXX ?= g++
CXXFLAGS ?= -O3 -std=c++20 -Wall -Wextra -Wpedantic -ffp-contract=off
SOURCES := $(filter-out src/step1.cpp src/opt.cpp,$(wildcard src/*.cpp))
BUILD ?= .build/obj
OBJECTS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(SOURCES))
.PHONY: all clean
all: kfr_sim
kfr_sim: $(OBJECTS) Makefile
	@set -e; t="$@.tmp.$$$$"; trap 'rm -f "$$t"' EXIT; $(CXX) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o "$$t"; mv -f "$$t" "$@"
$(BUILD)/%.o: src/%.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
-include $(OBJECTS:.o=.d)
clean:
	rm -rf -- .build/obj
	rm -f -- kfr_sim
