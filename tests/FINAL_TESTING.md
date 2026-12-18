# Final testing of cl2 (Claude Clique, phase 4 final program), 25 October 2026

> Record as written on 25 October 2026. Names of that time: `-DMCP_CHECK` is today's `-DCL2_CHECK`; paths under
> `bench/` (`bench/cl2-ph4`, `bench/cl2-ph4-dbg`, `bench/mcp-dbg-cov`: the frozen binaries and a coverage build) are
> files of the working directory, not of this repository; the commissioner is the author.

The mandatory all-switch testing (commissioner, prompt 152; carried out after prompt 169) of the final
program before the phase-4 freeze. Program: tag ph4-final, frozen binaries bench/cl2-ph4, bench/cl2-ph4-dbg.
Every test compares against the brute-force reference tests/brute (random graphs, n <= 64) or against known
clique numbers (real instances). Debug builds: AddressSanitizer + UBSan + proof checker (-DMCP_CHECK).

## A. Every option in the differential harness (tests/one_case.sh)

- 114 command-line options; 174 configurations in tests/one_case.sh plus separate checks for -t 0.001,
  --heur-only, -o FILE and --map FILE. Each configuration in max mode, -k omega (FOUND) and -k omega+1 (NONE).
- Generators: plain G(n,p) 200 seeds, DENSE 150, MULTI (k-partite, root CSP) 200, LATIN (quasigroups, class
  families) 150, SYMTEST (circulants, twin blow-ups) 100, COMPL (complements of crown-like graphs, new: the
  LP reduction of the kernel) 200. Debug build bench/mcp-dbg-cov: **0 program failures**.
- One test bug found and fixed: the new --map check wrote an identity map of n entries, but quasigroup graphs
  have more vertices than n (45 FAIL lines, cl2 correctly stopped with "bad map"); after the fix the 45 graphs
  pass.
- Confirmation with the final debug binary bench/cl2-ph4-dbg (after renaming the program): see the end.

## B. Value options at extreme values (tests/extremes.py)

- Every option taking a value at 0, 1 and 1000000 (time-like options: 2 s), plus --order col/deg/mis,
  --iso-stat 0 0 / 0 1000000, --dump-nodes /dev/null 1000000, -p 1000000, -t 1000000: 182 configurations.
- plain, DENSE, MULTI, 60 seeds each, max / -k omega / -k omega+1, debug build: **0 failures**.

## C. Mutation tests (tests/mutants.sh)

Deliberately broken copies must be caught (stop at the first family with a failure):

| mutant | broken code | caught in |
|---|---|---|
| lift-fold | fold lifting takes v instead of u, w | DENSE |
| lp-swap | LP reduction deletes its 0-vertices | COMPL (not caught before this family existed) |
| unconfined | 'unconfined' accepted with one outside vertex | DENSE |
| deg2-take | degree-2 vertex taken without the triangle test | DENSE |
| orbit | a non-orbit vertex removed with v's orbit | SYMTEST |
| nogood-incomplete | value recorded dead although the restart cutoff interrupted its subtree | DENSE |
| nodekern | in-tree kernel prunes one too early | DENSE |
| kmode-kernel | k-mode target after the kernel one too low | DENSE |
| sat-bound | MaxSAT absorption bound one too low | DENSE |

All 9 caught. Two first-round mutants survived all six families and were found EQUIVALENT (correctness is not
affected): relaxing the absorption guard (nl < kmin-2; the bound only uses the low classes) and recording
finder nogoods also below "class unused" decisions (the guard is conservative). See JOURNAL.md.

## D. Real instances with known omega (tests/real_check.py)

- All 174 configurations x 13 real instances (gen400_p0.9_65, evil-N138, evil-N150, monoton-6, vc-exact_033,
  p_hat300-2, matr-del-8, aim-50-1-6-unsat-1, rand-2-40-8-753-010-60, vc-exact_077, composed-75-01-25-2,
  latin_square_10, qcp-10-67-12_X2) x 3 modes = 6786 runs, 120 s each, optimised build: **0 failures**.
- 315 timeouts, all in deliberately weakened configurations (no heuristic, no racing, no kernel, ...):
  qcp-10-67-12 158, aim-50-1-6-unsat-1 102, gen400_p0.9_65 35, others 20. A timeout reports a clique no
  larger than omega and is not a failure.

## E. Option coverage (tests/coverage.py -> tests/COVERAGE.md)

114 options, 0 uncovered.

## Confirmation with the final binary

bench/cl2-ph4-dbg: plain 100, DENSE 60, COMPL 60, MULTI 40 seeds (all configurations): **0 failures**.

## Addendum, 18 December 2026: word-boundary tests (after the freeze; the program unchanged)

Prompted by an external review: tests/brute handles n <= 64, so the differential harness never exercises bitset rows
of more than one 64-bit word. tests/boundary.py composes graphs of 63-65, 127-129 and 191-193 vertices from parts of
at most 64 vertices (tests/gen, all modes but quasigroups; clique numbers by tests/brute) by union (omega = max),
join (omega = sum) and clique blow-up (omega = t * omega), renumbers them at random, and runs every configuration of
tests/one_case.sh (max mode = omega, -k omega FOUND, -k omega+1 NONE) on the frozen debug build bench/cl2-ph4-dbg.
Result (tests/boundary-run-20261218.txt): 72 graphs, 174 configurations, 37 584 runs: **0 failures**, 1 run over the
120 s cap per run. Two bugs of the new script itself (part sizes above 64) stopped the first attempts before any
cl2 run; fixed.
