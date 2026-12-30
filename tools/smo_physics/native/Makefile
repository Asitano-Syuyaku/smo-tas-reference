CXXFLAGS ?= -O2 -Wall -Wextra
# Contraction or fast-math would change the binary32 results.
override CXXFLAGS += -std=c++17 -ffp-contract=off -fno-math-errno

# The export grid must match find.cu and dss.cu.
.build/libdss.so: override CXXFLAGS += -DSMO_GRID_WIDE=260 -DSMO_GRID_TALL=300 -DSMO_NEAR=220
.build/libsmo.so .build/libdss.so: api.cpp $(wildcard *.hpp) Makefile
	@mkdir -p .build
	$(CXX) $(CXXFLAGS) -fPIC -shared -pthread $< -o $@.$$PPID && mv $@.$$PPID $@

.PHONY: find check-find
find: .build/find

.build/find: find.cu $(wildcard *.hpp) Makefile
	@mkdir -p .build
	$(CXX) -x c++ $(CXXFLAGS) -O3 -DSMO_NO_OCTREE -DSMO_CLOUDS=3 -pthread $< -o $@.$$PPID && mv $@.$$PPID $@

check-find: .build/test_find
	./$<

.build/test_find: test_find.cpp $(wildcard *.hpp) Makefile
	@mkdir -p .build
	$(CXX) $(CXXFLAGS) -UNDEBUG -DSMO_NO_OCTREE -DSMO_CLOUDS=3 $< -o $@
