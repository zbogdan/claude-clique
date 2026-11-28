#!/bin/sh
# one_case.sh SEED BIN WORKDIR -- one random differential test case.
# Generates a graph from SEED, computes omega with tests/brute, then checks cl2 in several
# configurations (max mode must equal omega; -k omega must be FOUND; -k omega+1 must be NONE).
# Prints nothing on success, "FAIL ..." lines on failure (graph kept in WORKDIR).
seed=$1; bin=$2; wd=$3
d=$(dirname "$0")
export ASAN_OPTIONS=detect_leaks=0
# derive parameters from the seed
n=$(( (seed * 7919) % 64 + 1 ))
pi=$(( (seed * 104729) % 19 ))                      # 0..18  -> p = 0.05..0.95
p=$(echo "$pi" | awk '{printf "%.2f", 0.05 + $1 * 0.05}')
if [ -n "$DENSE" ]; then                            # dense mode: n 30..64, p 0.60..0.96
  n=$(( (seed * 7919) % 35 + 30 ))
  p=$(echo "$pi" | awk '{printf "%.2f", 0.60 + $1 * 0.02}')
fi
planted=0
[ $(( seed % 5 )) -eq 0 ] && planted=$(( (seed / 5) % (n + 1) ))
g=$wd/g$seed.clq
mode=0
if [ -n "$SYMTEST" ]; then mode=$(( seed % 2 + 1 )); planted=0; fi   # symmetric graphs
if [ -n "$LATIN" ]; then mode=4; planted=0; p=$(echo "$pi" | awk '{printf "%.2f", $1 * 0.04}'); fi   # quasigroup completion
if [ -n "$COMPL" ]; then                            # complement of a crown-like sparse graph (LP rule)
  mode=5; planted=0; n=$(( (seed * 7919) % 45 + 20 ))
  p=$(echo "$pi" | awk '{printf "%.2f", 0.30 + $1 * 0.035}')
fi
if [ -n "$MULTI" ]; then                            # k-partite, half with a transversal clique
  mode=3; planted=$(( seed % 2 )); n=$(( (seed * 7919) % 45 + 20 ))
  p=$(echo "$pi" | awk '{printf "%.2f", 0.60 + $1 * 0.02}')
