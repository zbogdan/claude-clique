# cl2 command-line options

This file documents every command-line option of **cl2** (Claude Clique) as frozen at tag `ph4-final`: 114 options.
The technical report (`cl2-technical-report.pdf`, in this directory) describes the methods and their measurements; this file is the
reference for the switches that turn them on, off or tune them.

Usage: `cl2 [options] graph.clq` (DIMACS, ASCII or binary). Output: comment lines `c ...`, and a result line
`r STATUS SIZE SECONDS NODES`, where STATUS is `OPTIMUM`, `TIMEOUT`, `FOUND` or `NONE` (k mode). Every reported clique
is checked edge by edge against the input graph before it is printed.

**Status** column:
- **default**: part of cl2's default configuration (the switch turns it off or tunes it);
- **off**: an idea that was implemented, measured and not adopted. It is kept switched off so that the measurement can
  be repeated. Each one has its own reason in the report and in `JOURNAL.md`;
- **test**: an option used by the correctness tests (`tests/`);
- **diagnostic**: an analysis aid that writes extra output.

**Version** gives the development version in which the option appeared (v1–v35; ph1 = v3, ph2 = v9, ph3 = v26,
ph4 = v35). No option was ever removed: every option of every earlier version is still accepted.

All 114 options are covered by the differential test harness (`tests/one_case.sh`, `tests/FINAL_TESTING.md`,
`tests/COVERAGE.md`). Options outside the default configuration are tested for correctness only. Their speed was
measured when they were introduced, under the version of that time.

## Basic use

| option | default | status | version | meaning |
|---|---|---|---|---|
| `-k K` | max mode | default | v1 | k-clique mode: find a clique of size ≥ K (`FOUND`) or prove there is none (`NONE`) |
| `-t SECS` | none | default | v1 | time limit; at the limit the best clique found is reported with `TIMEOUT` |
| `-o FILE` | – | default | v1 | also write the clique (1-based vertex ids) to FILE |
| `-p SECS` | 30 | default | v2 | progress line with an estimate of the explored share and of the remaining time every SECS s (0: off) |
| `-v` | off | default | v1 | report every new incumbent clique |
| `--heur-only` | off | test | v1 | run only the initial heuristics and report their clique |

## Search core: colouring bound and MaxSAT reasoning

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--no-sat` | on | default | v1 | switch off MaxSAT-style absorption of branching vertices (inconsistent sets of colour classes) |
| `--fl N` | 2 | default | v2 | failed-literal tests per vertex in the MaxSAT step (0: off) |
| `--flsize S` | 3 | default | v2 | largest colour class tested by failed literals |
| `--satrelax` | off | off | v12 | relaxation of Li–Jiang–Xu (2015): conflicting sets stay usable through extra literals |
| `--no-recolour` | on | default | v1 | switch off re-colouring (Re-NUMBER) of branching vertices into lower classes |
| `--rcmode M` | 1 | default | v1 | re-colouring targets: 1 = only higher classes (as in MCS), 0 = any class |
| `--no-compact` | on | default | v1 | switch off subproblem compaction (renumbering the candidate set into short bit rows) |
| `--cratio X` | 0.5 | default | v1 | compaction when the candidate set has at most X times the current row width |
| `--zgap G` | −1 (off) | off | v2 | class-coverage filter: delete a candidate that misses more than G of the needed colour classes |
| `--filter-depth D` | 0 (off) | off | v2 | node filtering by neighbourhood colouring at depths 1..D |
| `--dom D` | 0 (off) | off | v10 | dominance after each finished branch (McCreesh–Prosser 2016) |
| `--mhit L` | 0 (off) | off | v33 | maximality propagation with must-hit sets of finished vertices |
| `--mhcap C` | 32 | off | v33 | number of must-hit sets kept by `--mhit` |
| `--altcol M` | 0 (off) | off | v33 | extra greedy colouring in degree order as a closing test at a node |

## Preprocessing and complement kernel

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--no-preproc` | on | default | v1 | switch off degree and colour-bound peeling before the search |
| `--rdom` / `--rdom-off` | off | off | v16 | dominance reduction in preprocessing (non-adjacent u, v with N(u) ⊆ N(v): delete u) |
| `--kernel D` | 64 | default | v34 | independent-set reductions on the sparse complement (degree 0/1/2 with folding, unconfined vertices, LP) when its average degree is ≤ D; the kernel is installed only if it removes ≥ 1 % of the vertices |
| `--kernel-off` | – | default | v34 | same as `--kernel 0` |
| `--nodekern D` | 0 (off) | off | v34 | the same reductions at search nodes whose complement is sparse |
| `--nk-max N` | 64 | off | v34 | node kernels up to N vertices are solved exactly (`--nodekern`) |
| `--nk-mode M` | 1 | off | v34 | `--nodekern` gating: 1 = switch off after 2000 tries with < 10 % closed; 3 = only at nodes predicted heavy |

