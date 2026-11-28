#!/bin/sh
# make_graphs.sh DIR -- the correctness test graphs: the six generator families and counts of the final test
# (tests/FINAL_TESTING.md), seeds 1..N each, written to DIR/<family>-<seed>.clq, and DIR/omega.txt with the clique
# number of every graph from the brute-force solver tests/brute.  Parameters are derived from the seed exactly as in
# tests/one_case.sh.  Needs tests/gen and tests/brute (make).  Check a solver with tests/check_solver.py DIR/omega.txt.
set -e
[ -n "$1" ] || { echo "usage: sh tests/make_graphs.sh DIR"; exit 1; }
d=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"; out=$(cd "$1" && pwd)
: > "$out/omega.txt"
one() {   # family seed
  fam=$1; seed=$2
  n=$(( (seed * 7919) % 64 + 1 ))
  pi=$(( (seed * 104729) % 19 ))
  p=$(echo "$pi" | awk '{printf "%.2f", 0.05 + $1 * 0.05}')
  if [ "$fam" = dense ]; then
    n=$(( (seed * 7919) % 35 + 30 )); p=$(echo "$pi" | awk '{printf "%.2f", 0.60 + $1 * 0.02}')
  fi
  planted=0
  [ $(( seed % 5 )) -eq 0 ] && planted=$(( (seed / 5) % (n + 1) ))
  mode=0
  case $fam in
    symmetric) mode=$(( seed % 2 + 1 )); planted=0 ;;
    latin) mode=4; planted=0; p=$(echo "$pi" | awk '{printf "%.2f", $1 * 0.04}') ;;
    crown) mode=5; planted=0; n=$(( (seed * 7919) % 45 + 20 ))
           p=$(echo "$pi" | awk '{printf "%.2f", 0.30 + $1 * 0.035}') ;;
    kpartite) mode=3; planted=$(( seed % 2 )); n=$(( (seed * 7919) % 45 + 20 ))
              p=$(echo "$pi" | awk '{printf "%.2f", 0.60 + $1 * 0.02}') ;;
  esac
  g="$out/$fam-$seed.clq"
  "$d/gen" $n $p $seed $planted $mode > "$g"
  echo "$fam-$seed.clq $("$d/brute" "$g")" >> "$out/omega.txt"
}
for s in $(seq 1 200); do one gnp $s; done
for s in $(seq 1 150); do one dense $s; done
for s in $(seq 1 200); do one kpartite $s; done
for s in $(seq 1 150); do one latin $s; done
for s in $(seq 1 100); do one symmetric $s; done
for s in $(seq 1 200); do one crown $s; done
echo "$(wc -l < "$out/omega.txt") graphs in $out"
