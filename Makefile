# cl2 (Claude Clique, cl^2) -- maximum clique / k-clique program; source in src/, nauty (optional) in ext/
CXX      = g++
STD      = -std=c++03
WARN     = -Wall -Wextra -Wno-unused-parameter
OPT      = -O3 -march=native
SRC      = $(addprefix src/,main.cpp graph.cpp color.cpp sat.cpp search.cpp heur.cpp preproc.cpp order.cpp sym.cpp partbound.cpp kernel.cpp mis.cpp)
# optional external package nauty (ext/get-nauty.sh) for symmetry pruning
ifneq ($(wildcard ext/nauty/nauty.h),)
NAUTYFLAGS = -DCL2_NAUTY -Iext/nauty
NAUTYLIBS  = ext/nauty/libnautycore.a
else
$(warning *** ext/nauty not found: building cl2 WITHOUT symmetry pruning (correct, but much slower on symmetric graphs). Run 'sh ext/get-nauty.sh' and then 'make -B'. ***)
endif
HDR      = src/cl2.h src/bits.h

all: cl2 cl2-dbg tests/brute tests/gen

cl2: $(SRC) $(HDR)
	$(CXX) $(STD) $(WARN) $(OPT) $(NAUTYFLAGS) $(SRC) $(NAUTYLIBS) -o $@

# debug build: sanitizers, used by the random differential tests
cl2-dbg: $(SRC) $(HDR)
	$(CXX) $(STD) $(WARN) -O1 -g -march=native -fsanitize=address,undefined -fno-omit-frame-pointer -DCL2_CHECK $(NAUTYFLAGS) $(SRC) $(NAUTYLIBS) -o $@

tests/brute: tests/brute.cpp
	$(CXX) $(STD) $(WARN) -O2 $< -o $@

tests/gen: tests/gen.cpp
	$(CXX) $(STD) $(WARN) -O2 $< -o $@

clean:
	rm -f cl2 cl2-dbg tests/brute tests/gen

.PHONY: all clean