## Initial order and root

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--order deg\|col\|auto` | auto | default | v2 | initial vertex order: degeneracy, colour-sorted (class by class of an iterated-greedy colouring), or automatic; with racing the order decides only which probe comes last |
| `--corder N` | 1 | default | v2 | order of the colour classes in the colour-sorted order: 1 = largest first, 2 = smallest first, 0 = as found |
| `--map FILE` | – | test | v23 | read the initial order from FILE (one vertex id per line) |
| `--order-mis T` | 0 (off) | off | v23 | colour-sorted order from sequential maximum independent sets (budget T s) as a replacement |
| `--mis-nodes N` | 20000 | default | v23 | node limit per class when computing maximum independent sets for the order |
| `--input-seed` / `--input-seed-off` | on | default | v27 | iterated greedy also from the input order; that colouring is used if it is still better after the improvement stage |
| `--root-colour` | – | default | v1 | colouring root (switches the sequential root off) |
| `--root-seq` | off | off | v1 | sequential (MCS-style) root in every configuration |
| `--root-seq-deg` | off | off | v31 | sequential root only in the degeneracy-order configurations |
| `--root-seq-auto` | on | default | v32 | sequential root in the degeneracy-order probes iff the degree coefficient of variation is ≥ `--seq-cv` |
| `--seq-cv X` | 0.08 | default | v32 | threshold for `--root-seq-auto` |
| `--root-doll` | off | off | v31 | Russian-doll search over the colour classes at the root (max mode only) |
| `--doll-rev` | off | off | v31 | `--root-doll` from the last class backwards |

## Heuristics

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--htime X` | 0.5 | default | v1 | budget (s) of the dynamic greedy heuristic |
| `--lstime X` | 1.0 | default | v2 | budget (s) of the k-fixed tabu search |
| `--tabucol T` | 2 | default | v20 | colour-improvement stage (iterated greedy from random orders, then TabuCol), budget T s, when the colour count is close to the best clique |
| `--ils T` | 0 (off) | off | v32 | iterated local search on a sparse complement, budget T s |
| `--ils-mode M` | 0 | off | v32 | 0 = ILS (free insertions, swaps), 1 = NuMVC on the complement |
| `--ils-dmax D` | 32 | off | v32 | `--ils` only if the complement's average degree is ≤ D |
| `--ils-slack S` | 2 | off | v32 | drift below the best before the ILS reverts |
| `--ils-near N` | 0 | off | v32 | perturbation near the current solution |
| `--no-heur` | off | test | v10 | start the search from an empty incumbent (tests the search without help from the heuristics) |
| `--heur-drop` | off | test | v13 | incumbent one below the heuristic's clique (tests the search path that must find it) |

## Symmetry and heavy nodes

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--sym S` | 2 | default | v4 | orbit pruning with automorphism groups from nauty: 0 off, 1 root, 2 root and heavy nodes |
| `--sym-cap` / `--sym-cap-off` | on | default | v26 | limit nauty's time to 10 % of the elapsed time once it exceeds 5 s |
| `--sym-re R` | 0 (off) | off | v35 | recompute the group inside a node after R finished orbits |
| `--gate T` | 1000 | default | v4 | a node is *heavy* when its predicted subtree size is ≥ T nodes (−1: none); used by `--sym 2` and the heavy-node options |
| `--heavy-select` | off | off | v4 | at heavy nodes, choose among four colourings by predicted work |
| `--no-select` | – | off | v4 | switch `--heavy-select` off |
| `--heavy-ig N` | −1 | off | v4 | iterated-greedy passes at heavy nodes (−1: standard colouring) |
| `--heavy-fl N` | −1 | off | v4 | failed literals at heavy nodes (−1: as `--fl`) |
| `--heavy-zgap G` | −1 | off | v4 | coverage filter at heavy nodes (−1: as `--zgap`) |
| `--heavy-filter` | off | off | v4 | node filtering at heavy nodes |
| `--heavy-sort N` | 1 | off | v4 | in the heavy colouring (used only with `--heavy-ig` ≥ 0, so without effect by default): N ≠ 0 sorts the colour classes largest first after the greedy and iterated-greedy passes, so that the largest classes become the low, non-branched classes; 0 keeps the order of the passes. `--heavy-select` sets it per candidate colouring, overriding the option |

## Racing of configurations

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--race T` | 3 | default | v8 | each configuration gets a T-second probe; the learned progress estimate predicts each total, and the best one continues (0: off, the fixed rule decides) |
| `--race-fork` / `--race-fork-off` | on | default | v24 | probes as forked processes that are stopped and resumed (one runs at a time), so the winner continues without a restart |
| `--race-part` / `--race-part-off` | on | default | v11 | extra probe: the preferred order without the k-partite search |
| `--race-mis T` | 2 | default | v23 | extra probe with the sequential-maximum-independent-set order (budget T s; 0: off) |
| `--race-pscale F` | 2 | default | v12 | predictions of probes with the k-partite search divided by F (their estimate is biased) |
| `--race-fl` | off | off | v8 | also race the failed-literal setting |
| `--race-rev` | off | off | v23 | probe the preferred configuration first instead of last |
| `--race-pre T0` | 0 (off) | off | v24 | short pre-round of all configurations |

