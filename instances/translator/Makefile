# The original DIMACS translator (Tamas Badics, 1993), from
# https://archive.dimacs.rutgers.edu/archive/pub/challenge/graph/translators/binformat/ANSI/
# Only change: MAX_NR_VERTICES 5000 -> 10000 in genbin.h (six graphs here have up to 9877 vertices; the
# original code does not check the limit).  -std=gnu89: the 1993 code uses implicit declarations.
all:
	gcc -std=gnu89 -O2 -w asc2bin.c -o asc2bin
	gcc -std=gnu89 -O2 -w bin2asc.c -o bin2asc
	gcc -std=gnu89 -O2 -w showpreamble.c -o showpreamble
