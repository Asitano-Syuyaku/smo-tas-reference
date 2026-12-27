CXXFLAGS ?= -O2 -Wall -Wextra
# Contraction or fast-math would change the binary32 results.
override CXXFLAGS += -std=c++17 -ffp-contract=off

.build/libsmo.so: api.cpp $(wildcard *.hpp)
	@mkdir -p .build
	$(CXX) $(CXXFLAGS) -fPIC -shared -pthread $< -o $@.$$PPID && mv $@.$$PPID $@