fi
"$d/gen" $n $p $seed $planted $mode > $g
om=$("$d/brute" $g)
fail=0
for cfg in "" "--no-sat" "--no-recolour" "--no-compact" "--no-preproc" "--cratio 0.99" \
           "--no-sat --no-recolour --no-preproc" "--cratio 0.99 --htime 0 --no-preproc" \
           "--zgap 0" "--zgap 3 --htime 0 --no-preproc" "--order col --corder 1 --zgap 1" \
           "--order col --corder 2 --root-colour" "--filter-depth 3 --htime 0" \
           "--root-colour --zgap 2 --cratio 0.99 --no-preproc" \
           "--fl 2" "--fl 50 --flsize 6 --htime 0 --no-preproc" "--fl 4 --order col --corder 1 --rcmode 0" \
           "--lstime 0 --htime 0" "--lstime 0.05 --no-preproc --fl 0" \
           "--gate 0 --htime 0 --lstime 0" "--gate 0 --heavy-ig 3 --heavy-sort 0 --no-preproc --cratio 0.99" \
           "--gate 5 --heavy-fl 20 --heavy-zgap 1 --heavy-filter --lstime 0" \
           "--gate 0 --heavy-select --lstime 0 --htime 0 --no-preproc" \
           "--sym 1" "--sym 2 --gate 0 --lstime 0 --htime 0 --no-preproc" \
           "--sym 2 --gate 5 --heavy-select --cratio 0.99 --order col" \
           "--race 0.01" "--race 0.01 --race-fl --sym 2 --gate 0" \
           "--partite 1" "--partite 1 --pfl -1" "--partite 1 --pfl 2 --lstime 0 --htime 0 --no-preproc" \
           "--partite 1 --sym 2 --gate 0 --order col" \
           "--partite 1 --pfl -1 --pedge 1" "--partite 1 --pedge 2 --lstime 0 --htime 0 --no-preproc" \
           "--partite 1 --pslack 1" "--partite 1 --pslack 3 --pfl -1 --pedge 1 --lstime 0 --no-preproc" \
           "--no-heur --race 0" "--no-heur --partite 1 --pslack 2 --race 0 --no-preproc" \
           "--no-heur --partite 1 --pslack 9 --pfl -1 --pedge 1 --race 0" \
           "--dom 1" "--dom 1 --no-heur --race 0 --sym 2 --gate 0" "--dom 2 --partite 1 --pfl -1 --no-heur --race 0" \
           "--pbound 1" "--pbound 1 --partite 1 --pfl -1 --lstime 0" \
           "--partite 2" "--partite 2 --no-heur --race 0 --pfl 2" \
           "--race 0.01 --race-part" "--race 0.01 --race-part --race-fl --no-heur" \
           "--satrelax" "--satrelax --no-heur --race 0 --fl 4" "--satrelax --fl 0 --partite 0" \
           "--rootcsp -1" "--heur-drop" "--pval-off" "--heur-drop --race 0" "--pwdeg" "--pval-off --pwdeg --heur-drop" "--csp-gap-off" "--pbound-dens 0.5" "--pbound-dens 0 --no-heur" "--pbound-dens 0 --plsearch 1 --heur-drop" "--csp-gap 9 --heur-drop --race 0" "--rootcsp 0 --heur-drop" "--rootcsp 8 --heur-drop --race 0" "--tabucol 0" "--csp-gap 20 --heur-drop --tabucol 1" "--csp-gap 20 --heur-drop --tabucol 1 --race 0" "--csp-gap 20 --heur-drop --prestart 1" "--csp-gap 20 --heur-drop --prestart 1 --race 0 --order col" "--prestart 0 --csp-gap 20 --heur-drop" "--order-mis 2" "--order-mis 2 --race 0 --order col --heur-drop" "--race-mis 2" "--race-mis 2 --heur-drop --csp-gap 20" "--race-fork" "--race-fork --race 0.03 --heur-drop" "--race-fork --race 0.03 --no-heur" "--race-fork --race 0.03 --heur-drop --csp-gap 20" "--ortho 2" "--ortho 2 --heur-drop --csp-gap 20" "--ortho 2 --csp-slack 3 --heur-drop --csp-gap 20 --race 0" "--ortho 1 --csp-slack 9 --no-heur --csp-gap 99 --prestart 1" "--ortho 3 --ortho-time 0.01 --heur-drop --rootcsp 0" "--pmatch" "--pmatch --race 0 --heur-drop --csp-gap-off --rootcsp -1" "--ortho 2 --csp-slack 2 --pmatch --sym-cap" "--ortho 2 --csp-slack 2 --pmatch --sym-cap --heur-drop --csp-gap 20 --race 0.03" "--ortho 0 --pmatch-off --csp-slack 0 --sym-cap-off" "--ortho 0 --pmatch-off --heur-drop --csp-gap 20" "--ortho 2 --ortho-time 0.05 --pmatch-off --csp-slack 5 --no-heur --race 0" "--pold" "--pold --partite 1 --pslack 2 --race 0" "--partite 1 --pslack 2 --race 0 --pflmode 1" "--partite 1 --pslack 3 --pfl -1 --race 0 --no-heur" "--pwdeg --partite 1 --race 0 --heur-drop" "--psparse-off" "--pstatic --race 0 --heur-drop --csp-gap 20" "--pstatic --partite 1 --pslack 2 --race 0" "--input-seed-off --csp-gap-rel 0.3 --heur-drop" "--csp-gap-rel 0.5 --csp-slack 4 --heur-drop --race 0" "--no-recolour --partite 1 --race 0" "--pstatic-try 5 --race 0" "--pstatic-try 1 --partite 1 --pslack 2 --heur-drop" "--ptie --race 0" "--ppre-off" "--ppre 1 --partite 1 --pslack 2 --race 0" "--ppre 2 --partite 1 --pslack 3 --race 0 --heur-drop" "--ppre-off --pstatic --race 0" "--root-seq-deg" "--root-seq" "--root-seq --race 0 --heur-drop" "--root-doll --race 0" "--root-doll --doll-rev --race 0 --heur-drop" "--root-doll --race 0 --no-heur" "--finder-extend-off --csp-gap 20 --heur-drop" "--ils 0.05 --ils-dmax 1000" "--ils 0.05 --ils-mode 1 --ils-dmax 1000" "--ils 0.05 --ils-mode 1 --ils-dmax 1000 --heur-drop" "--root-colour" "--root-seq-auto --seq-cv 0" "--root-seq-auto --seq-cv 0 --race 0 --order deg --no-heur" "--mhit 1" "--mhit 2" "--mhit 2 --race 0 --no-heur" "--mhit 2 --mhcap 1 --race 0 --heur-drop" "--mhit 2 --sym 2 --dom 1 --race 0 --no-heur" "--mhit 2 --root-seq --race 0 --no-heur" "--mhit 2 --root-doll --race 0 --no-heur" "--mhit 2 --partite 0 --race 0 --no-heur" "--mhit 2 --cratio 1 --race 0 --no-heur" "--iso-stat 0 3 --race 0" "--dump-nodes /dev/null 1 --race 0 --no-heur" "--pnogood --csp-gap 20 --heur-drop --prestart 1" "--pnogood2 --csp-gap 20 --heur-drop --prestart 1" "--pnogood2 --csp-slack 3 --csp-gap 20 --heur-drop --race 0 --prestart 1" "--pnogood2 --ortho 2 --csp-gap 20 --heur-drop --prestart 1 --race 0" "--pnogood-off --csp-gap 20 --heur-drop --prestart 1" "--pnogood-off" "--altcol 2 --race 0" "--altcol 1 --no-heur" "--pcol 2 --csp-gap 20 --heur-drop --prestart 1" "--pcol 1 --pnogood-off --csp-gap 20 --heur-drop --prestart 1 --race 0" "--pgeom 1.3 --csp-gap 20 --heur-drop --prestart 1" "--kernel-off" "--kernel-off --race 0 --no-heur" "--kernel 2 --race 0" "--kernel 5 --heur-drop --csp-gap 20 --prestart 1" "--nodekern 64" "--nodekern 64 --nk-max 0 --race 0" "--nodekern 1000 --nk-mode 2 --kernel-off --no-heur --race 0" "--nodekern 4 --nk-max 3 --nk-mode 2 --partite 1 --pslack 2" "--nodekern 64 --nk-mode 3 --gate 0 --race 0" "--nodekern 64 --nk-mode 3 --gate 5 --kernel-off" "--sym-re 8" "--sym-re 64 --sym 2 --gate 0 --race 0" "--eta-beta 1.5 -p 0.0001" "--eta-eval -p 0.0001 -v" "--finder-share 0.01 --csp-gap 20 --heur-drop" "--finder-share 0.9 --csp-gap 20 --heur-drop" "--ils 0.05 --ils-near 3 --ils-slack 2 --ils-dmax 1000" "--input-seed" "--mis-nodes 10 --race-mis 2" "--no-select" "--pval" "--pwdeg-off" "--race-fork-off --race 0.01" "--race-part --race-part-off --race 0.01" "--race-pre 0.01 --race 0.01" "--race-pscale 1 --race 0.01" "--race-rev --race 0.01" "--race-rev --race-fork-off --race 0.01 --heur-drop" "--rdom" "--rdom --no-heur --race 0" "--rdom-off"; do
  r=$($bin $cfg $g | grep '^r ')
  set -- $r
  if [ "$2" != "OPTIMUM" ] || [ "$3" != "$om" ]; then echo "FAIL seed=$seed n=$n p=$p pl=$planted cfg='$cfg' brute=$om got: $r"; fail=1; fi
  if [ "$om" -ge 1 ]; then
    r=$($bin $cfg -k $om $g | grep '^r '); set -- $r
    [ "$2" = "FOUND" ] || { echo "FAIL seed=$seed cfg='$cfg' -k $om (omega) got: $r"; fail=1; }
  fi
  k1=$((om + 1))
  r=$($bin $cfg -k $k1 $g | grep '^r '); set -- $r
  [ "$2" = "NONE" ] || { echo "FAIL seed=$seed cfg='$cfg' -k $k1 (omega+1) got: $r"; fail=1; }