## k-partite search

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--partite M` | 2 | default | v10 | k-partite search at nodes whose colouring needs exactly the missing number of classes: 0 off, 1 instead of the MaxSAT step, 2 after it |
| `--pfl N` | −1 | default | v10 | failed-vertex tests in the k-partite search (−1: all, 0: off) |
| `--pflmode M` | 0 | default | v11 | 0 = tests to a fixpoint, 1 = one pass per node, 2 = only at the subtree root |
| `--pedge L` | 0 (off) | off | v10 | edge colour index (Szabó–Zaválnij 2022, Prop. 3, and with L = 2 Prop. 4) at k-partite nodes |
| `--pslack S` | 0 (off) | off | v10 | k-partite search also with up to S spare classes |
| `--pmatch` / `--pmatch-off` | on | default | v26 | matching propagation with the class families of the input graph in the k-partite search |
| `--pval` / `--pval-off` | on | default | v14 | value order in the k-partite search: most support first |
| `--pwdeg` / `--pwdeg-off` | off | off | v14 | dom/wdeg class choice (Boussemart et al. 2004) |
| `--pold` | off | off | v27 | the old k-partite search (before the local layout of v27) |
| `--ppre N` | 2 | default | v30 | arc-consistency sweep before a subtree's local layout: 1 one sweep, 2 to the fixpoint (not at the root) |
| `--ppre-off` | – | default | v30 | same as `--ppre 0` |
| `--psparse-off` | on | default | v27 | switch off the sparse-complement mode of the k-partite search |
| `--pstatic` | off | off | v27 | static class order in the k-partite search |
| `--ptie` | off | off | v27 | smallest class, ties broken by the highest index |
| `--pstatic-try N` | 1000 | default | v28 | a k-partite search at the root first tries the static class order for N nodes (0: off) |

## Root CSP and finder

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--rootcsp R` | 4 | default | v13 | root transversal CSP over R extra colourings with best+1 classes (negative: off; 0: without extra colourings) |
| `--csp-gap G` | 4 | default | v15 | *finder*: if a colouring has k classes with best+1 < k ≤ best + max(G, rel × best), search for a k-clique first |
| `--csp-gap-rel X` | 0.1 | default | v27 | relative part of the finder gap (built in as 0.05 from v16, an option from v27) |
| `--csp-gap-off` | – | default | v15 | switch the finder off |
| `--csp-slack S` | 2 | default | v26 | after the finder proves "no k-clique", retry k−1, k−2, … down to S unused classes |
| `--finder-share F` | 0.2 | default | v22 | the finder's budget: max(`--race`, F × time limit); 60 s without a limit (0.1 before v29) |
| `--finder-extend-off` | on | default | v31 | switch off the extension that gives the next slack step at least the time of the previous proof |
| `--prestart N` | 50 | default | v22 | finder restarts with Luby run lengths of N k-partite nodes (0: no restarts) |
| `--pgeom G` | 0 (off) | off | v33 | geometric run lengths N·G^(run−1) instead of Luby |
| `--pnogood` | on | default | v33 | values refuted at the root of a restart run are removed in later runs (unary nogoods) |
| `--pnogood2` | off | off | v33 | also binary nogoods, as deleted edges in a private copy |
| `--pnogood-off` | – | default | v33 | switch nogoods off |
| `--pcol P` | 0 (off) | off | v33 | the finder takes a fresh random colouring every P restart runs |
| `--ortho R` | 2 | default | v26 | class families of the input graph and matching propagation in the root CSP; also seek R orthogonal colourings if `--ortho-time` > 0 (0: off) |
| `--ortho-time T` | 0 | default | v26 | budget per orthogonal colouring (0: none sought) |

## Partition bound (near-joins of small graphs)

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--pbound N` | 1 | default | v10 | partition bound at the root: ω ≤ sum of the parts' clique numbers, parts found in the complement and refined (0: off) |
| `--pbound-dens D` | 0.8 | default | v17 | only on graphs of density ≥ D (0.9 before v17) |
| `--plsearch T` | 20 | default | v19 | local search for a clique of the bound's size, one maximum clique per part (budget T s; 0: off) |

## Diagnostics

| option | default | status | version | meaning |
|---|---|---|---|---|
| `--eta-eval` | off | diagnostic | v3 | with every progress line also print a `c etaeval` line: the learned estimate and the path estimate for B = 1, 1.25, 1.5, 1.75, 2, 2.5, 3, 4 (used to evaluate the estimators) |
| `--eta-beta B` | 1.0 | diagnostic | v3 | estimator shown in the `-p` progress line: 1.0 = the learned estimator (finished siblings predict the rest); B ≠ 1 = the earlier path estimate, in which each child of a node on the current path weighs B^gap (gap = its colour minus the lowest branching colour of the node); rejected as default. Affects only the progress line: racing always uses the learned estimator |
| `--iso-stat L H` | off | diagnostic | v33 | count repeated canonical forms of subproblems at depths L..H |
| `--dump-nodes FILE K` | off | diagnostic | v33 | write every K-th branching node (bound data, candidate set) to FILE |
