#!/bin/sh
# mutants.sh OUTDIR [JOBS] -- final testing step C: deliberately broken copies of the program must be caught by
# the differential harness (tests/one_case.sh; families DENSE, COMPL, MULTI, SYMTEST, LATIN, plain, 80 seeds each, stopping at the first
# family with a failure).  Every mutant gets a fresh
# directory under OUTDIR; prints "mutant <name>: <failures> failing checks" (0 = NOT caught).
out=$1; jobs=${2:-12}
src=$(cd "$(dirname "$0")/.." && pwd)
mut() {   # name file old new
  d=$out/$1; mkdir -p $d || exit 1
  cp $src/src/*.cpp $src/src/*.h $d/ && cp -r $src/tests $d/tests
  python3 -I - "$d/$2" "$3" "$4" <<'PY' || { echo "mutant $1: PATTERN NOT FOUND"; return; }
import sys
p, a, b = sys.argv[1:4]
s = open(p).read()
if s.count(a) != 1: sys.exit(1)
open(p, 'w').write(s.replace(a, b))
PY
  ( cd $d && g++ -std=c++03 -O2 -march=native -DCL2_CHECK -DCL2_NAUTY -I$src/ext/nauty main.cpp graph.cpp color.cpp sat.cpp \
      search.cpp heur.cpp preproc.cpp order.cpp sym.cpp partbound.cpp kernel.cpp mis.cpp $src/ext/nauty/libnautycore.a -o cl2-mut ) || { echo "mutant $1: BUILD FAILED"; return; }
  mkdir -p $d/w; : > $d/log.txt
  # families in order; stop at the first family with a failure (one failing check catches the mutant)
  for fam in DENSE:1 COMPL:1001 MULTI:2001 SYMTEST:3001 LATIN:4001 PLAIN:5001; do
    f=${fam%%:*}; s0=${fam##*:}
    seq $s0 $((s0 + 79)) | env $f=1 xargs -P $jobs -I{} sh $src/tests/one_case.sh {} $d/cl2-mut $d/w >> $d/log.txt 2>&1
    if grep -q '^FAIL' $d/log.txt; then echo "mutant $1: caught in family $f"; return; fi
  done
  echo "mutant $1: NOT CAUGHT (6 families x 80 seeds)"
}
mut lift-fold mis.cpp 'in[r[0]] = 0; in[r[2]] = in[r[3]] = 1; }' 'in[r[0]] = 0; in[r[1]] = 1; }' &
mut lp-swap mis.cpp 'lz[v] == 2) { dyn_remove' 'lz[v] == 1) { dyn_remove' &
mut unconfined mis.cpp 'if (ext == 0) return 1;' 'if (ext <= 1) return 1;' &
mut deg2-take mis.cpp 'if (dyn_adjacent(D, u, w)) { dyn_take' 'if (1) { dyn_take' &
wait
mut orbit search.cpp 'if (orb[u] == orb[v]) { BCLR' 'if (orb[u] == orb[v] || u == v + 1) { BCLR' &
# (the first nogood mutant 'if (pn_on) {' survived: equivalent -- the pn_neg guard is conservative, journal)
mut nogood-incomplete search.cpp '    --pn_pos; pn_v0 = pv0;
    if (stopflag) break;' '    --pn_pos; pn_v0 = pv0;
    if (stopflag && stopflag != 3) break;' &
mut nodekern search.cpp 'if (gained + nk <= need)' 'if (gained + nk <= need + 1)' &
mut kmode-kernel main.cpp 'K > kn_forced ? K - kn_forced : 0;' 'K > kn_forced ? K - kn_forced - 1 : 0;' &
wait
# (the first sat mutant 'nl < kmin - 2' survived: equivalent -- the guard only skips useless absorption, journal)
mut sat-bound sat.cpp 'col[i] = nl + d;' 'col[i] = nl + d - 1;' &
wait
echo '#END'
