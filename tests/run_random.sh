#!/bin/sh
# run_random.sh [FIRST_SEED] [COUNT] [BIN] -- random differential testing, at most 48 parallel jobs.
# DENSE=1 in the environment selects dense graphs (n 30..64, p 0.60..0.96).
# MULTI=1 selects k-partite graphs, half with a planted transversal clique (root CSP).
# LATIN=1 selects quasigroup-completion graphs (class families, matching).
# COMPL=1 selects complements of crown-like sparse graphs (the LP reduction of the kernel front end).
# SYMTEST=1 selects symmetric graphs (circulant and twin blow-ups; tests orbit pruning).
first=${1:-1}; count=${2:-2000}; bin=${3:-./cl2-dbg}
d=$(cd "$(dirname "$0")" && pwd)
wd=${TMPDIR:-/tmp}/cl2-rand.$$
mkdir -p $wd
seq $first $((first + count - 1)) | xargs -P ${JOBS:-48} -I{} sh "$d/one_case.sh" {} "$bin" $wd > $wd/log.txt
nf=$(grep -c '^FAIL' $wd/log.txt)
echo "random tests: seeds $first..$((first + count - 1)), bin=$bin, failures: $nf  (log + failing graphs in $wd)"
head -20 $wd/log.txt
