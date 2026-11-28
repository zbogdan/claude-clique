#!/bin/sh
# get-nauty.sh -- fetch and build the external graph-automorphism package nauty (B. McKay,
# A. Piperno; Apache License 2.0) for cl2's optional symmetry pruning (sym.cpp).
#
# Only nauty's core automorphism routines are built and linked (nauty.c nautil.c naugraph.c
# nausparse.c schreier.c naurng.c).  The package also contains code from other clique solvers
# (nautycliquer.c: Cliquer by Niskanen and Ostergard); that part is deliberately not compiled,
# not linked and not used by cl2.
#
# Result: ext/nauty/ with nauty.h and libnautycore.a.  Not committed to the repository.
set -e
V=2_8_9
D=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$D/dl"
cd "$D/dl"
[ -f nauty$V.tar.gz ] || wget -q https://users.cecs.anu.edu.au/~bdm/nauty/nauty$V.tar.gz
rm -rf "nauty$V" && tar -xzf nauty$V.tar.gz
cd "nauty$V"
./configure --quiet > /dev/null          # generates nauty.h for this machine
for f in nauty nautil naugraph nausparse schreier naurng; do
  gcc -O3 -march=native -c $f.c -o $f.o
done
ar rcs libnautycore.a nauty.o nautil.o naugraph.o nausparse.o schreier.o naurng.o
mkdir -p "$D/nauty"
cp nauty.h nausparse.h naututil.h naurng.h schreier.h nautinv.h libnautycore.a "$D/nauty/"
cp COPYRIGHT LICENSE-2.0.txt "$D/nauty/"
echo "nauty $V core built in $D/nauty"