done
# options whose result is not simply OPTIMUM omega
r=$($bin -t 0.001 $g | grep '^r '); set -- $r
if [ "$2" = "OPTIMUM" ]; then [ "$3" = "$om" ] || { echo "FAIL seed=$seed cfg='-t 0.001' brute=$om got: $r"; fail=1; }
elif [ "$2" = "TIMEOUT" ]; then [ "$3" -le "$om" ] || { echo "FAIL seed=$seed cfg='-t 0.001' brute=$om got: $r"; fail=1; }
else echo "FAIL seed=$seed cfg='-t 0.001' got: $r"; fail=1; fi
r=$($bin --heur-only $g | grep '^r '); set -- $r
[ "$3" -le "$om" ] || { echo "FAIL seed=$seed cfg='--heur-only' brute=$om got: $r"; fail=1; }
r=$($bin -o $g.out $g | grep '^r '); set -- $r
if [ "$om" -ge 1 ]; then
  nv=$(tr ' ' '\n' < $g.out | grep -c .); nd=$(tr ' ' '\n' < $g.out | grep . | sort -u | wc -l)
  [ "$nv" = "$om" ] && [ "$nd" = "$om" ] || { echo "FAIL seed=$seed cfg='-o' brute=$om file has $nv ($nd distinct)"; fail=1; }
fi
rm -f $g.out
nv=$(awk '/^p/ {print $3; exit}' $g); seq 0 $((nv - 1)) > $g.map   # (LATIN: more vertices than n)
r=$($bin --kernel-off --map $g.map $g | grep '^r '); set -- $r
[ "$2" = "OPTIMUM" ] && [ "$3" = "$om" ] || { echo "FAIL seed=$seed cfg='--map' brute=$om got: $r"; fail=1; }
rm -f $g.map
[ $fail -eq 0 ] && rm -f $g
exit 0
