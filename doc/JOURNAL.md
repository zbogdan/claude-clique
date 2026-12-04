# Development journal of cl2 (Claude Clique)

> **Added on publication** (this block only). Everything below the line is the journal exactly as it stood at the
> freeze of the program on 25 October 2026: every prompt of the author, verbatim, and every decision taken in
> response, in order. It was written during the work, under the names used then. This key translates them:
>
> | in the journal | in the repository and the report |
> |---|---|
> | `mcp`, `mcp.h`, `MCP_CHECK`, `MCP_NAUTY`, executable `mcp` | `cl2`, `src/cl2.h`, `CL2_CHECK`, `CL2_NAUTY`, executable `cl2` (renamed on publication; the program builds byte-identical; the debug variable `MCP_ESTDBG` kept its name) |
> | `mcp-vNN`, `bench/mcp-vNN`, tags `vNN` | development version vNN (not in the repository; available from the author) |
> | ph1, ph2, ph3, ph4 | the final programs of the four phases: v3, v9, v26, v35 = cl2 |
> | `sor`, `sor.out`, `sorlm`, `sor-lowmem` | the author's solver *k*clique-seq (2018), and its low-memory build |
> | `clisat-o1`, `clisat-o2` | CliSAT with the DEG and the COLOR initial order |
> | `evil-big`, EVIL v0.9 | the EVIL instances of the author's original construction |
> | the user, the commissioner | the author, Bogdán Zaválnij |
> | source files `main.cpp`, `search.cpp`, ... | `src/main.cpp`, `src/search.cpp`, ... |
> | paths under `bench/`, `doc/*.tex`, `/workspace/...`; logs, result tables, job lists | the working directory of the study, not part of the repository; available from the author on request |
>
> The journal continued after the freeze (final measurements, test suite, report); that part is not published, its
> results are in the technical report.

---

# mcp-c — development journal

Record of the user's prompts (verbatim) and the decisions taken, in order.
Dates are absolute (session started 2026-10-18).

---

## 2026-10-18 — Prompt 1 (plan mode)

> we shall work in mcp-c. You should build a maximum clique program (with possibility of
> searching k-clique). I am interested how good you can build a program by your own. Plan
> your work to do, including testing. For it you can use the directory /scratch/bogdan/test
> where there are several problem files, but you can propose and download other files as
> well. I am interesting in a program, that can solve the rardest problems, that is problems
> solvable under 1 second by a usual program are out of interest.

### Findings before planning
- `/scratch/bogdan/test` does not exist in this container; the instances are in
  `/workspace/test` (same set, mounted differently). Used that.
- `/workspace/mcp-c` was empty — a from-scratch build.
- Toolchain verified by compiling and running: g++ 15.2.0, `-march=native` (AMD EPYC 7643,
  Zen 3: POPCNT/BMI2/AVX2, no AVX-512). Boost 1.84 `dynamic_bitset` needs `-std=c++11`.
- 192 cores, ~1 TB RAM, network reachable.
- `.vc` files in the test set encode verified optima: keller5 = 776-749 = 27,
  monoton-8 = 512-489 = 23, sanr400_0.7 = 400-379 = 21.
- `p_hat300-2.clq.b` is binary DIMACS.

### Questions asked (no answer received) → defaults adopted
1. Design basis → **own code, published ideas allowed** (MCS/BBMC colouring B&B, re-colouring,
   MaxSAT-style inconsistent-subset reasoning, k-core/colour preprocessing); no copied source.
2. k-clique mode → **decision + witness** (`-k K`: a clique of size >= K or proof of none).
3. Parallelism → **sequential**, structured so a parallel layer can be added later.
4. Benchmarks → `/workspace/test` first, downloads later if useful; 10 min dev cap, 1 h final.

### Decisions
- Raw `unsigned long long` bit rows, not `boost::dynamic_bitset`: per-node allocation and
  variable stride are too costly in the inner loop; also avoids the C++11 requirement.
- Flat procedural C++ (no classes, globals for hot state) — matches the user's style.
- Stack ("arena") allocation for per-node buffers: zero malloc in the search.
- Milestones M0 (correctness harness) → M1 (BBMC baseline) → M2 (re-colouring, compaction)
  → M3 (MaxSAT reasoning) → M4 (k-mode preprocessing) → M5 (tuning, final table).
  Each milestone ends with a benchmark CSV compared against the previous one.
- Plan file: `/home/claude/.claude/plans/we-shall-work-in-jaunty-aho.md` (approved).

---

## 2026-10-18 — Prompt 2 (during M0)

> also, while doing this please record this conversation: my prompts and your decisions! the
> computer you are running at is a strong one, but use maximum 48 cores at once for parallell
> testing!

### Decisions
- This journal (`JOURNAL.md`) is the record; appended at every prompt and every milestone.
- All parallel test/benchmark drivers are capped at **48 concurrent processes**
  (`xargs -P 48` or less).

---

## 2026-10-18 — M0 complete: sources + correctness harness

### What was built
- `bits.h` (word ops, BMI2 `pext`), `mcp.h` (globals), `graph.cpp` (ASCII + binary DIMACS,
  degeneracy order, `induce` via `pext`, `permute_graph`), `color.cpp` (bitset greedy colouring
  with `kmin` cut-off, Re-NUMBER re-colouring), `sat.cpp` (UP-based inconsistent-subset
  absorption of branching vertices), `search.cpp` (B&B, arena allocation, compaction),
  `heur.cpp` (static greedy from all vertices + time-budgeted dynamic greedy),
  `preproc.cpp` (degree peeling + neighbourhood-colouring filter to fixpoint), `main.cpp`.
- Decision: all techniques were written up front behind ablation switches (`--no-sat`,
  `--no-recolour`, `--no-compact`, `--no-preproc`). The M1 "baseline" is the same binary with
  all of them off, so milestone comparisons measure exactly one switch at a time.
- SAT soundness argument is written in the header comment of `sat.cpp`: absorbed vertices stay
  in P; bound of remaining branch vertex i = nl + #distinct colours among ord[0..i].

### Verification
- Edge cases: empty graph (0), 1 vertex, 5 isolated, K4 + self-loop, C5 with CRLF + `p col`: all correct.
- Binary reader: `p_hat300-2.clq.b` gives the same m and omega (25) as the ASCII file.
- `tests/brute.cpp` (naive include/exclude, n <= 64, shares no code), `tests/gen.cpp` (seeded G(n,p)
  + planted clique), `tests/run_random.sh` (xargs -P 48): each graph is checked in 8 option
  configurations x {max mode, -k omega, -k omega+1}.
- Results under ASan+UBSan: 2000 mixed graphs and 2000 dense graphs (`DENSE=1`): **0 failures**.
- Path coverage (300 graphs): SAT absorption fired in 174, re-colouring in 132, compaction in 129.
- Mutation test (harness must catch deliberately broken code), 500 seeds each:
  sat bound off by one → 80 failures; non-disjoint subsets → 8 (mixed) / 48 (dense);
  re-colouring ignores conflict → 82; shifted compaction map → 86 (also caught by the verifier).
  Decision: added `DENSE=1` mode because the mixed set exercised the SAT path too weakly.

### Benchmark harness
- `bench/known.txt` (optima; `?` where I have no trusted value), `bench/run.sh` (CSV, internal
  `-t` limit + external `timeout`, <= 48 jobs), `bench/compare.py` (side-by-side + speedup).

---

## 2026-10-18 — Prompts 3 and 4 (during the first benchmark run)

> one addition: please let the program report running time as well as other statistics, for
> example the size of the search tree!

> second addition: if the program running for very long, can we have some method that can show
> how long it would go? any hint about it would be usefull.

### Decisions
- End-of-run statistics block: per-phase times (read / heuristic / preprocessing / search),
  search tree (nodes, leaves, max depth, nodes/s), technique counters (SAT attempts and
  absorptions, re-colourings, compactions).
- Progress reporting `-p SECS`: periodic line with the explored fraction of the tree, estimated
  from the current path (at every depth: branches completed / branches total, each level's
  share weighted by the product of the shares above it), plus an ETA extrapolated linearly.
  Such estimators are known to be crude for B&B (subtrees are very unequal; the first,
  highest-colour branches are the largest), so the estimator is validated empirically: its
  predictions are logged on runs of known length and compared with the real end time.
- Development happens on a separate build while the benchmark runs, so the running benchmark's
  `./mcp` binary is not replaced midway.

---

## 2026-10-18 — First benchmark (M1 baseline vs all techniques), root ordering, calibration

### Benchmark v1 (51 instances, 600 s cap, 2 x 24 jobs)
- No wrong answers. All-techniques vs baseline: 1.1-9.5x faster (MANN_a45 75 s -> 7.9 s,
  sanr200_0.9 18.6 -> 3.6 s, p_hat700-3 517 -> 242 s). Unsolved in 600 s by both: brock800_3/4,
  keller5, MANN_a81, latin_square_10, p_hat1000-3, p_hat1500-2/3, monoton-8/9, matr-del-9,
  2dc.2048, rand-n1000-p0.6 and some other dense random graphs.
- Concern: throughput (p_hat1000-2: 74k nodes/s) and node counts look an order of magnitude worse
  than I remember published bitset solvers to be.
- Root ordering (MCS-style: branch vertex i against 0..i-1, reverse degeneracy order, bound
  min(prefix colours, back-degree+1)) added as default (`--root-colour` restores old):
  p_hat500-3 26.8 -> 20.8 s, p_hat1000-2 34.8 -> 23.7 s, sanr unchanged.
- Tried to calibrate against published tables via web: papers came only as compressed PDFs
  and no PDF tools are installed — abandoned.
- gprof unusable (musl has no gcrt1.o); used ablation instead. p_hat1000-2:
  default 23.7 s / 1.62M nodes; --no-sat 39.0 s / 7.5M; --no-recolour 19.7 s / 2.19M;
  --no-compact 28.7 s; nothing 53.6 s / 14.1M.
  -> SAT pays (4.6x fewer nodes, 2.8x slower per node); re-colouring is a net loss when SAT is on.

## 2026-10-18 — Prompt 5

> The web-only-optima was only meant as a first comparision, although the reported times should
> be more different than one magnitude. If you would like to compare against some program the
> CliSAT is one of the best to my knowledge.

### Decisions
- Download and build CliSAT (San Segundo et al.) in its own directory as a reference solver,
  run on the same machine with the same cap. Used only as a yardstick: no code taken from it.

---

## 2026-10-18 — CliSAT set up; statistics + progress implemented; Prompt 6

### CliSAT as reference
- `psanse/CliSAT` on GitHub ships only release binaries (glibc, Ubuntu 22.04). The container is
  musl, so Debian 12 `libc6`, `libstdc++6`, `libgcc-s1` .debs were unpacked into
  `/workspace/ref/glibc-root` (no system change) and the binary is started through that loader:
  wrapper `/workspace/ref/clisat FILE TL ORDER HEUR`.
- Its README example: keller5 in 23 s / 222k steps (mcp: unsolved in 600 s).
- First head-to-head (sequential, same machine):
  sanr400_0.7: mcp 37 s / 11.7M nodes vs CliSAT 60 s (DEG-SORT) / 141 s (COLOR-SORT);
  p_hat500-3: mcp 21 s / 1.31M vs CliSAT 9.6 s / 77k.
  -> mcp competitive on random graphs (throughput), clearly behind on structured ones
     (pruning power per node). That is where the work goes.
- `bench/run_clisat.sh`: same CSV as run.sh; CliSAT prints no timeout flag, so
  t_search >= limit counts as TIMEOUT. Runtime = t_par + t_pp + t_search.

### Statistics and progress (prompts 3, 4)
- End-of-run block: time per phase, clique and time found, preprocessing reduction, tree
  (nodes, branching nodes, leaves, max depth, nodes/s), SAT attempts/absorptions,
  re-colour attempts/moves, compactions, filtered candidates.
- `-p SECS` (default 30): "c progress" line with elapsed, nodes, rate, best, depth,
  root branches done/total, estimated explored share, ETA.
  First check, p_hat500-3 (20.7 s): predicted total ranged 16-26 s over the run.

### Node filtering (in progress)
- `--filter-depth D`: at nodes of depth 1..D delete candidates u whose N(u)&P cannot supply the
  best-|C| vertices still needed (greedy colouring, early stop), to a fixpoint. Removes useless
  vertices from the sibling candidate sets too, which branch-time pruning cannot do.

### Prompt 6
> I think the part "ts(s):" is reporting the time of the search. the tp maybe preconditioning,
> the tr I do not know right now.

- Confirmed from CliSAT's readme: ts = search, tp = pre-processing, tr = parsing; the 2024 binary
  prints them as t_search, t_pp, t_par. The comparison uses their sum, as mcp's reported time
  also covers reading to finish.

---

## 2026-10-18 — CliSAT full reference run; tuning set; orderings; harness bug

### CliSAT on all 51 instances (600 s cap, both orderings) vs mcp v1
- No wrong answers from either solver.
- mcp v1 best on random graphs (2-3x faster than CliSAT), MANN_a45 (7.9 vs 10.0 s).
- CliSAT DEG-SORT ~2-3x faster on p_hat-2/-3 and matr-del-8.
- CliSAT COLOR-SORT alone solves keller5 (28 s), latin_square_10 (2.7 s), monoton-8 (186 s);
  CliSAT DEG-SORT fails on those exactly like mcp -> decisive factor = initial ordering.
- Neither solves brock800_3/4, MANN_a81, p_hat1000-3, p_hat1500-2/3, monoton-9, matr-del-9, 2dc.2048.

### Experiments
- Node filtering (`--filter-depth`): no gain (p_hat500-3: D=1 same, D=2 2x slower, D=3 11x slower). Off.
- Colour-sorted order (`order.cpp`, Culberson iterated greedy, vertices numbered class by class):
  class order matters: largest-class-first gives latin_square_10 18.7 s, monoton-7 2.7 s.
- Class-coverage filter (`--zgap`): delete u if more than (#colours - needed) classes hold no
  neighbour of u. Sound (harness + mutation test: 124 failures caught for an off-by-one), but
  slower on every tuning instance. Kept as an option, off.
- Tuning set `bench/tune.txt` (16, later 18 instances incl. CliSAT-repo DIMACS brock400_1/4,
  C250.9, gen400_p0.9_55, san1000, dsjc1000.5, hamming10-2; 300 s cap; `bench/tune.sh`).
- Sweep 1: root by colouring (G) best: 15/16 solved, sum 1043 s vs default-then 14/16, 1321 s.
  **Decision: revert root default to colouring** — the reverse-degeneracy root (adopted earlier on
  2 p_hat instances only) was a wrong call; `--root-seq` keeps it available.
- Diagnostic: ratio (greedy colours in degeneracy order) / (iterated greedy colours) is >= 1.46
  on all instances where colour order wins (keller5 3.84, latin 1.97, monoton-8 1.70,
  monoton-7 1.46) and <= 1.28 on all others. **Decision: `--order auto` = colour order iff
  ratio >= 1.35** (fitted on few instances; to re-check on the full set).

### Harness bug found and fixed
- Parallel `run.sh` calls sharing one label each rewrote the CSV at the end -> lost rows
  (2 of 7 configs empty in sweep 1). Now logs are the source of truth and `bench/mkcsv.sh`
  builds the CSV once, single writer. All CSVs rebuilt; earlier ones were unaffected.

---

## 2026-10-18 — Sweep 2, profiling, re-colouring cost, failed literals, certificate checker

### Sweep 2 (18 instances incl. keller5, monoton-8; colouring root as default)
- H default 15/18 solved, sum 1649 s; without re-colouring 14/18, 1851 s (re-colouring pays
  with the colouring root); colour order largest-class-first is the best colour variant
  (monoton-8 236 s vs CliSAT 186 s; latin_square_10 19 s; monoton-7 2.8 s); other class orders
  much worse. keller5 unsolved by every configuration (progress estimate: ~14 min total).

### Profiling
- gprof unusable (musl); `valgrind --tool=callgrind` works, but `callgrind_annotate` (Perl) is
  missing -> wrote `scratchpad/cgsum.py` (self cost per function) and `cglines.py` (per line).
- colour_sort 54-64 % of time; inside it re-colouring ~35-40 % of total on p_hat300-3
  (`bs_and_empty` in the k2 loop); SAT ~20 %.
- Decision: re-colouring tries only target classes k2 > k1 (as in MCS; `--rcmode 1`, default;
  `--rcmode 0` = any class): p_hat500-3 26.7 -> 23.4 s, nodes +0.5 %.

### Failed-literal detection (`--fl N`, `--flsize S`)
- `sat.cpp` restructured into propagate / analyze / restore. If UP from v gives no conflict,
  classes with 2..S live literals are tested: every live literal assumed in turn; all fail ->
  inconsistent subset = class + all conflict reasons + reasons why the class's other literals
  are already false.
- Harness: 0 failures; FL fires on 136/300 dense graphs. Mutation test: "one failing branch
  suffices" caught (918); **"omit reasons of already-false literals" NOT caught** end-to-end,
  although unsound -> the end-to-end harness is too weak for subtle proof bugs.
- Decision: certificate checker in the debug build (`-DMCP_CHECK`): every claimed inconsistent
  subset is verified by exhaustive search (no clique containing v meets all its clauses).
  Real code: 2000 graphs pass. The previously undetected mutant now fails 221/500.

### Process notes
- `pkill -f PATTERN` killed my own shell twice (pattern occurred in its own command line);
  avoid. A `rm -rf $VAR` was blocked by the safety check; mutants now go to fresh
  `mktemp -d -p` directories instead of being removed.

---

## 2026-10-18 — Prompt 7

> note, that subsecond results are not interesting to be compared! so if for some tests the time
> doubles (from .1 to .2) that is not interesting, especially if on harder instances the second is
> better! we aim at the hardest problems!

### Decisions
- `bench/compare.py` now hides instances that every compared run solved in < 1 s (`--min S`).
- Fixed costs that only show on trivial instances (iterated-greedy colouring, ~1 s tabu search)
  are accepted when they help hard ones (they gave gen400_* in ~1 s and better bounds on all
  unsolved instances).

---

## 2026-10-18 — v2/v3 benchmarks, tabu search, colouring certificate, progress estimator

### v2 (auto order + failed literals default)
- New solves vs v1: keller5 249 s, latin_square_10 12.6 s, monoton-8 211 s. No wrong answers.
- gen400_p0.9_55: mcp 65 s vs CliSAT 0.06 s. Diagnosis: incumbent (greedy 50, ω 55); with -k 56
  the proof takes 12.5 s; and iterated greedy colours it with exactly 55 colours, so the optimum
  clique + that colouring is already a proof (CliSAT's AMTS heuristic finds 55).

### Changes
- k-fixed tabu search (`heur.cpp`, own implementation of the AMTS-type idea): swap moves,
  tabu tenure 7 + rand(missing edges), restarts; k = best+1, ... up to the colouring bound;
  `--lstime` (1 s); per-k cap max(100000, 1000 n) moves (otherwise every run burned the whole
  budget trying ω+1 — made the test harness ~20x slower).
  Finds optimum on gen400_55/65/75, C250.9, C500.9 (57), p_hat1500-3 (94), hamming10-4 (40);
  not on brock (designed against heuristics) and MANN_a45 (342).
- Colouring certificate: best >= iterated-greedy colours -> OPTIMUM without search
  (k-mode: K > colours -> NONE).
- Iterated greedy stops after 300 iterations without improvement.

### v3 results (60 instances, 600 s): see README "Results". No wrong answers.
- gen400_* ~1 s (certificate); better lower bounds on all unsolved instances
  (p_hat1000-3 68, p_hat1500-3 94, matr-del-9 52 ...).
- Hard instances (fastest solver >= 1 s): mcp faster on 18, CliSAT on 10, neither solves 14.

### Progress estimator (prompt 4)
- v2 logs: uniform-weight estimator pessimistic ~5x (geo-mean), within 2x only 13-19 %.
- Tried weights beta^gap: fails (root gaps span ~50 colours on p_hat; beta=1.25 already wildly
  optimistic).
- Implemented learned estimator: for nodes of depth <= 3, child feature x_j = |P_j & N(v_j)|
  (computable in advance), ln(1+size) fitted linearly on finished siblings, unfinished predicted,
  running child recursive; bug found (running child extrapolated by uniform share ~0 -> 1e9);
  fixed by counting the running deepest child as spent nodes.
- Evaluation (`--eta-eval`, 22 runs, `bench/eta_eval2.py`): learned geo-mean ratio 1.89 / 1.47 /
  1.48 / 1.15 at 10/25/50/75 %; within 2x: 40/67/76/90 % (uniform: 13/19/19/19 %).
  **Decision: learned estimator is the default in the progress line.**

### Verification of this state
- Random differential: 4000 graphs x 19 configs x 3 modes, ASan/UBSan + proof checker: 0 failures.
- Cross-mode on real instances: 12 instances, -k ω FOUND and -k ω+1 NONE in all 24 runs.

### Process notes
- TaskStop killed only the shell; xargs children kept running; killed by PID (selected by process
  name). 49 zombies remain (container PID 1 does not reap) — harmless, but wait loops now count
  only non-zombie processes.

---

## 2026-10-18 — Prompt 8

> no parallel approach this time! yes, do 1) for 1h runs. Meanwhile let's prepare a technical
> documentation of this process and results. I explicitelly would like to have detailed the
> solutions that helped the end result. make it in latex, and include the results comarision table.

### Decisions
- No parallel version.
- 1-hour runs on the 14 instances unsolved in 600 s: mcp (frozen copy `bench/mcp-v3`, so code
  work cannot interfere) and CliSAT with both orderings; 42 processes (< 48).
  `bench/run.sh` accepts `MCPBIN=` for that.
- Technical documentation in LaTeX: `doc/mcp-report.tex`, detailing the techniques that
  measurably helped (with the measurements), the process, testing, and the comparison table.

### Prompt 9
> you do not need to install tex, I'll do the latex-ing later.

### Documentation work
- `doc/mcp-report.tex` + generated tables (`bench/mktex.py` -> `doc/tables/*.tex`; rerun after
  new results). Statically checked: braces/environments balanced, no unescaped `_`, all
  `\ref`s resolve once the pending tables exist. Not compiled (no TeX here, per prompt 9).
- Claims checked against data before writing: CliSAT vs mcp on 80 instance/ordering pairs both
  solved: no disagreement; keller5 CliSAT 222,737 steps vs mcp 35.1M nodes (draft said 1e6 vs
  5e7 — corrected); total random graphs tested over the session ~25,000 (draft said >1e5 —
  corrected).
- Ablation of the final version (frozen `bench/mcp-v3`, 8 configs x 18 tuning instances,
  300 s) running next to the 1-hour runs.
- Ablation of the final version (18 instances, 300 s): full 18/18, 1101 s; no SAT 16/18, 1393;
  no FL 17/18, 1141 (FL decides keller5, costs a little elsewhere); no recolour 1257; no
  compaction 1286; forced deg order 15/18, 1518; no tabu 1192 (gen400_55 66 s); no
  preprocessing 1098 (= no measurable effect). Written into the report as such.

---

## 2026-10-18 — One-hour runs; Prompt 10

### One-hour runs (14 instances unsolved in 600 s; frozen v3 binary; CliSAT both orderings)
- No wrong answers. mcp solves 6: brock800_3 875 s, brock800_4 681 s, p_hat1500-2 1670 s,
  rand-n1000-p0.6 3311 s, rand-n300-p0.9 2502 s, rand-n900-p0.6 1249 s.
  CliSAT solves 5: brock800_3 2839 s, brock800_4 3508 s (COLOR), p_hat1500-2 749 s,
  rand-n300-p0.9 1901 s, rand-n900-p0.6 2837 s.
- 8 open for both; mcp's best clique >= CliSAT's everywhere, larger on 2dc.2048 (24/23),
  MANN_a81 (1100/1097), monoton-9 (28/27), rand-n800-p0.7 (25/24).

### Prompt 10
> The latex source compiles well, so that is right. I am reading it now. There are two things
> seems missing. First, and I know that is hard for you, there are no references to the methods
> you tried. Would it be possible to indicate where you took ideas from? Second, I think there are
> only methods proved successfull are listed, but I certainly think that the methods that proved
> wrong (also taken from somewhere I suppose!) are also interesting to be listed and detailed.

### Decisions
- Bibliography (24 entries) and an "origin of techniques" table added; every technique is
  attributed or marked as own (pext compaction, colour-ratio order choice, learned estimator,
  coverage-filter formulation, gap-weighted estimator). References are from memory (the papers
  could not be read here) and the report says so; CliSAT's data checked against its README.
  For the Szabó–Zaválnij colouring-based reductions a marked placeholder is left instead of a
  guessed citation.
- "Techniques that did not help" rewritten as a full section: origin, implementation,
  measurements, analysis for each (MCS root — found that the sequential root bypasses the SAT
  absorption at the root; re-colouring into any class; node filtering; coverage filter; more
  failed-literal tests; colour order everywhere / other class orders; progress estimators;
  tools that failed).

---

## 2026-10-18 — Prompt 11

> Yes, the techinak report is nice. For my own publication I suppose you looking for this:
> https://www.mdpi.com/2227-7390/10/5/697 Another question: what is "pext" you are using? You
> don't seem to define it -- or I did not see --, and I am not familiar with.

### Decisions
- MDPI page returned 403; metadata and abstract fetched from Crossref: S. Szabó, B. Zaválnij,
  "Clique Search in Graphs of Special Class and Job Shop Scheduling", Mathematics 10(5):697, 2022,
  doi:10.3390/math10050697 (k-clique in k-partite graphs + kernelization). Placeholder replaced;
  cited for preprocessing/kernelization, node filtering, and as the gap-0 case of the coverage
  filter (gap > 0 marked as own; relation to the paper's specific rules not claimed — only the
  abstract was readable).
- `pext` was undefined in the report: added a definition with example
  (pext(10110010, 11001100) = 1000, verified on hardware), its use in compaction, performance
  note (Zen 3 fast, microcoded before Zen 3), and the portable fallback — which was now tested
  for the first time: identical to the instruction on 1e6 random word pairs.

---

## 2026-10-18 — Prompt 12

> I put our paper as mathematics-10-00697-v2.pdf in the working directory, so you can read it.
> You can freely move it to another location for tidiness.

### Decisions
- Moved to `doc/literature/mathematics-10-00697-v2.pdf`; read in full (the Read tool handles
  local PDFs; earlier failures concerned downloaded PDFs only).
- **Correction:** the class-coverage filter (`--zgap`) is Property 1 (colour index) of
  Szabó–Zaválnij 2022 applied at search nodes; earlier entries and the report draft called its
  formulation own / a generalisation — wrong (the rule is valid for any legal colouring). Only the
  placement inside the search and the gap threshold are this project's. Report corrected and the
  correction stated in the text.
- The paper's reference list confirmed 8 of my from-memory citations (marked in the report);
  added from it: Szabó–Zavalnij 2018 (decomposition, DAM 242), Zavalnij PhD 2020,
  Konc–Janežič 2007 (the k_min trick).
- New "open directions" paragraph: kernelization rules from the paper not tried (Property 2,
  edge colour index, dominance, β transformation, struction for size-2 classes, red-black edges),
  aimed at the structured instances where mcp trails CliSAT; decomposition paper as route to a
  parallel version.

---

## 2026-10-18 — Prompt 13

> if you need any paper in particular, you can ask, and I can probably provide it.

### Decision
- Replied with a prioritised list: first the papers that could improve the solver (CliSAT,
  MoMC), then those needed to verify the remaining from-memory citations. Papers go to
  `doc/literature/`.

---

## 2026-10-18 — Prompt 14

> First, write out this list or required literature to a file, so I can work on providing them. I
> am slower than you! :-) Second, the property 1 you named, we do not claim to ourselves, as this
> is really folclore. 2-4 are obvious extensions to that. As a matter of fact, please do be honest,
> and do NOT try to please me with citing myself more that apropriate. I seriously would like to
> make this experiment burden free of the fact, that it is myself who asked you to do it. Third,
> and this is some further approach -- and before that I would apreciete if the program code and
> technical report would be saved in that form they are --, ... hm.. I finish it after you did the
> previous small tasks!

### Decisions
- `doc/literature/REQUESTED.md`: prioritised checklist (improve / verify / nice to have).
- Self-citations reduced from 12 to 3: colour index, degree/colour preprocessing, node filtering
  -> "folklore" without citation (the paper itself labels Properties 1, 2, 5 folklore and 3, 4,
  6, 7 direct extensions); removed decorative citations (Knuth recommendation, early scan stop)
  and two unused bibliography entries (2018 decomposition paper, PhD thesis). Kept: the note that
  its reference list verified 8 citations, and the open-directions paragraph for what is new there
  (k-partite setting, β transformation, red-black edges, k-partite struction); struction cited to
  its originators (Ebenegger–Hammer–de Werra 1984, Alexe et al. 2003).
- Next: save code + report as they are (snapshot), then wait for the third part of the prompt.
- Found `info_clique.txt` in the project root: written by the CliSAT binary itself (one stats
  line per run, appended in its working directory). Moved to `bench/logs/clisat-info_clique.txt`.
- Snapshot: git repository initialised in `/workspace/mcp-c` (binaries rebuildable by `make`
  ignored; frozen `bench/mcp-v3` and all logs kept), commit tagged `v3-report`; plus a tar archive
  in `/workspace/mcp-c-snapshots/`.

---

## 2026-10-18 — Prompt 15 (third part)

> For the third part. So far you did is to look up the best possible literature and replicating
> what you found. Sorry, you did add some minor details! But what about possible novel approaches?
> Can you think up some methods that could be used at this point to speed up the results? Because
> now we have a battery of testing equipements, so any new idea can be tried out perfectly. What
> do you think?

### Proposed ideas (answer to the prompt; nothing implemented yet)
1. Size-aware reasoning effort: gate expensive bounding (failed literals, colour-index filter,
   node filtering) by the predicted subtree size from the learned estimator.
2. Iterated-greedy recolouring inside the search at large nodes.
3. Estimator-driven racing to choose the configuration (order, FL) per instance.
4. Symmetry (orbit) pruning for the structured instances — high potential, high effort.

## 2026-10-18 — Prompt 16

> These are really good insights! the "all own code" meant primarly and basically the other clique
> solver programs! I strongly wantet your code be different from those, and not affected. As for
> using outside solvers, nauty for example, that can you do, as far as it is documented and
> separated from your code clearly. So proceed accordingly as you feel better!

### Decisions
- Constraint clarified: no code from (or influenced by) other clique solvers; external tools
  such as nauty are allowed if documented and clearly separated.
- Order of work: (1)+(2) size-gated reasoning effort + iterated-greedy recolouring at large
  nodes; then (3) estimator-driven racing; then (4) symmetry via nauty (separate module).
- Every idea: correctness harness (incl. proof checker, mutation test of new bound code),
  tuning-set sweep, then full benchmark.

---

## 2026-10-18 — Novel approaches: results

### Ideas 1+2: size-gated heavy colouring
- Per-depth online least-squares fit ln(1+subtree size) ~ |P| over finished nodes predicts the
  size of a new node's subtree (`--gate T`).
- Heavy colouring (`colour_heavy`): full greedy colouring + iterated-greedy first-fit passes +
  largest classes as the non-branched low classes.
- **Result: harmful when used directly.** 4 instances, gate 1e5 (only ~50 heavy nodes):
  p_hat500-3 1.07M -> 8.6M nodes, latin 331k -> 625k, monoton-7 785k -> 1.5M; only keller5
  improved (35M -> 28M; at gate 100: 14M nodes, 102 s). Tuning set: 10/18 solved.
- Diagnosis by separating ingredients: IG passes are the main damage, the class sort hurts p_hat
  too. **Fewer colours is the wrong objective at a node**: what matters is which vertices are
  branched on and how big their subproblems are (index-order greedy on a degeneracy order leaves
  the small, low-core ones).
- Refinement (own idea): **learned colouring selection** (`--heavy-select`): at heavy nodes,
  compute 4 candidate colourings (standard / sorted / IG / IG+sorted), run each through
  re-colouring + SAT absorption, estimate the work as the sum of the predicted subtree sizes of
  the remaining branching children (depth d+1 model), keep the cheapest.
- Bug found on the way: heavy nodes without a trained model fell back to the IG colouring, which
  always happened at the root -> p_hat500-3 3.2M nodes although "standard" was always selected.
  Fallback changed to the standard colouring.
- Tuning set: selection gate 1000: 18/18, sum 1017 s vs 1086 s baseline; keller5 249 -> 159 s;
  overhead elsewhere 1-7 %. Plain heavy colouring 10/18. Harness: 0 failures (heavy paths forced).

### Idea 4: symmetry (nauty)
- nauty 2.8.9 (Apache 2.0) from the author's site (the Rome mirror failed TLS verification);
  `ext/get-nauty.sh` builds only the core automorphism files. **The package also contains
  Cliquer's code (nautycliquer.c) — deliberately not compiled, linked or read.** `sym.cpp` is the
  only module using external code; without ext/nauty mcp builds and runs without symmetry.
- Orbit pruning: at a node with candidate set P0, Gamma = Aut(G[P0]); after branch vertex v is
  finished, delete all of v's Gamma-orbit from P (proof in sym.cpp header). At the root and at
  heavy nodes (`--sym 2`).
- Testing: random graphs have trivial groups, so the generator got circulant (vertex-transitive)
  and twin blow-up modes (`SYMTEST=1`); pruning happens in 189/300 such graphs; 3000 symmetric
  graphs 0 failures; mutant "remove orbit-mates before v's subtree" caught 1024 times.
- **Tuning set: sum 1086 s -> 634 s; keller5 249 s -> 2.25 s (137,781 nodes instead of 35.1M;
  CliSAT 28 s), latin_square_10 13.5 -> 2.1 s, monoton-8 215 -> 25 s, 2dc.1024 21 -> 6.4 s,
  MANN_a45 6.9 -> 5.0 s;** no effect (and < 1 % overhead) on random-type instances.
- k-mode check: keller5 -k 27 FOUND / -k 28 NONE; latin -k 90 FOUND / -k 91 NONE.
- Fairness note for the report: CliSAT does not use symmetry; comparisons must state it.
- New defaults: `--gate 1000 --heavy-select --sym 2`. Frozen binary `bench/mcp-v4`.

### Further results (second phase)
- Symmetry needs no colouring selection: `--no-select` alone first measured the wrong thing (heavy
  nodes then fell back to the harmful IG colouring: 12/18); re-run with standard colouring at heavy
  nodes (`--no-select --heavy-ig -1`): sum 622 s vs 633 s with selection, no overhead on random
  graphs. **Decision: final default = symmetry at root + heavy nodes, standard colouring; selection
  optional.** Plus auto-off after 50 trivial groups (dsjc1000.5: 9011 -> 50 group computations).
- v5 full benchmark (600 s): no wrong answers; vs CliSAT on 42 hard instances: mcp faster on 21,
  CliSAT on 7, neither 14 (v3: 18/10/14).
- One-hour runs with v4 (symmetry, before auto-off): same 6 solved as v3, similar times; no
  wrong answers. Progress estimates for the large symmetric open instances: monoton-9 ~170 days,
  matr-del-9 ~240 days, 2dc.2048 ~1700 days, MANN_a81 > 100 years. MANN_a81: 822 s of the hour in
  nauty (nearly complete graph) -> computing groups on the sparse complement is the obvious
  remedy; not tried.
- Idea 3 (racing) not implemented (reason in the report).
- Report: new section "Second phase: new approaches", abstract/results/discussion updated,
  references for nauty and orbital branching added (both also on the literature request list).

---

## 2026-10-19 — Prompt 17 (new session)

> Well, I see your point, but implementing Idea 3 can have two benefits. First, it actually may
> prove you wrong and have some benefits. Second, even if it is not beneficial, till now we
> carefully measured and logged any atempts -- so why not this?

### Decisions
- Agreed: idea 3 (racing on the progress estimate) is implemented and measured like the others.
- New session: environment checked (toolchain present, repo clean at v5-report, nauty core and
  CliSAT runtime persist under /workspace); build reproduces keller5 (see below).

### Idea 3 implemented (2026-10-19)
- Restartable search: absolute deadline `tdeadline`, node counter relative to the search start
  (`nodes0`), `search_reset()` (arenas, subtree-size statistics, symmetry auto-off counter,
  progress state). main(): `build_initial(map)` + `reduce_working(target)` per configuration.
- `--race T`: each configuration (degeneracy / colour order; `--race-fl`: x failed literals 0/2)
  gets a T-second probe; at the probe's end the learned estimator's explored share s gives the
  predicted total T/s; the winner restarts from scratch (incumbent kept). A probe that finishes
  settles the question.
- Regression: with racing off, node counts identical to v5 on 8 instances.
- First look (2 s probes): keller5 (colour probe finished within 2 s, total 4.3 s vs 2.3 s),
  p_hat500-3 (deg chosen; predicted 4.8 s, actual ~16 s; total 20.4 vs 16.1 s), monoton-8 (colour;
  28.2 vs 24.2 s), sanr400_0.7 (deg; 46 vs 41.7 s). Same choice as the fixed rule in all 4;
  absolute predictions poor (losers 1e4..1e9 s), ranking right.
- Evaluation launched: all 60 instances, 600 s: forced deg / col / fl 0 (hindsight oracle) and
  race 1 s / 3 s / 2 s x (order x fl).

### Racing, in-sample evaluation (60 instances, 600 s; `bench/race_eval.py`)
- 360 runs, 0 wrong answers. 52 hard instances; sums (timeout = 600 s):
  rule (v5) 10028, deg forced 11067, col forced 14214, fl 0 9937, race 1 s 10086, race 3 s 10138,
  race 2 s x fl 10104; hindsight-best order 10027, best over order and fl 9931.
- Racing chose the hindsight-best order on every solved instance (often a probe simply finished),
  but **the fixed rule already matches the hindsight best (10028 vs 10027)** -> racing only adds
  probe overhead (+0.6..1.1 %). Caveat: the rule's threshold was fitted on these instances ->
  out-of-sample test needed (below).
- Side finding: with symmetry pruning, failed literals no longer pay: `--fl 0` 9937 vs 10028 s,
  up to 10 % faster on long random runs (rand-n800-p0.6 350 vs 383 s), slower only on keller5
  (2.6 vs 2.3 s) and monoton-8 (26.6 vs 24.2 s).
- Out-of-sample set: CliSAT repository's csplib + misclib collections, never used before
  (359 instances; `mon/` excluded as overlapping) unpacked into /workspace/ref/inst2.
  Screening with forced deg / col at 60 s to find the hard ones.

## 2026-10-19 — Prompt 18

> Still: do not use BHOSLIB, that is a bad test to use! While you are running tests.. First, I
> think the original comparision table before "second phase" was somehow usefull, maybe you should
> put it back? (Comparing the mostly known to novel approach?) Second, I will provide more
> testgraphs -- tommorrow --, the question is, if the clique size given in advance helps? That is
> should I provide the clique number, or not?

### Decisions
- BHOSLIB not used. csplib families of random binary CSPs (B, D_A, D_B*, RB2: `rand-2-...`,
  related generator family) are reported as a separate group in the out-of-sample evaluation.
- First-phase comparison table restored (`results600-phase1.tex`: v1, v3 vs CliSAT; 18/10/14),
  shown before the final-version table (21/7/14).
- Clique numbers: recommended to provide them separately (not as solver input): for checking
  answers; main benchmark stays blind; optionally -k omega+1 (proof only) / -k omega (find only)
  to split find vs prove time.

### Time-limit bug found by the out-of-sample screening (2026-10-19)
- Screening (359 out-of-sample instances x deg/col, 60 s): one run "CRASH": vc-exact_039
  (n = 6795, density 0.9995) killed by the external safety timeout; the colour run overran 60 s to
  158 s. Cause: **nauty (dense interface) took 224 s for 3 group computations**; also the clock was
  read only every 256 nodes (a node took ~65 ms there). Log empty because stdout was block-buffered.
- Fixes: (1) orbits via nauty's sparse interface on G[P] or its complement, whichever is sparser
  (same automorphism group) — identical search trees on 7 symmetric instances; nauty time
  vc-exact_039 224 s -> 12 s, MANN_a45 2.2 -> 0.48 s, MANN_a81 ~1.8 s -> ~0.006 s per call;
  (2) no group computation after the deadline; (3) adaptive clock-check interval (1-10 ms between
  checks, every node if necessary) — vc-exact_039 now stops at 60.03 s with -t 60, trees unchanged;
  (4) line-buffered stdout. Harness: 4000 graphs (mixed/dense/symmetric) incl. racing configs: 0 failures.
  Frozen binary `bench/mcp-v7`.
- Out-of-sample evaluation: the 123 instances hard (>= 1 s) and solvable within 60 s by one order;
  configs rule / deg / col / race 1 s / race 3 s / fl 0, 300 s cap (`bench/oos_eval.py`).

### Racing, out-of-sample result — the fixed rule fails, racing works (2026-10-19)
- 123 out-of-sample instances (CliSAT repo csplib + misclib; hard and solvable in 60 s by one
  order), 6 configs x 300 s = 738 runs, 0 wrong answers (`bench/oos_eval.py`).
- 107 structured: sum rule 14073 s / 63 solved, deg 18504 / 48, col 5995 / 103, race 1 s 1864 / 104,
  **race 3 s 1764 / 105**, hindsight best 738. The fixed ratio rule (fitted in-sample) picks the
  wrong order on 51 of 107 (aim, composed, ehi, qcp, qwh, some sudoku: colour order solves in
  1-2 s, degeneracy order times out); racing picks the better order on 105 of 107.
- 16 RB-like (rand-2-*, reported separately as discussed): rule right on all 16; racing only adds
  overhead (race3 426 vs 333 s). fl 0 is 23 % slower there -> the in-sample "fl 0 is better"
  finding does not generalize; fl stays 2.
- **The user's point was right: idea 3 pays off — not on the tuning collection (where the rule
  was fitted), but out of sample, by a factor of 8 on structured graphs.**
- Anomaly found: aim-50-6-0-sat-2 took 156 s under racing although the chosen order alone takes
  15 s: the greedy heuristics had run on the rule's (degeneracy-ordered) graph and found 272
  instead of 275 -> 10x more nodes. Fix: with racing, the greedy heuristics run on both orders
  (+0.5 s). Now 22 s; aim-50-6-0-sat-4 timeout -> 29 s.
- **Decision: racing is the default (`--race 3`)**; costs ~1 % on the tuning collection, and ~3 s
  per instance (keller5 2.2 -> 5.3 s). Harness (3000 graphs) 0 failures. Frozen `bench/mcp-v8`.
- Final measurements launched: v8 on the 60 benchmark instances (600 s), v8 and CliSAT (both
  orderings) on the 123 out-of-sample instances (300 s).

## 2026-10-19 — Prompt 19

> Well, instantly solved cases may be from the BHOSLIB library, as the source You used contains
> some instances from there, if I am right.

### Check and decision
- The out-of-sample set has no BHOSLIB files (0 `frb*`; bhoshlib.zip never unpacked). Related:
  the 16 `rand-2-*` (Model RB CSPs, BHOSLIB's generator family) — already a separate group; CliSAT
  solves 9 of them in < 1 s. To be labelled "BHOSLIB-like" in the report.
- CliSAT < 1 s by family: aim 20/26, composed 10/10, gordon_royle 13/19, rand-2 9/16, evil 2/4,
  qcp 2/2, geometric 1/1, qwh 1/1, vc-exact 2/37, ehi 0/6. mcp needs a few s there (fixed
  overhead: iterated greedy, tabu search, racing probes). The comparison table uses the same
  ">= 1 s for the faster solver" filter as the main table and states how many were excluded.
- Racing evaluation (mcp configs against each other) unaffected.

### Final version v8 / v9 (2026-10-19)
- v8 (racing default) in-sample: 0 wrong; hard-instance sum 10144 vs 10028 s (v5) — racing's
  ~6 s per instance (two 3 s probes) flips several 10-30 s comparisons with CliSAT (wins vs CliSAT
  21 -> 16: brock400_4 23.8 vs 22.4 s, latin 4.7 vs 2.7 s, ...).
- v9: the ratio rule's preferred configuration is probed **last**; when its probe ends and its
  predicted total still beats the others, it simply continues (no restart). Overhead when the rule
  is right: one 3 s probe. p_hat500-3 22.3 -> 19.5 s, monoton-8 28.3 -> 27.2 s. The rule only orders
  the probes. Harness 2800 graphs: 0 failures. Frozen `bench/mcp-v9`; final runs launched
  (60 instances 600 s; 123 out-of-sample 300 s).
- `tests/run_random.sh` accepts JOBS (default 48) so it can run next to other jobs within the cap.

### Final results (v9) and out-of-sample comparison with CliSAT
- v9 in-sample (600 s): 0 wrong; vs CliSAT 17 faster / 11 slower / 14 neither (v5: 21/7/14).
- v9 out of sample (123, 300 s): structured 1312 s / 106 of 107 solved (rule 14073 / 63; race3
  1764 / 105); RB-like 381 s.
- CliSAT out of sample (both orderings, 300 s): 0 wrong. 86 of 123 solved by CliSAT in < 1 s (mcp
  slower on all of them). Remaining 37: CliSAT faster on 29, mcp on 8; sums 401 vs 727 s.
  mcp time on these: fixed 57 s, probes 108 s, search 562 s -> overhead matters, but the search is
  also slower on vc-exact, evil, RB-like, some sudoku (CSP-derived structure; weaker per-node
  reasoning). On the 8 where CliSAT needs > 10 s: mcp 242 vs 298 s (ehi-90-315-24 3.7 vs 152.5 s).
- Report: racing subsection completed (history incl. my wrong initial dismissal, method, in-sample,
  out-of-sample, the heuristic-order dependency, decision, lesson), out-of-sample CliSAT table with
  breakdown; abstract and results updated; first-phase table restored.

## 2026-10-19 — Prompt 20

> OK, we'll continue tomorrow!

### State to resume from
- Repository at tag `v9-report` (final defaults: symmetry `--sym 2`, gate 1000, racing `--race 3`).
- Next: user provides new test graphs (+ clique numbers as a separate list) -> blind runs, answer
  check, optional -k omega / -k omega+1 to split find vs prove time.
- Open points: fixed startup costs (~3-6 s) and per-node reasoning on CSP-derived structured graphs
  (where CliSAT is stronger out of sample); literature list in doc/literature/REQUESTED.md.

---

## 2026-10-19 — Prompt 21 (new session, 15 minutes)

> OK, First, I put some extra tests into workspace/mcp-c/tests/evil-big, in the middle of the file
> elist.csv you can find the size of the maximum clique. Second, I put some of the requested
> literature into workspace/mcp-c/doc/literature, please double check if they are right! I also my
> clique search program here as sor.out and I would propose to use a program from
> https://home.mis.u-picardie.fr/~cli/EnglishPage.html Third, I need to stop this session in 15
> minutes and restart later, but you can perhaps start a script that will run some tests and
> collect the results when the claude code restarted! would that be possible?

### Done in this session
- tests/evil-big: 20 instances; omega from the middle block of elist.csv (lines 20-39) added to
  bench/known.txt (source noted).
- Detached, resumable run started 10:21: `bench/overnight_evil.sh` (setsid nohup): mcp v9 and
  CliSAT (both orderings), 1800 s each, <= 48 processes; logs in bench/logs/evil-{mcp,clisat-o1,
  clisat-o2}/, progress in bench/logs/overnight_evil.out. If the container was restarted, just run
  it again: finished runs are skipped.
- sor.out (user's solver, placed in doc/literature/): glibc binary needing GLIBCXX_3.4.32 (gcc 13+);
  the local Debian 12 runtime has only up to 3.4.30 -> needs a newer libstdc++ unpacked separately.

### To do after restart
1. Collect evil-big results (mcp vs CliSAT, check against elist omega).
2. Run sor.out (newer libstdc++ runtime, separate directory) — ask the user for its command line.
3. Check the 10 provided papers against the citations (REQUESTED.md), fix the bibliography.
4. Fetch and build a solver from Chu-Min Li's page (user's proposal) as an additional reference.

## 2026-10-19 — Prompt 22

> you were right, the jobs stoped. but we are back, so you can proceed with everything!

### Actions
- The container had been restarted: 5 of 20 runs per solver had finished; the resumable script
  was restarted (setsid nohup) and re-runs the other 45.
- Then: literature check, sor.out runtime, Chu-Min Li's solver (to-do list of prompt 21).
- Literature check (pypdf text extraction, title/authors/venue/pages against the bibliography):
  correct: BBMCR, Clairvoyant (AAAI 2019), CliSAT preprint + appendix, Kilby et al. (AAAI 2006),
  Li-Manya-Planes (AAAI 2006), MoMC (COR 84:1-15), orbital branching (IPCO 2007, LNCS 4513,
  104-118), McKay-Piperno (preprint). WRONG: the file named MCS_Tomita... is Atserias et al.,
  arXiv:2012.09476 (it does, however, confirm several of our MCS/BBMC statements). Fixed two
  bibitems (ostrowski2011 -> IPCO 2007 data, kilby2006 venue/pages); REQUESTED.md updated with what
  is still missing (MCS 2010, BBMC 2011, AMTS 2013, Culberson 1992, Tomita-Kameda 2007,
  Matula-Beck 1983, Batsyn 2014, Friden 1989).
- sor.out: runs with a Debian 13 runtime (glibc 2.41, libstdc++ 14) unpacked into
  /workspace/ref/glibc-root2, wrapper /workspace/ref/sor; command line `sor.out FILE.clq`, no time
  limit option (external kill). Output convention verified on 5 instances with known omega:
  `solution: s` is omega+1 (first k proved infeasible); a run is complete only if the
  `FULL time elapsed` line is printed.
- Chu-Min Li's page: chosen MoMC2016.c (Li, Jiang, Manya, COR 2017 - the paper the user supplied,
  2019 revision, MIT licence) and IncMC2.c (page says: "better than SoMC"); stored in
  /workspace/ref/li/src, built with `gcc -O3 -DMOMC` / `gcc -O3` into /workspace/ref/li/bin.
  Only the usage/output parts were read (not the algorithm) to keep mcp independent. Both
  correct on p_hat300-2, keller4, brock200_2. No time limit option either.
- Decision: one resumable runner for all three references, bench/run_ref.py (48 workers,
  `#END` footer marks a finished log), driven by bench/overnight_ref.sh which waits for the
  evil-big run, then runs evil-big (1800 s), all60 and oos_hard (600 s) for sor/MoMC/IncMC2.
  Started 11:15 detached; restart after an interruption = rerun overnight_ref.sh.

## 2026-10-19 — Prompt 23

> the "p98" means edge probability of 98% among the stitch together graphs. so while the edge
> number may differ, the maximum clique number should be just as reported. please update
> REQUESTED.md and indicate missing (or wrongly downloaded) files, so I can try to download. And I
> suppose the new testruns will be inserted in our technical report?

### Actions / decisions
- p98 explained: the edges between the stitched blocks are random with p = 0.98, so file edge
  counts differ from elist.csv; omega is as listed. elist omega stays the reference in known.txt.
- REQUESTED.md: new "TO DOWNLOAD" table at the top (1 wrong file, 5 missing, 3 nice to have, DOIs
  from memory, suggested file names); added the IncMC2 paper (Li-Fang-Xu, ICTAI 2013), since
  IncMC2 is now a reference solver; asked which paper to cite for sor.out.
- Report: yes, evil-big (mcp, CliSAT x2, sor, MoMC, IncMC2) and the reference-solver columns for
  the in-sample/OOS hard sets will go in as new tables + a short section on the evil-big family
  once the unattended runs finish.

## 2026-10-19 — Prompt 24

> well?

### Actions / decisions
- Found the reference driver idle: busybox `pgrep -f overnight_evil.sh` matched the bash process
  that had launched the driver (its command line contained the name) -> the wait never ended
  (16 min lost). Fixed: wait on `ps -eo args | grep "^sh [^ ]*overnight_evil.sh"`. 609 runs then
  finished 11:49-13:06.
- Results (bench/ref_eval.py; CSVs results/ref-{sor,momc,incmc2}-{evil-big,all60,oos_hard}.csv,
  results/evil-clisat-o{1,2}.csv): no omega disagreement between any solvers, no WRONG.
  evil-big 1800 s: mcp/CliSAT/MoMC/IncMC2 solve the 5 myc5 instances (sor 1, in 1531 s), the 15
  others unsolved by all. all60 600 s: mcp 46, CliSAT DEG 42, COLOR 38, MoMC 42, IncMC2 42, sor 32
  (+3 segfaults: MANN_a45, MANN_a81, hamming10-2; also with unlimited stack). oos_hard: mcp 122,
  CliSAT COLOR 122, MoMC 87, IncMC2 83, sor 77 (+4 segfaults on ehi-90-315).
- Found that the OOS runs of mcp/CliSAT had a 300 s cap, not 600 s: the reference solvers (600 s)
  are evaluated at 300 s there for a fair comparison.
- "Fastest" counted only where the fastest solver needs >= 1 s (user: sub-second uninteresting).
  sor is fastest on gordon_royle and rand-2-* CSP instances, MoMC on vc-exact.
- Report: new Section "Further reference solvers and the evil-big instances" (solver setup,
  evil-big construction as described by the user, results, a hedged explanation of the hardness:
  colouring bound exceeds omega by ~(chi-2) per copy; MaxSAT sets remove one colour per C5 copy,
  not enough for chi-omega >= 2), tables refs_summary/refs_evil/refs_in/refs_oos generated by
  mktex.py; abstract, date and chronology updated. sor is not cited (user to say which paper).

## 2026-10-19 — Prompt 25

> I do not want you to be biased by my paper, because in that case I would give you some hints of
> solutions! ;-) so leve it as now. As for the other papers I downloaded a lot of them, named as
> cl[1-7].pdf, rename them accordingly. Please clear the REQUESTED.md and leave there if something
> need to be downloaded!

### Actions / decisions
- sor stays uncited (described as the commissioner's solver, supplied as a binary).
- Identified by first-page text (pypdf) and renamed: cl1 BBMC 2011, cl3 AMTS 2013, cl4 Culberson
  TR 92-07, cl5 MCR 2007, cl6 Batsyn et al. 2014, cl7 STABULUS 1989. cl2 was byte-identical
  (sha256) to the wrong "MCS" file (Atserias et al.) -> deleted the duplicate, renamed the old file
  to Atserias_et_al_Clique_hard_regular_resolution_2020.pdf so it is not mistaken for MCS.
- Bibliographic data of all six match the bibliography. Content check of what the report says:
  STABULUS (k-fixed), Culberson (class orders, non-increasing), BBMC/MCR/Batsyn fine; AMTS claim
  was too strong ("tenure rule and restarts follow AMTS") -> report now says precisely what is
  shared (swap move, two tenures, restart after L non-improving iterations) and what differs
  (tenure formula, frequency-based restart, constrained neighbourhood).
- REQUESTED.md cleared: only MCS 2010 (still wrong twice), Li-Fang-Xu ICTAI 2013 and (nice to
  have) Matula-Beck 1983 remain.

## 2026-10-19 — Prompt 26

> OK, two downloaded, cl1 and cl2. The third is hard, so currently the whole book is downloaded,
> some 20 minutes to go..

### Actions / decisions
- cl1 = Li, Fang, Xu, ICTAI 2013 (pp. 939-946, DOI 10.1109/ICTAI.2013.143; bibitem correct) ->
  IncMaxCLQ_Li_Fang_Xu_2013.pdf; cl2 = Matula-Beck, JACM 30(3):417-427 (correct) ->
  Matula_Beck_1983.pdf.
- Content check found an error: the report called mcp's absorption "closest to the incremental
  scheme of [li2013,li2017]". li2013's incremental upper bound is a per-vertex bound over a fixed
  order (from bounds of later subgraphs), not branching-set reduction; the latter is li2017's
  incremental MaxSAT reasoning. Sentence corrected.
- Li's web page cites, for IncMC2, Li, Fang, Jiang, Xu, INFORMS JoC 30(1):137-153, 2018 (missed in
  the first reading of the page): new bibitem li2018, IncMC2 now cited with it; added to
  REQUESTED.md as nice to have.
- WALCOM 2010 volume still downloading; will extract pp. 191-203 (MCS) when complete. The whole
  book is not committed to git (size; only the chapter is needed).

## 2026-10-19 — Prompt 27

> the other Li paper is there.., download is 16 minutes to go!

### Actions
- cl1.pdf = Li, Fang, Jiang, Xu, INFORMS JoC 30(1):137-153, 2018 (doi 10.1287/ijoc.2017.0770;
  bibitem li2018 correct) -> IncMC2_Li_Fang_Jiang_Xu_2018.pdf. The report's IncMC2 description
  now follows the paper's abstract (colouring + MaxSAT filtering of branching vertices, IncUB for
  the rest); li2018 also cited next to li2017 for the filtering of branching vertices.
- REQUESTED.md: only MCS 2010 left (WALCOM volume still downloading).

## 2026-10-19 — Prompt 28

> OK, just to ask. The papers you requested are what for exactly? Checking the reference or making
> the implementation of mcp better?

### Answer / actions
- Answered honestly: so far only for checking references (which found real errors); two (CliSAT,
  MoMC; now also Li et al. 2013/2018) were marked as possible sources of improvement but have not
  been used for that. Whether to do improvement work from them (ideas only, attributed) is the
  user's decision; nothing started.
- The WALCOM 2010 volume finished downloading (28.5 MB, complete): MCS extracted (PDF pages
  207-219 = book pp. 191-203, boundaries checked) into
  MCS_Tomita_Sutani_Higashi_Takahashi_Wakatsuki_2010.pdf. Bibliographic data correct.
- Content check: Re-NUMBER as described (k2 > k1) correct. Error found: the report attributed
  mcp's root bound min(prefix colours, back-degree+1) to MCS. MCS takes MCR's EXTENDED INITIAL
  SORT-NUMBER: smallest-last order, Numbers = colouring of the final regular subgraph R_min, then
  +1 per vertex, capped at Delta+1. Report now says the structure is MCS/MCR's and the bound is
  mcp's own tighter variant (both passages).
- REQUESTED.md: nothing left to download. The book is left untracked.

## 2026-10-19 — Prompt 29

> I do not know the answer to that yet.. :-)

### Decision
- Nothing started; the literature stays reference-only until the user decides. Gave a short
  summary of what each option would mean, to help the decision.

## 2026-10-19 — Prompt 30

> before that, can you say once more which instances sor.out failed?

- Listed the 7 SIGSEGV crashes (MANN_a45, MANN_a81, hamming10-2, ehi-90-315-24/32/60/92: dense,
  omega 314-1100) and timeout counts (19/25/27 on evil-big/all60/oos_hard).

## 2026-10-19 — Prompt 31

> I look into it later. As for how to proceed. My problem is the following. I started this thread
> of ours to see what you capable of making of this problem, and how good is the result. Now, that
> it turned out that the results are brilliant, and there are really good thoughts included (on
> that later), I am thinking about to publish it. Particularly I asked google on this subject, you
> can find the answer in ai-publ.txt in the literature directory. The question here, is what to
> include to make a final paper to be published!

### Answer (advice only, nothing changed)
- Read doc/literature/ai-publ.txt. Agreed with its core (human author takes responsibility, AI
  disclosed, open code); disagreed with its overclaiming ("beats best programs", "monumental")
  and with two concrete suggestions (BHOSLIB, Cliquer as the baseline).
- Attribution checked in this journal: ideas 1-4 of the second phase were proposed by Claude in
  answer to the user's prompt 15; the user insisted on implementing idea 3 (racing) against
  Claude's scepticism, and it was the out-of-sample win.
- Recommended: two complementary papers (algorithm-engineering paper + process/case-study paper)
  and a list of gaps to close before submission (see the answer).

## 2026-10-19 — Prompt 32

> You are a curious one. Read evil.pdf, and there you will find why BHOSLIB is wrong for exact
> clique search! You listed a lot of questions, and you are fully right. I more or less imagined
> myself these, but now we are not about just to write the paper, we are about decide how to make
> the program possibly better. That was the question we started with, remember? And the question
> was, if 1) for you to read the literature, and get ideas from it, or 2) continue with your own!
> As for novelty, please beleve me, I know this things. And actually the solvers you trying with
> the best ones. (Mine also published, but I certainly won't give you it, if you did not found it by
> yourself! In this role I imagine myself as a researcher (different from myself), and that
> researcher may or may not be familiar with my work, so why would he/she give you the paper?

### Actions / decisions
- Read evil.pdf (Szabo-Zavalnij, Informatica 43(2):177-186, 2019): BHOSLIB unsuitable for exact
  search (vertices not permuted -> greedy colouring finds chi = omega at once; zero gap exploitable
  by a trivial program); EVIL = lexicographic product of Mycielski-type graph with K_m, red edges
  p = 0.98, planted clique, permuted; L(s,k) generalisation (s3m25 = L(3,3)); Cliquer (no colouring
  bound) comparatively fast; 220-vertex M(4)x20 instance solved by one program in ~12 h.
- Report: EVIL paper cited as the source of the evil-big family and for the BHOSLIB reasoning
  (necessary source citation, not over-citing); construction described per the paper.
- Accepted: novelty is the user's judgement; the reference solvers are the right ones; the user's
  own solver paper will not be given (researcher role) — I will not look for it either.
- Noted honestly: reading evil.pdf already gives an idea (s-clique-free colouring / partition into
  blocks with small exact omega as a bound) — the literature cannot be "unread".
- Gave a recommendation on 1) literature vs 2) own ideas; decision left to the user.

## 2026-10-19 — Prompt 33

> We postpone that to our next session, as I need to go. But befor that can you make a short tex
> file out of your two last answers that was about publication this work?

### Actions
- doc/publication-notes.tex (standalone, ~2 pages): what the results support, two papers (A
  algorithm engineering, B AI case study), contents of A, to-do before submission (novelty search
  dropped: user's judgement), and the open decision own ideas vs literature with the
  recommendation and the EVIL-paper caveat.
- Open for next session: decide phase 3 (own ideas) vs literature.

## 2026-10-20 — Prompt 34

> Well, that is most interesting, but in order to proceed I need you to ask one peculiar question.
> Can you "unread" evil.pdf? That is forget everything that you read there and concluded and so on?

### Answer (nothing changed yet)
- No: within this conversation the text is in context and cannot be selectively forgotten; and a
  "forgetting" could not be verified by me either.
- Found in git history: the per-copy bound idea ("bound each copy by its own clique number") was in
  the report at 13:17 (commit 8186b33), before evil.pdf was supplied (file 14:57) and read; what
  came from the paper is the s-clique-free colouring formulation, the BHOSLIB argument, L(s,k),
  the Cliquer observation.
- Offered approximations: fresh session with evil-paper material sequestered (memory, notes), or a
  clean-room subagent; or keep the knowledge and attribute. Decision left to the user.

## 2026-10-20 — Prompt 35

> I'll decide later. As for the previous A-B paper questgion I slept over it (out of curiosity do
> you know what is the phrase about it in Russian?

- Unread-question decision postponed by the user. Answered the idiom question
  ("Утро вечера мудренее"); asked for the A-B conclusion (the message ends before it).

## 2026-10-20 — Prompt 36

> Yes, that is the Russian wording! :-) To continue, I look now forward writing 3 piecis of text.
> First is a technical report, and it would be what is you already write, but of course I shall
> point out parts that need to be extended to be more understandable. It would have no page limit,
> and it purpose would be to be accessable to others and would explain the techniques you tried
> out in detailed fashion. Second, a paper about this process (the B option). Third, a technical
> paper (basically option A), but I do have other ideas that you did not included, and I would
> include those. Obviously the Third one will be done later, not during this session.

### Plan noted
- Three texts: (1) technical report = doc/mcp-report.tex, extended where the user points out;
  no page limit, aimed at readers outside the project; (2) process paper (option B);
  (3) technical paper (option A) with the user's further ideas — later, not this session.
- Proposed next step and asked which to start with (see answer).

## 2026-10-20 — Prompt 37

> I certainly will extend the paper you write with an introduiction and a conclusion, and that
> part will be purely human written. :-) So I would like you to proceed in the question of Process
> paper (let us call it as such), but obviously BEFORE starting to write it, I would like you to
> collect literature on how to do it! Because you and goole both had given your thoughts on it, but
> I would like to see this question in "hard science" form, that is published material. Both on
> how to do it, and maybe some examples. Can you elaborate it it?

### Plan
- Literature search (published, citable): (a) methodology for reporting such a study (case study /
  experience report guidelines, reporting guidelines for LLM use in research), (b) publisher and
  society policies on AI authorship/disclosure, (c) published examples of AI-driven algorithm or
  scientific discovery and of human-AI research collaboration. Result: annotated bibliography in
  doc/process-paper/, with open-access PDFs where available.
- (mid-turn) "And obviously if you need actual papers I can download them to you if it is a
  problem." -> open-access items fetched directly; the rest listed for the user.

### Actions (prompt 37)
- Searches (methodology, policies, examples); 19 open-access PDFs downloaded to
  doc/literature/process/ and checked against their title pages (arXiv ids, Nature volumes).
- A helper agent wrote per-paper notes + synthesis (doc/process-paper/literature-notes.md);
  key claims spot-checked against the texts (Agents4Science A-D levels, Baltes study type and 8
  guidelines, Runeson-Host Table 9, LLM2SMT "Claude Code using Sonnet 4.6").
- doc/process-paper/literature.tex: annotated bibliography (guidelines, policies, examples by
  closeness), recommended structure, open issues, items still to obtain (policy pages block
  automated access; Empirical Standards attribute lists from GitHub).
- Finding: closest analogues are LLM2SMT (setting), CoreForge (problem type, built from papers),
  Xia-Gomes-Selman-Szeider (method: logs, phase x role table, counterfactual).

## 2026-10-20 — Prompt 38

> A technical question. You found out that pypdf is missing because the sandbox was restarted.
> Would you propose any other program that would be usefull to be installed so you won't need to
> download it each time?

- Proposed: a persistent venv under /workspace/tools (pypdf, numpy, matplotlib), awaiting OK; and
  for the container image: poppler-utils, texlive (+latexextra, latexmk), GNU coreutils/procps/
  findutils/grep, curl, perl, perf, ghostscript, qpdf, py3-numpy/matplotlib.

## 2026-10-20 — Prompt 39

> no need to venv setup I think, I asked the system administrator to set up those. not latex
> though, you really don't need it, and it would slow down the sturtup of the sandbox!

- No /workspace/tools venv. The administrator will add the proposed tools to the image, without
  LaTeX; the user keeps compiling .tex files. Continue with static checks (braces, cite/bibitem,
  ref/label) before handing over .tex.

## 2026-10-20 — Prompt 40

> I put the two webpages into literarture directory (ACM-Authorship.pdf Authorship-COPE.pdf). And
> you have my OK to fetch the attribute lists of the ACM SIGSOFT Empirical Standards
> myself from their GitHub repository.

### Actions
- COPE verified (last reviewed 13 Feb 2023, doi:10.24318/cCVRZBms). ACM verified: policy UPDATED
  14 May 2026 — AI used to conduct research (incl. coding, testing) must be described in detail in
  the methods section; AI writing assistance no longer needs disclosure; authors must be
  identifiable humans. Earlier (April 2023) wording in literature.tex replaced.
- Empirical Standards cloned to /workspace/ref/empirical-standards (commit of 2026-10-14, CC0);
  General, CaseStudy, ActionResearch, EngineeringResearch, Benchmarking, OptimizationStudies and
  OpenScience copied to doc/literature/process/empirical-standards/ with SOURCE.txt.
- Finding: Case Study standard excludes experience reports and refers interventionist studies to
  Action Research, which refers technology interventions to Engineering Research. Proposed
  classification in literature.tex: revelatory longitudinal case study, human as participant
  observer, plus Action Research items for the intervention and Engineering Research/Benchmarking
  items for the solver.
- Policy PDFs moved to doc/literature/process/.

## 2026-10-20 — Prompt 41

> Now, I think I need you now to answer me to one question. And it was raised before. Should the
> process of writing the good clique solver go on as untill now, that is from your "memory", or
> should I ask you to read the literature on this question and find useful ideas there? From
> perspective of this publication aim!

### Answer (recommendation; decision is the user's)
- From memory first, as a closed, pre-specified phase from a frozen snapshot; then a literature
  phase, separately measured. Reason: the contrast is the publishable contribution (LLM2SMT =
  minimal guidance, CoreForge = from papers; nobody compared both in one case), it gives a
  within-case comparison against the n=1 objection, and it keeps the chain of evidence clean.
  Precondition: a written protocol before phase 3 (goals, budget, instance sets, stopping rule,
  what "from memory" means, how evil.pdf is declared).

## 2026-10-20 — Prompt 42

> OK, I'll think this over. Before exiting for now, can you give me the two paper you was speaking
> about? LLM2SMT and CoreForge?

- Sent both PDFs (doc/literature/process/). Decision on memory-vs-literature still open (user).

## 2026-10-21 — Prompt 43 (new session)

> welcome back! First, I changed the sor.out, now it does not crash, and I also uncommented some
> cout-s that gives you the present found maximum clique. I also added one more testfile to the
> tests directory -- it is not solvable by present programs, but who knows where we will end.
> Second, I read the two papers. I should say they are not too good ones. But my bigger problem is,
> that these are arxiv papers and I could not find them published. Is there any other papers
> similar, but published?

### Actions (prompt 43)
- Noted: new test /workspace/test/keller6.clq; user's sources appeared in /workspace/sorozat/ —
  NOT opened (user does not want me influenced by his solver).
- New sor.out works via /workspace/ref/sor; rerun of the 7 former crash instances started
  (bench/run_ref.py, label sor2, 600 s, logs bench/logs/ref-sor2/).
- Publication status checked: LLM2SMT, CoreForge, Xia et al. and the other close analogues are
  preprints only. Peer-reviewed related work found and downloaded: EoH (ICML 2024), ReEvo (NeurIPS
  2024), Davies et al. (Nature 2021), Da Ros et al. (ACM CSUR 2026, 103 studies, none with an
  LLM-written complete exact solver or max clique), O'Brien (CHI 2025). AI Scientist verified as
  Nature 651:914 (2026). literature.tex: new section "Publication status".
- Tools now in the image: pdftotext/pdfinfo, curl, perf, qpdf, procps pgrep.

## 2026-10-21 — Prompt 44

> OK, I read (partially) the Da Ros et al paper, and my primary problem is, that the data taken
> there is from january 2025, that is 2 years old. And from that it concludes, that no such paper as
> we seek is in the review! As being the first: as much as it lucrative, it means a very high
> probability of rejection as well. Maybe you can find a more recent paper on such subject, that is
> a stand-alone solver fully made by an LLM? combinatorial optimization of any kind would be the
> best, but at this point anything would do! I just really need to read such a paper, and obviously
> one that was accepted.

### Findings (peer-reviewed, 2025-2026)
- SysSpec (Liu, Zou, Zhang, Du, Xia, Chen), USENIX FAST 2026, Best Paper: complete concurrent file
  system generated by LLMs from formal specs (PDF, open access) — stand-alone system, not CO.
- LACE (Gong, Wang, Song, Sheu, Yan), Nature Machine Intelligence 8:1569, Oct 2026: LLM constructs
  complete heuristic algorithm portfolios for 36+4 CO problems — closest in CO; NOT open access.
- CoreForge was presented at LLM-Solve 2026 (CP/FLoC workshop, single-blind review): peer-reviewed
  at workshop level. KissatEvolve at LLM-Solve + ML4SP 2026 (heuristics inside Kissat).
- SAT Competition 2026 has AI-generated / AI-tuned sub-tracks; descriptions must quantify AI-written
  lines (reporting precedent; descriptions not formally published).
- LLM4AD survey now published: ACM CSUR 58(8), 2026.
- No peer-reviewed paper found yet with an LLM-built *exact* combinatorial solver.
- sor2 rerun (fixed sor.out): no crashes; hamming10-2 3.3 s, ehi-90-315-60 13.2 s,
  ehi-90-315-92 532 s (all = omega); timeouts at 600 s with best 342/345 (MANN_a45), 1096/1100
  (MANN_a81), 308/314 and 313/314 (ehi-24, ehi-32).

## 2026-10-21 — Prompt 45

> Reading the first one. Till then, maybe you var read the AI policy of the journal:
> https://www.nature.com/natmachintell/editorial-policies/ai

- Fetched (cookie redirect via curl); text saved as
  doc/literature/process/NatMachIntell_AI_policy_2026-10-21.txt (page undated).
- Springer Nature/Nature Portfolio now uses a green/amber/red risk framework; red = AI output
  presented as human-derived or undisclosed core reasoning, unverifiable outputs, AI authorship.
  AI-generated intellectual content is permitted with verification, oversight and disclosure.
  literature.tex policy bullet replaced.

## 2026-10-21 — Prompt 46

> OK, to be perfectly clear: I'm not to hide anything, but just the oposite! I think being cristal
> clear about the process is the most interesting thing. (At least for me it is, and maybe for some
> others.) In my head (may change some bit in the future, but for now) I see the paper as some
> introductory wording from me, that would include the prompts, the information given in advance
> that was crutial (for example to drop results below 1 sec), and so on. And also a closing
> evaluation, where I can point out if some of your ideas appeared before (some did), and also that
> they appeared but were not included in any clique solver. and so on a discussion. Your text in the
> midle explaining what you did and so on. (And we shall work on it to be more presentable.) I feel
> that we may try the Nature MI first, and if rejected go for a competition, as they are next year as
> I imagine.

### Plan recorded
- Process paper = human introduction (prompts, crucial prior information) + AI-written middle
  (what was done, results) + human closing evaluation (prior appearance of the ideas, whether used
  in any clique solver, discussion). Target: Nature Machine Intelligence; fallback next year.
- Nature MI facts (retrieved 2026-10-21): Article = main text <= 3,500 words (excl. abstract,
  Methods, references, legends), abstract <= 150 words, <= 6 display items; structure Introduction
  (no heading) / Results / Discussion / Methods. No presubmission enquiries accepted. Optional
  double-anonymized review exists.

## 2026-10-21 — Prompt 47

> I think "Perspective" is the best format: https://www.nature.com/natmachintell/content

- Nature MI Perspective (retrieved 2026-10-21): "discuss fast-moving or emerging topics in a scholarly
  way while also presenting an original, forward-looking vision"; opinionated but balanced; main text
  3,000-4,000 words; up to 100 references; peer reviewed. Footnote (*): Perspective/Review/Comment
  "should not include original (previously unpublished) research findings and may only contain
  minimal new supporting data"; non-primary, so not eligible for open access (subscription only).
- Consequence: the primary data (solver results, process record) must be public and citable first
  (technical report on arXiv + archived journal/logs/code with DOI); the Perspective then argues from
  them. Whether an arXiv report counts as "published" for them is unclear: ask via the journal's
  general contact form (presubmission enquiries are not accepted, contact is).

## 2026-10-21 — Prompt 48

> OK, noted. I think before submitting I shall contact the editorial team and ask them about this
> whole idea!

- User will contact the Nature MI editorial team about the whole idea before submitting.

## 2026-10-21 — Prompt 49

> By the way, remember, that we spoke about 3 texts, the first one is an extended technical report,
> what is written right now. That will be freely available before this publication!! I looked if I
> can get the paper, but not yet. (Asked a librarian if they could.) Till then, there are two pages
> that about this article, and maybe interesting:
> https://ioka.io/articles/let-models-propose-heuristics-software-must-judge
> https://github.com/PJ-NTU/LACE?utm_source=openai

- Noted: the extended technical report is published (freely) before the process paper — this
  satisfies the Perspective's "no unpublished findings" constraint.
- Read both pages: LACE repo (MIT; framework, 40 problems, 10-heuristic portfolios, 7109 instances,
  prompt templates; Gemini 3 Flash; re-evaluation without API key) and Jensen's blog commentary
  ("The model proposes mechanisms. The evaluator decides whether they work."). Added to
  literature.tex, with how our case differs (interactive, exact C++, optimality checked).

## 2026-10-21 — Prompt 50

> I've looked on the conferences and so on. (To answer your question: the conference direction is
> more next summer, because these conferences that arouse will be held mostly in the summer. Of
> course submission date is more like feb-march, but that is still half a year.) The Nature MI paper
> still seems to me an outlier, I have a feeling the authors provided a bunch of heuristics and let
> the AI use this portfolio. That is a nice approach, but totaly different from whatwe did. ;-)

- Fallback = summer 2027 conferences, submission deadlines about Feb-Mar 2027.
- Checked LACE code (cloned to /workspace/ref/lace, MIT): the initial portfolio is slot 0 = the
  problem's "starter_code", which is a trivial placeholder ("# Trivial placeholder; replace with your
  algorithm"), plus N-1 heuristics the LLM writes from scratch (operator prompt: "Design a ...
  heuristic from scratch ... Pick ANY standard CO algorithmic technique"). So the heuristics are not
  human-provided (in the released code); the human input is the generic framework (operators, MILP
  portfolio selection, prompts) and CO-Bench's feasibility/objective evaluators. Agreed that it is
  very different from our interactive, exact-solver case. Caveat: paper not yet read.

## 2026-10-21 — Prompt 51

> Fine. This is then a good candidate to look at in the end! Please collect the prompts that were
> used in order to make this heuristic small programs, because I think that is what I am looking
> for in order to proceed in our program writing.

- doc/process-paper/lace-prompts.md: all LACE prompt templates, extracted verbatim from the source
  files as text (commit d772b74, 2026-08-14, MIT licence noted): common frame (system preamble,
  tools prologue, output rules, imports hint), bootstrap, O1-O5 generation, O6/O7 repair, and the six
  Stage One contract prompts; plus how they are used (N=10, 8 iterations, T=0.7, uniform O1-O5,
  O6/O7 repair, complementary MILP selection) and my notes mapping them to our work and to exact
  search. Flagged: using them in phase 3 must be declared in the protocol.

## 2026-10-21 — Prompt 52

> OK, this is interesting. In some sence it is not related to us: they tell an awful lot of extra
> information to the AI, to be sencere. On the other hand it is good to understand what they did
> (and were accepted to be published in Nature MI).

- Agreed. Suggested making "information given to the AI" an explicit, comparable item in the paper
  (what LACE's prompts supply per call vs. what the user supplied in the first prompts).

## 2026-10-21 — Prompt 53

> OK, before proceeding, please check what you just said in details (and I also wanted to ask).
> There were just the roughly two prompts you just mentioned mefore I think vas version 3, and
> roughly one prompt before version 9? And that was all you based those two versions (as finalists
> for phase 1 and phase 2)?

### Check (journal + git)
- v3 code finished before prompt 8 (v3 results logged before prompt 8); tag v3-report at
  10-18 16:47 UTC after prompt 14 (first commit of the repo: nothing earlier is in git).
  Prompts before the v3 code: 1-7. With technical content: 1 (task, hard instances only), 3-4
  (statistics, search-tree size, progress hint), 5 (compare with CliSAT), 6 (CliSAT output fields),
  7 (sub-second results irrelevant); 2 = journal + 48 cores.
- Between v3 and v9: prompts 8-17. Decisive for the code: 15 (asked for novel approaches), 16
  (own code = no other clique solvers; nauty allowed), 17 (insisted on racing). Others: report,
  references, failed methods, pext question, literature list, no over-citing.
- Information that came NOT as prompt text: (a) running CliSAT (prompt 5) showed that its
  COLOR-SORT ordering alone solves keller5/latin_square_10/monoton-8 -> mcp's colour-sorted order
  (decisive for those) was taken from CliSAT's observed behaviour (credited in the report);
  (b) the user's paper (Szabo-Zavalnij 2022, prompt 12) was read before phase 2: it corrected an
  attribution (zgap = its Property 1) and gave "open directions" that were NOT implemented; phase-2
  ideas 1-4 are not from it as far as the record shows, but influence cannot be excluded.
- Correction of my previous answer: "never contained an algorithm, a checker or a list of
  techniques" holds for the prompt texts, but not for the information channels (a) and (b).
- Journal dating error: prompts 17-20 are headed 2026-10-19, but git shows the racing commits after
  prompt 17 at 10-18 21:25-23:40 UTC (session end 23:48); the new session started between 19:15 and
  21:25 on 10-18. Git timestamps are authoritative.

## 2026-10-21 — Prompt 54

> OK, that confirms my perception about the work. Please make a documentation about this. To be
> exact what input you recieved to achive the final program to phase 1 and 2. Then we shall
> proceed.

- doc/process-paper/inputs-phase1-2.tex, generated from the journal (messages quoted verbatim)
  and git: timeline (UTC), phase 1 = messages 1-7 (code-affecting 1, 3, 4, 7; 180 words),
  messages 8-14 no effect on the code; phase 2 = messages 8-19 (code-affecting 15, 16, 17;
  180 words; evaluation 18, 19); other channels (environment, background knowledge, CliSAT's observed
  orderings -> colour-sorted order, CliSAT repository instances, the commissioner's paper, nauty);
  what was not given; summary table. Found while checking: message 19 also preceded v9.

## 2026-10-21 — Prompt 55

> Also add two things: 1) the "sub-second" requirement was aiming you for the hardest problems --
> if you had not have given this, you may had proposed an effective program for small instances.
> 2) collection of benchmark problems. They also hand picked by me, and represent hard instances
> including those having many symmetry groups.

- inputs-phase1-2.tex: new section "Two steering inputs" (sub-second criterion; hand-picked
  collection: 51 instances during both phases, hard and partly highly symmetric, which made symmetry
  pruning measurable); collection row in the channel table; summary and abstract updated.
- Correction: the 30 new lines in the root info_clique.txt (and /workspace/test/info_clique.txt)
  are written by the CliSAT binary itself (statistics per run, in its working directory) — from the
  evil-big runs on 2026-10-19 — not by the user, as I had wrongly said. Committed as run output.
  /workspace/test/probable.cpp predates the project; not used per the record.

## 2026-10-21 — Prompt 56

> OK, that is good, we need to keep that tex intact for the future. Also the two end programs in
> question.

- Verified: the sources at tags v3-report and v9-report rebuild BYTE-IDENTICALLY (same SHA-256) to
  the frozen benchmarked binaries bench/mcp-v3 and bench/mcp-v9 (g++ 15.2.0, Alpine 3.24.2, Zen 3;
  v9 with ext/nauty).
- Read-only archive /workspace/mcp-c-snapshots/2026-10-21-phase1-phase2-final/: inputs-phase1-2.tex
  (commit 8178720, new tag inputs-phase1-2-doc), v3 and v9 source archives (git archive of the tags),
  the two frozen binaries, nauty 2.8.9 tarball, README.txt (provenance, build, verification),
  SHA256SUMS. Files chmod a-w.
- Rule from now on: the archived tex and the two programs are not to be changed; later work goes into
  new files and versions.

## 2026-10-21 — Prompt 57

> Now we can proceed. Find and read any relevant and possible publication on the problem we work
> on (maximum clique), check if there are new ideas present, and if you would decide they worth so,
> include them in the next program version. If there are papers you feel you need but canot get
> from the web ask me, if I can provide them.

### Protocol for this phase ("phase 3: literature"), fixed before reading
- Decision by the user: the next phase uses the literature (no separate "from memory" phase).
- Baseline: v9 (frozen, archived, byte-identical rebuild). Every change is measured against v9.
- Allowed: ideas from published papers (attributed in code comments, journal and report).
  Still NOT allowed: code from (or reading the source of) other clique solvers; nauty stays the only
  external code. CliSAT/MoMC/IncMC2/sor remain black-box references.
- The user's own solver paper is not sought (his stated role); /workspace/sorozat stays unread.
  If a paper of his appears in the search, it is listed, not used, and the user is asked.
- Inputs declared so far for this phase: EVIL paper (read 2026-10-19), LACE prompts (2026-10-21).
- Measurement as before: correctness harness (brute force, proof checker, ASan) for every change;
  tuning set first; final: 60 in-sample (600 s), 123 out-of-sample (300 s), evil-big (1800 s);
  <= 48 processes.
- Output: doc/literature/clique/ (papers), notes per paper with "new idea? already in mcp?
  worth trying?", list of papers to request from the user.

### Literature phase: surveys (two helper agents, 2026-10-21)
- doc/literature/clique/: about 40 papers (open access, title pages checked), notes-bounds.md and
  notes-search.md (per-paper idea, status in mcp, worth trying). Papers only; no solver code read.
- Rule slip, reported to the user: the search agent downloaded and partly read Marino, Buffoni,
  Zavalnij, arXiv:2403.09742, before noticing the author list; file deleted, content not used.
  Szabo/Zavalnij items found are listed under "found, not used".
- Verified myself in the CliSAT paper: filtering at (kappa+1)-partite nodes (FiltCOL, FiltSAT),
  incremental bound mu (Eq. 8), SATCOL; ablation (67 instances): without filtering 40/67 solved,
  vc/ehi/lat 0/5 each, sud 2/5 — the families where mcp is weak out of sample.
- Candidates: A partite subtrees (CliSAT + Bfilt); B incremental bound mu (CliSAT, IncMC2);
  C smallest-class branching with slack (Debroni et al. 2011, Heule et al.); D dominance
  (McCreesh-Prosser 2016, Hebrard-Katsirelos 2018); E decomposition for EVIL (Campos-Carmo-Nogueira
  2022 + own derivation); F Lovasz theta as root bound for EVIL (Csonka-Simonyi 2024), offline first.
- Implemented A as options --partite B / --pfl N (own code; search.cpp: tick() refactor, partite(),
  pfail_test(); hook at nodes with exactly kmin colour classes). Smoke test p_hat300-3: correct.

## 2026-10-21 — Prompt 58

> Note: as the task is to gather all posible literature you should not exclude my papers.

- Rule changed by the user: the commissioner's papers are included in the literature phase
  (including his solver papers). His solver SOURCE (/workspace/sorozat) stays unopened (code rule:
  no code from other clique solvers) unless he says otherwise.
- Marino-Buffoni-Zavalnij (arXiv:2403.09742), excluded earlier, may now be used.
- Development set for structured graphs (keeps oos_hard untouched): the 164 instances of the CliSAT
  csplib/misclib collections that neither ordering solved in 60 s during the screening.
- Harness for --partite/--pfl: 3500 random graphs (mixed, dense, symmetric) x 33 configs, 0 failures.

## 2026-10-21 — Prompt 59

> I already deleted the directory sorozat. and obviously you still forbidden to use other codes for
> clique solving, only helper codes for a different specific subproblem alowed, but you need to ask
> aproval first in each case.

- /workspace/sorozat removed by the user.
- Code rule restated: no code from other clique solvers; external helper code only for a different,
  specific subproblem (as nauty for automorphism groups), and only with the user's approval asked
  for each case beforehand. (nauty: approved in prompt 16.)

## 2026-10-21 — Prompt 60 (and mid-turn messages)

> I put some requested items to doc/literature -- you may move them! Li's page is not accessible
> right now, some temporary problem. The repository from Brazil is also tmed out, but one item I
> found elsewhere.
> Note: as the task is to gather all posible literature you should not exclude my papers. Did you get
> this?
> By the way: sor.out had the same problem. It crashed when there were too many color classes.

- Moved to doc/literature/clique/: McCreesh-Prosser CP 2014, San Segundo-Nikolaev-Batsyn infra-chromatic
  (COR 2015), Nikolaev-Batsyn-San Segundo LION 2015 (reusing colouring), Ostergard DAM 2002, Tavares
  PhD 2016 (UFC/Avignon, exact max-weight clique).
- Confirmed the user's-papers rule (prompt 58); the helper collecting them hit a usage limit at 15:00
  UTC and was resumed.
- First partite benchmark (dev 52 + tune 18, 300 s): runs "WRONG" were in fact crashes "word arena
  overflow": partite subtrees need ~k^2/2 class rows along a path (k = classes, hundreds on MANN_a45,
  ~2000 on vc-exact); the arena holds about one row per level; the random harness graphs are too
  small to show it. Fix: class rows malloc'd/freed in partite(). MANN_a45 now 345 in 7.8 s (v9 7.1 s).
  (The user notes sor.out crashed for the same reason.) Unbiased numbers pending: harness (2500
  graphs) + benchmark rerun with frozen bench/mcp-p2 (bench/run_p2.sh).
- Crash-free part of the first run (indicative only): dev v9 6/52 solved, partite 15-16/52;
  tune 18/18 vs 17/18.
- The commissioner's papers: doc/literature/clique/notes-szabo-zavalnij.md (40 entries, 33 PDFs).
  Candidates taken from it: G edge-level k-partite consistency (Mathematics 2022 Props 2-4) at partite
  subtree roots; H struction on 2-element classes; I Russian-doll search as a racing alternative for
  EVIL (EVIL paper: Cliquer fast on chv12/s3m25 families); plus the correctness rule on mixing
  answer-preserving and optimum-preserving reductions (relevant with orbit pruning).

## 2026-10-21 — Prompts 61-62

> Are there more papers for me to downlowd? I know of two items right now.
> I had in mind 1. and 2. 3 and 4 downloaded, you may move them! You listed 3 of my work, do you
> need it?

- Outstanding list given (Li-Jiang-Xu LION 2015; David MSc 2025 UFC; San Segundo et al. Appl. Intell.
  2016; Barta-Montemanni JOTA 2022; three of the user's own works).
- Received and moved: San Segundo, Lopez, Batsyn, Nikolaev, Pardalos 2016 (initial ordering). The
  Barta-Montemanni PDF was not found in the workspace. Items 1 and 2: the user is getting them.
- User's three works: answered (see reply).
- Partite rerun (fixed, frozen bench/mcp-p2): harness 2500 graphs 0 failures; benchmark 0 wrong /
  0 errors. Dev (52 structured, 300 s): v9 6 solved / 14424 s; --partite 1: 17 / 11540;
  --pfl 2: 16 / 11701; --pfl -1: 15 / 11529. Tune (18): v9 18 / 843; part 17 / 868 (C250.9 300 vs
  297); pfl 2: 18 / 842; pfl -1: 18 / 803. Loss: monoton-8 27 -> 34-35 s. Variant choice pending.
- User's three works not needed for the solver (SYNASC 2018 and LSSC 2015 are in his thesis; SN ORF
  2021 only as a benchmark source).

## 2026-10-21 — Prompt 63 (answers to the open-question list)

> 1: no need, when I will write I can decide on it then. 2: I think we leave the log as it is now. When
> we will get to publishing we can decide what to do. (Anyway, the question is not timely, we are not
> done yet, the log will be longer, maybe much longer.) 4.: It seems usefull, but you can include it to
> the technical report -- you can make a self evaluation part about this whole process. The technical
> report need not to have myself as an author, it can be written by you, and I can give insits what to
> evolve, etc. 5: that was already decided, and it is a natural answer. 6: All questions for the public
> repository are for later. We did not finished pur job yet! 7: only tex files needed to be saved.
> 8: maybe the difference in timezone? I am in CET, while for example /status counts in UCT..?
> 9: no question yet. 10: for later.

- Technical report: authored by Claude, with a self-evaluation chapter on the whole process (incl. the
  "information given to the AI" table); the user advises what to develop.
- Transcripts, release, public repository: decided later. Nauty-like approvals: none pending.
- doc/: only .tex kept; LaTeX outputs untracked and ignored (.gitignore); the user's edit of
  publication-notes.tex committed.
- Dating: see reply (CEST = UTC+2 does not move 21:25-23:40 UTC past midnight).

## 2026-10-21 — Prompt 64

> I think the timing is of less interest. It does not effect anything. By the way, what is the 1 shell
> runing in background doing? What is your progress with the given task?

- The background shell was a stuck watcher: `while pgrep -f "mcp-c/mcp -t 300"` matched its own bash
  command line (same self-match error as on 2026-10-19, now with procps pgrep) and slept forever.
  Killed. Lesson: wait on a marker file or on the runner's PID, never on a pattern contained in the
  waiting command itself.
- Progress report given (see reply).

## 2026-10-21 — Prompt 65

> Poceed then.
- Variant choice: --partite 1 --pfl -1 as v10 default candidate (best on tune: 18/18, 803 s vs v9 843;
  dev equal to plain partite within noise; racing makes runs non-deterministic, e.g. ehi-90-315-68 4 s
  vs 129 s between variants).
- Implemented G: --pedge L (1: Prop. 3 edge colour index, 2: + Prop. 4) of Szabo-Zavalnij,
  Mathematics 10:697 (2022), once per partite subtree at its root after vertex propagation, on a
  private adjacency copy (PA) of the subtree's vertices; edge deletions are answer-preserving within
  the subtree. p_hat300-3: no pass needed (all partite roots close by vertex propagation).
  Comparisons use --race 0 (deterministic). Harness with two pedge configs running (40 jobs).
- --pedge results (--race 0, 150 s, 4 structured instances): pass reached at most once per instance
  (subtrees close by vertex propagation first), 0-15 edges deleted, Prop. 4 costly (geometric-50:
  2 -> 15 s). Decision: --pedge stays optional, default off. Harness with pedge: 2800 graphs, 0 fails.
  Note: with racing off, ehi-85-297-00 / aim-100-2-0-unsat-3 time out (racing solves them in 3-4 s).
- Implemented C: --pslack S (Debroni et al. 2011 / Heule et al. style): partite subtrees also at nodes
  with up to kmin+S classes; branch on the smallest class plus a "class unused" child; empty class
  consumes slack; vertex deleted if more than s other classes lack a neighbour (inherited colour index);
  forcing, failed-vertex tests and edge pass only at s = 0. p_hat300-3 (--race 0): slack 0/1/2 =
  1.04/1.24/1.73 s. Harness + dev/tune benchmark (frozen bench/mcp-p3) running.
- WRONG ANSWER found and fixed: --pslack 1 gave omega(brock400_1) = 26 (true 27), deterministic.
  Located with a temporary debug check (subtree that must contain a known maximum clique Q* returns
  without it): partite() returned right after recording a clique beating the incumbent; with slack,
  classes can remain that extend it (27 lost after 26 was found). Fix: record and continue. Slack 0
  was not affected (there no class remains). brock400_1 now 27 in 208 s.
- The random harness missed it because the initial heuristics usually find omega on small graphs.
  New test option --no-heur (search starts from an empty incumbent) and three harness configs with it.
  Mutation test: the old line restored -> 19 failures in 400 graphs; the harness now catches it.
- Rerun (bench/run_p4.sh, frozen bench/mcp-p4): harness, then slack 1/2 benchmark.
- Rerun (fixed slack, frozen mcp-p4): benchmark 0 wrong. Dev: s0 16/11536, s1 16/11365, s2 17/11073;
  tune: s0 18/852, s1 17/1116, s2 15/1863 (monoton-8 27 -> 87/140 s, MANN_a45 8 -> 66 s/unsolved,
  p_hat1000-2 47 -> 168 s). Decision: --pslack stays optional, default 0.
- Harness found a second bug (14 failures, only with --pslack 9 --pedge 1 in -k mode): the edge pass
  was postponed from a root with slack to a descendant without slack; its deletions in the shared
  private adjacency then held for the descendant's siblings. Fix: edge pass only at the partite
  subtree root itself, skipped when the root has slack. Failing seeds pass; full harness rerun
  (bench/run_h5.sh, 3900 graphs).
- Candidate B (CliSAT/IncMC2 incremental bound mu) NOT adopted: mu is strong because the child of
  b_l in CliSAT's incremental branching contains the already FINISHED siblings b_1..b_{l-1}, whose
  results tighten mu. mcp branches from the highest colour down; a child contains the NOT yet searched
  vertices, so no finished-sibling information exists; the colour bound plays mu's role. Adopting mu
  would mean reversing the branching direction. Recorded as a structural mismatch.
- Candidate D implemented (not yet built/tested): --dom D, McCreesh-Prosser 2016 dominance after each
  finished branch v: remove w with N(w) & P subset of N(v). Composition with orbit pruning argued
  sound (each removal rests on an earlier completed subtree; no circularity).
- Dominance benchmark: dev base 15/11586, dom1 15/11550, dom2 16/11479; tune 17/877, 17/902, 17/892;
  differences within racing noise. Harness 2900 graphs 0 fails. Decision: --dom optional, default off.
- EVIL: partition bound (new partbound.cpp, --pbound 1): for any vertex partition, omega <= sum of
  omega(parts); parts = components of the complement graph H keeping H-edges whose endpoints share
  >= t H-neighbours, recursive with growing t for parts > 64 vertices (common neighbours counted
  inside the part); exact omega for parts <= 64, colouring bound otherwise; only density >= 0.9;
  ideas: EVIL paper (Szabo-Zavalnij 2019: copies, s-clique-free colouring), decomposition of Campos-
  Carmo-Nogueira 2022; clustering and recursion own. Prototypes (Python): global threshold proved
  omega on chv12x30, myc23x15, s3m25x15; triangle-free greedy colouring (s=3 bound) gave 100 vs 60 on
  myc11x30, affinity-greedy worse.
- Result on evil-big (60 s): 15/20 solved (before: 5, the myc5 family; all other solvers 5 at 1800 s);
  10 instances unsolved by every solver in 30 min now proved in 1-2 s (myc23 x4, chv12 x3, s3m25 x3).
  Open: myc11 x4 (bound 77-146 vs 60-120), s3m25x30 (bound tight 120, heuristic finds 118).
- Harness (pbound configs, k-mode checks catch a bound below omega) + dev/tune running (bench/run_p6.sh).
- Partition bound benchmark (frozen mcp-p6, before refinement): harness 3500 graphs 0 fails; dev 15 ->
  20/52 (3 dev evil instances proved in 0.4-0.6 s), tune 18/856 (unaffected); cost <= 0.39 s.
  Decision: v10 defaults = --partite 1 --pfl -1 --pbound 1.
- Refinement of the partition (myc11 family; diagnostic showed copies split into fragments): merge
  phase (union <= 64 vertices with smaller exact omega; candidate pairs need >= 20 % non-edges),
  vertex moves (exact omega of both parts drops; target part >= 3 or >= 50 % non-neighbours),
  dissolve (all vertices of a part <= 8 placed elsewhere without raising any exact omega); stops when
  the bound reaches the incumbent, budget 5x2 s. Every step keeps a partition, bounds exact.
- evil-big (60 s): 19/20 solved (myc11 x4 now 1.1-7.7 s); open: s3m25x30 (bound tight 120, clique 118).
- Harness after refinement: 3500 graphs, 0 failures.
- s3m25x30 analysed: with the tight bound a 120-clique takes 4 vertices from each of 30 copies; ~125
  four-cliques per copy, pairwise compatibility 0.98^16 = 0.72; expected solutions ~125^30 *
  0.72^435 ~ e^1.4: a random CSP at its threshold. Left open.
- v10 = v9 + --partite 1 --pfl -1 --pbound 1 (defaults). Frozen bench/mcp-v10. Final evaluation
  started detached (bench/run_v10.sh): harness on defaults, all60 600 s, oos_hard 300 s, evil-big
  1800 s.
- v10 evaluation (no wrong answers; harness 3900 graphs 0 fails): evil-big 19/20 (v9 5); in-sample
  46/60 sum 10579 s (v9 46/10119); out-of-sample 121/123 sum 1929 s (v9 122/1693); vs CliSAT hard
  in-sample 11/17/14 (v9 17/11/14). Out of sample big gains (ehi, vc-exact, rand-2, evil up to 10x)
  and big losses (gordon_royle, aim, qwh up to 5x; aim-50-6-0-sat-4 timeout).
- Cause 1 (design): partite mode 1 REPLACES the MaxSAT step at gap-0 nodes; on random-like graphs
  15-20 % more nodes. New --partite 2: MaxSAT step first, then partite on the survivors (absorbed
  vertices dropped from the single branching class: an improving clique takes exactly one vertex of
  that class and it must be non-absorbed). Node counts = MaxSAT alone; brock400_4 18.0 s vs 23.2 s.
- Cause 2 (method): v9 timings in the evaluation are from 2026-10-18; side by side today v10 is only
  2-7 % slower than v9 (brock400_4 20.9 vs 21.4 s). Timings across campaigns are not comparable ->
  from now on the baseline is rerun in the same campaign. Same-campaign dev+tune run started:
  v9 binary vs mode 1 vs mode 2 (bench/run_p7.sh, frozen bench/mcp-p7), after a harness.
- Same-campaign dev+tune (harness 2300 graphs 0 fails): dev v9 6/14458, mode1 20/10556, mode2
  19/10557; tune v9 18/725, mode1 17/868 (+20 %), mode2 18/773 (+7 %). Decision: v10 = partite mode 2
  (+ --pfl -1, --pbound 1). Earlier "v10" (mode 1) renamed v10a (bench/mcp-v10a, results *-v10a).
- Final campaign started (bench/run_v10b.sh, all in one campaign): harness on v10 defaults; v9, v10,
  v10 --pfl 0 on all60 (600 s) and oos_hard (300 s); v10 on evil-big (1800 s). Results F-*.csv.
- FINAL CAMPAIGN (one campaign; harness 3900 graphs 0 fails; 0 wrong answers):
  in-sample 600 s: v9 46/10271 s, v10 46/10305 s, v10 --pfl 0 46/10266 s;
  out-of-sample 300 s: v9 119/2681 s, v10 122/1500 s, v10 --pfl 0 120/1949 s;
  evil-big 1800 s: v10 19/20 (1841 s), v9 and all references 5/20 (sor 1/20).
  v9 itself: 122/1693 s (2026-10-18) vs 119/2681 s (today) on the same instances -> machine-state
  dependence of timings is large; only same-campaign comparisons count.
- Decision: v10 = partite mode 2 + failed-vertex tests (--pfl -1) + partition bound (defaults).
- CliSAT rerun in the same campaign started (bench/run_clisat_F.sh), for fair head-to-head numbers.
- Next: report chapter on the literature phase.
- Report: new section "Third phase: ideas from the literature" (protocol, method lessons, partite
  subtrees, partition bound, ideas not adopted, result v10), tables generated by
  bench/mktex_phase3.py (phase3_ideas, phase3_final, phase3_evil); five new bibitems (Bfilt, Campos et
  al., Debroni et al., Brakensiek et al., McCreesh-Prosser) with data checked against title pages.
  CliSAT same-campaign rows will replace the marked (*) earlier-campaign rows when that run ends.

## 2026-10-21 — Prompt 66

> Please stop timing  CliSAT, we will run a proper timing later, when the load is acceptible.

- CliSAT same-campaign rerun stopped (41 of 60 in-sample DEG-SORT runs done; kept as
  bench/results/F-clisat-o1.partial-stopped.csv, not used). Proper timing of all solvers later, when the
  machine load is acceptable. The report keeps the earlier-campaign CliSAT rows marked (*).
- Process slip: `pkill -f /workspace/ref/clisat` killed my own command's shell (its command line
  contained the pattern) — third self-match incident; the solver processes were stopped anyway.
  Watcher stopped with an explicit exclusion of the current shell.

## 2026-10-21 — Prompt 67

> not yet. tomorrow we continue!

### State to resume from
- v10 = v9 + --partite 2 (MaxSAT step, then partite subtrees) + --pfl -1 + --pbound 1 (defaults);
  frozen bench/mcp-v10; evaluated in one campaign (F-*.csv). Not yet tagged/archived (user: not yet).
- Report: section "Third phase: ideas from the literature" written; abstract not yet updated;
  CliSAT rows from earlier campaigns (marked *); proper timing of all solvers later at low load.
- Open: s3m25x30 (evil-big; tight bound, clique not found); options kept off: --pedge, --pslack,
  --dom; not tried: theta (needs approval for an SDP solver), struction, Russian-doll racing.
- Papers still coming from the user: Li-Jiang-Xu LION 2015, David MSc 2025 (UFC).

## 2026-10-22 — Prompt 68 (new session)

> I put the Nature MI paper into the literature directory. You can use it when we go back to writing
> the paper. The two missing items is still unavailable -- I suspect that there was a major security
> incident yesterday conserning php, and many sites are still shut down. Next: the machine load is
> normal now, so if you feel need to rerun any measurements that were problematic yesterday, you may
> do so now. (I would not recommend a full scale measurement rerun yet, as we will work on the program
> further.)

- LACE paper (Gong et al., Nature Machine Intelligence 2026) filed as
  doc/literature/process/Gong_Wang_Song_Sheu_Yan_2026_LACE_NatMachIntell.pdf (for the process paper).
- Load at session start: load average 6.5 on 192 cores.
- Calibration run (bench/run_calib.sh): v9 and v10, 2 repetitions each, interleaved, 16 parallel jobs,
  300 s, on the 18 tuning instances + 27 out-of-sample instances with > 2x v9/v10 difference in the
  final campaign (bench/calib_oos.txt). Questions: run-to-run noise (racing), load/parallelism effect
  (vs 48 jobs), whether the large differences (incl. losses gordon_royle_7/11/25, qwh-15) are real.

## 2026-10-22 — Prompt 69

> OK, I wanted to say something different, but go on, work on those you proposed! (And you can use up
> to 48 processes still.)

- Continue with the calibration, then the real losses. Kept the calibration at 16 jobs and added no
  heavy load beside it, so that its timings stay clean; meanwhile log analysis only (no CPU).

## 2026-10-22 — Prompt 70

> The machine has 96 phisical cores, so using 48 is more than good! But actually I was thinking the
> same, it turned out that the load of the phisical machine _does_ affect your work bacause of the
> measured timings comparision. I will certainly write this into the paper as an important insight of
> such work wit AI.

- Machine: 96 physical cores (192 logical, SMT). 48 jobs are fine as such; the problem is shared
  load from others (and SMT siblings, memory bandwidth). The user will put the load-dependence of
  timing comparisons into the paper as an insight of this kind of work.

## 2026-10-22 — Prompt 71

> I also can add, that cpu boost is swithed OFF on this machine, so the cores run steadily at 2GHz.
> So timing of an algorithm is as precize as possible.

- Frequency boost off, cores at a steady 2 GHz: no frequency effect in the timings. Remaining
  sources of variation: shared load (SMT siblings, memory bandwidth, caches) and racing's
  wall-clock-dependent decisions.
- CALIBRATION RESULT (16 jobs, load avg 6-9, 2 reps each, 0 wrong): repetition noise median 0 %,
  max 3 % (racing deterministic at normal load). Tuning set: v9 662/664 s, v10 664/666 s -> equal
  (yesterday's "+7 %" for v10 at 48-job load was noise). Out-of-sample calibration list (27):
  v9 721 s, v10 465 s (-35 %, real). Load effects under yesterday's load were huge: aim-50-6-0-sat-4
  v9 29 s now vs timeout then; aim-100-2-0-sat-1 2.5 s vs timeout (racing reads the clock -> other
  path). qwh-15 is a win (27.5 -> 23.9 s). Real losses only: gordon_royle_7 40 -> 179 s, _25 22 -> 95,
  _11 6 -> 19 (failed-vertex tests: 115M tests on 510k partite nodes on gordon_royle_7).
- Cause in code: after a successful failed-vertex test the node loops back and tests ALL vertices
  again (fixpoint) -> up to quadratic per node. Variants to test: one test pass per node; tests only at
  the partite subtree root.
- --pflmode test (calibration list, 16 jobs): mode 0 465 s, mode 1 473 s, mode 2 975 s (gordon_royle_25
  timeout): the failed-vertex tests are needed; the fixpoint is not the cost. Keep mode 0.
- Partite helps most gordon_royle instances (_10, _14, _23, _31, _48 ~2x faster) and hurts three (_7,
  _11, _25); no clean static signal (tests per partite node 200-240 in losers and in winner _23).
  -> --race-part: racing gets one extra probe, the preferred order without partite subtrees (probed
  before the preferred one with partite, which stays last and may continue). Harness + calibration
  list run with it (bench/run_p9.sh, frozen bench/mcp-p9).
- --race-part result (calibration list, 16 jobs, harness 1800 graphs 0 fails, 0 wrong): out-of-sample
  27: v9 721 s, v10 465 s, v10+race-part 303 s; gordon_royle_7 179 -> 46 s, _25 95 -> 28, _11 19 -> 6
  (racing chose "no partite" on those); winners keep most of the gain (+~3 s probe each). Tuning 18:
  664 -> 707 s (+6.5 %, the extra 3 s probe).
- Decision: v11 = v10 + --race-part (default on; --race-part-off). Frozen bench/mcp-v11. Harness on v11
  defaults: 2300 graphs, 0 failures. No full campaign (user: later, at proper timing).

## 2026-10-22 — Prompt 72

> First, I downloaded the conference book for the Li's publication, in LION2015.pdf pp 268–274 you
> should find it. Second, You can use an externel SDP solver -- I did not answered it, because you
> stated you will ask later, but I think never did. Third, proceed with developing the program! Tech
> Report can wait after.

- Li, Jiang, Xu, LION 2015 (LNCS 8994), book pp. 268-274 = PDF pp. 280-286 of LION2015.pdf, extracted
  to doc/literature/clique/Li_Jiang_Xu_2015_incremental-MaxSAT-reduce-branches_LION.pdf.
  Ideas: (a) relaxation: instead of marking conflicting independent sets used, add one new vertex z per
  set of the conflict (z's of one conflict pairwise non-adjacent, non-adjacent to their own set,
  adjacent to all else); the sets can take part in later conflicts -> more absorbed branching vertices.
  NEW for mcp (it marks sets used). (b) static branching order beats a smaller dynamic branching set:
  contrary to mcp's design (recolouring per node), not followed.
- SDP solver approved by the user (I had said I would ask and did not). Choice: SCS (MIT) via Python
  cvxpy, offline theta experiment first, kept separate from mcp.
- Plan: --satrelax (relaxation in sat.cpp), harness + calibration; then the theta experiment. Report later.
- Implemented --satrelax (sat.cpp): relaxation per Li-Jiang-Xu 2015: per conflict a z-group (one z per
  clause of the conflict); z's interact only with their group (true z falsifies group-mates); unit
  literal may be a z (unit_lit); trail arrays grow dynamically (ensure_trail); per node npair/ngroup
  reset; failed-literal tests skip classes with z's (conservative); MCP_CHECK subset check off in this
  mode (claims rest on z's). Absorbed vertices are not kept as clauses (weaker than the paper, sound).
  p_hat300-3 (--race 0): absorbed 69.6 -> 73.9 %, nodes 27031 -> 22658, time equal, omega 36.
- Next: harness with 3 --satrelax configs (added), then calibration list (16 jobs) vs v11.
- --satrelax result (harness 2800 graphs 0 fails; calibration 16 jobs, 0 wrong): tuning v11 684 s,
  relax 694 s; out-of-sample list 555 vs 550 s; gains p_hat500-3 -13 %, C250.9 -6 %; losses dsjc1000.5
  +13 %, sanr400_0.7 +11 %. Neutral -> option, default off.
- Racing fragility found: the same v11 binary gave gordon_royle_25 28 -> 111 s and gordon_royle_7 46 ->
  215 s between this morning's run and this one: racing chose partite this time; load average during the
  run ~19 (morning 6-9). Wall-clock probes make the program's own decisions load dependent. Next
  candidate: load-independent racing (decisions from a deterministic work measure instead of seconds).

## 2026-10-22 — Prompt 73

> As you pointed out, the context is neer full, and I also recognized it in your behaviour. So I think
> you should collect all open work to-do, and after that compact the context!

- All open work collected in TODO.md (program, measurements, report, process paper, literature).
  Next program step proposed (answer pending): load-independent racing. Context to be compacted.

## 2026-10-22 — Prompt 74 (after /compact)

> Before proceeding: Am I right, that if the context filled up, then your answers are less good in some
> sense? I noticed you stopped when no work was done and no waiting when the task was given; I noticed
> stip in the middle of a long process, and so on. If so, what percentage of the context is safe to keep?

- Answer: yes, quality degrades with a long context (older details and standing instructions are
  followed less reliably; more premature turn endings). No exact threshold can be measured by me;
  working rule adopted: compact at ~40-50 % (400-500k of 1M), never beyond ~70 %; keep TODO.md current
  so compaction is cheap; keep large outputs (logs, papers) out of the context (files, subagents).

## 2026-10-22 — Prompt 75

> Yes, we shall do it. But I fail to see how would you implement measurements load independently?
> Also, you made this task given some difference between morning and midday rauns, and you pointed out
> load of 15. But the machine has 96 phisical cores (and lots of memory), so I presume loads up to 80
> can't relly have any effect.

- Checked the racing logs: the user is right, load was NOT the cause. In both gordon_royle cases the
  probes tied exactly in the estimator (gordon_royle_7: both "explored 3.125 %" = 1/32, predicted
  96.01 vs 96.02 s; gordon_royle_25: both "100 %", 3.000 vs 3.002 s); milliseconds of timer noise
  picked the winner. Probe node counts differed by only ~2-3 % between the runs. The earlier
  "load-dependent racing" diagnosis (prompt 72/73 entries) is withdrawn.
- Cause: the learned progress estimate used the levels of csize 0..3 only. (1) On gordon_royle_25
  the root has one child and partite mode 2 makes the whole search one partite subtree (entered at
  depth 0), so no level carried information ("100 %"); (2) partite nodes never fed the estimator.
- Answer to the "how": a load-independent measure would count work instead of seconds (e.g. weighted
  node counts), but it is not needed for this defect; the fix is an estimator that sees the tree.
- Implemented: estimator stack over the current path: the topmost 64 branching nodes with >= 2
  children (normal and partite nodes; one-child nodes skipped); regression feature x only on the top
  4 entries, deeper ones use the mean of finished siblings; deleted children excluded from the fit.
  gordon_royle_25: partite 0 now predicts ~18 s, partite 2 ~11-15 min (actual totals 28 s / 111 s).
- Evaluation started (bench/run_p11.sh): harness 2500 graphs; calibration list v11 vs p11, two
  repetitions each, run pairwise concurrently (16 + 16 jobs) -> decision reproducibility.
- Results (11:37): harness 2500 graphs 0 failures. Calibration list, runs a/b concurrent: tuning
  v11 710/712 s, p11 690/692 s; out-of-sample v11 469/386 s, p11 325/325 s. v11 flipped between its
  own two runs under identical load (gordon_royle_7 213/46 s, gordon_royle_25 28/111 s): coin toss
  confirmed; p11 identical decisions and times in both runs. p11 loss: gordon_royle_23 26 -> 51 s
  (partite 2 predicted 860 s, true ~23 s).
- Dev set (52 structured, 300 s): v11 21 solved / 10210 s, p11 22 / 10223 s; p11 loss
  rand-2-26-26-325-155-4 124 -> 198 s, same pattern (partite estimate too pessimistic).
  Hypothesis: node-based share, time per node not constant (partite nodes near the subtree root are
  expensive). Measuring bias: 40 instances x 4 fixed configs, estimate at 3 s vs true time
  (bench/run_estbias.sh).
- Bias result (40 instances x 4 fixed configs, estimate at 3 s vs true time): median log10(pred/true)
  normal 0.12-0.19, partite 0.54 -> partite overrated by a further factor ~2.4. Decisions that matter:
  rand-2-26 needs a partite factor 1.33..3.6 (gordon_royle_7 flips above 3.6); gordon_royle_23 is
  off by a factor 47 (no global factor fixes it). Added --race-pscale F (partite probes' predictions
  divided by F), default 2 = p12 (fitted on these 40 instances -> must hold on the full lists).
  Campaign p11 vs p12 on calibration + dev lists (bench/run_p12.sh, 4 x 12 jobs).
- p12 campaign (12:27): tuning p11 690 / p12 679 s; out-of-sample 325 / 325 s; dev 22 / 22 solved,
  10228 / 10145 s (rand-2-26-26-325-155-4 198 -> 118 s); no regression > 15 %. p11 reproduced its
  earlier campaign (690, 325, 10228 vs 10223 s). Adopted: v12 = v11 + path-stack estimator +
  --race-pscale 2 (frozen bench/mcp-v12). Open: gordon_royle_23 (partite estimate off by x47).

## 2026-10-22 — Prompt 76

> Well, according to our "protocol", it is not for me to decide what direction you should go! You must
> decide that. Do not forget the goal: to make the best possible maximum clique solver for hard
> instances.

- Noted: research direction is mine to choose; I asked wrongly. Next direction chosen from data:
  where mcp loses most against the reference solvers / leaves hard instances unsolved.
- Direction from data: final-campaign comparison (v10 vs best reference per instance). Classic 60:
  mcp at most ~2x behind (p_hat1000-2, p_hat500-3, p_hat700-3, C250.9). Structured out-of-sample:
  CliSAT COLOR 10-2500x faster on geometric-50-20-d4-75-60 (>300 vs 0.1 s), gordon_royle_25 (98 vs
  0.1), qwh-15-106-2_X2 (69 vs 0.6), aim-50-2-0-unsat-3, vc-exact_038, several gordon_royle, aim.
  Inspection: on geometric/gordon_royle_25/qwh the heuristic misses omega by 1-3 while the iterated
  greedy colouring has exactly omega classes: proof free, finding expensive.
- Idea (mine): root transversal CSP. If a colouring has best+1 classes, an improving clique takes
  one vertex per class; with SEVERAL distinct (best+1)-colourings all constraints hold at once
  (sudoku: cells, row-digit, column-digit, box-digit). CSP: open classes must keep candidates, AC
  over all open classes of all colourings, singletons forced, branch on smallest open class.
  Colourings: iterated greedy restarted from random orders, duplicates (same partition) dropped.
  --rootcsp R (R extra colourings; default off for now).
  Single colouring (= partite at root): geometric 7.9 -> 1.9 s, gordon_royle_25 94 s (weak).
  4 colourings: gordon_royle_25 solved by propagation alone (1 node, 81 forced): 28 -> 1.8 s.
- Bug found by UBSan on the way: est_done(est, nodes - estk[nest-1].node0) evaluated estk[-1]
  when est == 0 (value unused, harmless in v12, fixed).
- Tests: generator mode 3 (k-partite, optional planted transversal clique), MULTI=1 harness,
  --heur-drop (test option: incumbent one below the heuristic). 600 MULTI graphs 0 failures (CSP
  triggers on ~90 % of them). Campaign v12 vs --rootcsp 4 on union of calib/dev/oos lists (193).
- Campaign v12 vs --rootcsp 4 (union 193, 300 s): triggered on 74; solved 163 / 162, sum 11782 /
  11623 s. Wins: all gordon_royle (gordon_royle_23 51 -> 1.7 s, _25 28 -> 1.8), geometric 7.9 ->
  3, rand-2-30/-40-8, vc-exact_156 2-4x. Losses: aim-50-2-0-unsat-1/-4 (1.4 -> 8.8, 2.2 -> 10 s:
  proving "no transversal" slower), rand-2-40-19-443-230-09 lost (276 s -> timeout), rand-2-40-16
  32 -> 43 s (one colouring only: my CSP lacks the failed-vertex tests of partite).
- Changes (p14): one colouring -> the partite subtree (failed-vertex tests); the CSP is a racing
  probe (opt_race s, estimator stack in the CSP branching, prediction / pscale) competing with the
  other configurations; if it wins it is rerun with the full limit. Cost on easy cases <= 3 s.
  Campaign p14 vs v12 (union) + harness (800 MULTI + 800 standard).
- p14 campaign (13:29, union 193, 300 s): v12 163 / 11788 s, p14 163 / 11661 s; harness 1600 graphs
  0 failures. Only regressions: aim-50-2-0-unsat-1/-4 (1.4 -> 4.4, 2.2 -> 5.2 s: the 3 s CSP probe).
  Wins on 25 structured instances (2-30x, gordon_royle_23 51 -> 1.6 s). Note: the 73 instances
  >= 10 s total 11317 vs 11285 s: the gain is mostly on mid-range instances; the hardest unchanged.
- Adopted: v13 = v12 + root CSP (--rootcsp 4 default), frozen bench/mcp-v13. Harness with the new
  default: 1600 graphs (MULTI, standard, dense), 0 failures.
- Next direction (mine, from data): of the instances >= 10 s, 18 have colouring = best+1, mostly
  rand-2-* (random binary CSPs as clique problems; usually only the variable partition is found, so
  the root CSP is the partite search = a CSP solver). Partite branches on the smallest class (dom,
  no memory). Implemented --pwdeg: dom/wdeg branching (Boussemart, Hemery, Lecoutre, Sais, ECAI
  2004 -- known CSP heuristic, own implementation): wipeout counts per class identity (id array
  follows the classes through compaction), branch on least size/(1+weight). Helps every partite
  subtree, not only the root CSP. Testing on rand-2-24..27.
- --pwdeg result: worse on all 4 (rand-2-26 114 -> 201 s, rand-2-27 242 -> timeout, rand-2-25
  48 -> 77, rand-2-24 25 -> 36 s). Kept as option, off. (With failed-vertex propagation the
  wipeout weights seem to mislead on small random CSPs.)
- Reference gap on this family: sor 3-4 s vs mcp 14-22 s on rand-2-23/24 (several have omega <
  #variables: unsatisfiable, exhaustive proof). Profiling fixed configurations next.
- Profiling rand-2-24-24-276-139-2 (omega 24 = #variables, satisfiable; colouring bound 24, so all
  time is FINDING): every fixed configuration 15-21 s (root CSP 16 s; normal search 17-21 s; failed-
  vertex variants 14-16 s). Racing adds ~9 s.
- --pval: value ordering in partite subtrees, most support first (support = sum over the other
  classes of |K_d & N(v)|; the estimator feature, now computed once and reused). rand-2-24:
  15.5 -> 3.1 s (196k -> 22.5k nodes) = sor's 3.2 s. Campaign p15 vs v13 (union) + harness.
- p15 campaign (14:12, union 193): v13 163 / 11661 s, --pval 163 / 11356 s; >= 10 s: 11278 ->
  10976 s. Satisfiable rand-2 (omega = #variables): rand-2-23-..-8 16.4 -> 2.4, rand-2-24-..-2 25.5
  -> 3.1, rand-2-27-..-2 273 -> 25 s; one loss rand-2-40-25-180-050-92 20 -> 50 s (also
  satisfiable); unsatisfiable ones unchanged (order irrelevant in exhaustive proofs). Harness 1200
  graphs 0 failures. Adopted: v14 = v13 + --pval (frozen bench/mcp-v14); harness with new default
  1000 graphs.
- Gap analysis v14 vs references: none unsolved by v14 but solved by a reference; largest gaps
  aim-50-2-0-unsat-3 (13.5 vs 0.1 s), vc-exact_038 (51 vs 1), qwh-15-106-2_X2 (27 vs 0.6),
  gordon_royle_38/7 (25/46 vs 0.7/2.6), aim-50-6-0-sat-*, evil-N184-myc23x8.
- Root CSP finder (--csp-gap G, default 4): colour count k with best+1 < k <= best+G: one probe
  asks for a k-clique (incumbent set to k-1 meanwhile, as in k mode). Found: optimal. Proved none:
  bound k-1; if = best+1 the gap-1 CSP follows. And: colourings with exactly best+1 classes are now
  also sought by restarts when the working order's greedy colouring has more classes.
  qwh-15 27 -> 3.7 s (225-clique found in 1.1 s, 117 nodes); gordon_royle_7 46 -> 2.3 s;
  gordon_royle_38 25 -> 2.7 s; aim-50-2-0-unsat-3 13.5 -> 1.65 s.
- Fixed on the way: a sed for the v14 default had also rewritten the --pwdeg-off line (it set
  opt_pval = 1 too; no run used --pval-off before --pwdeg-off).
  Campaign p16 vs v14 (union) + harness (1500 graphs).
- p16 campaign (14:35, union 193): v14 163 / 11361 s, p16 165 / 10674 s (>= 10 s: 10983 -> 10293).
  Newly solved: aim-100-1-6-sat-1 (timeout -> 3.1 s), qcp-10-67-12_X2 (timeout -> 2.6 s); further
  gordon_royle_7/38/10/33, qwh-15, aim-50-2-0-unsat-3 (2-20x). Small losses ehi-* (+1-2.5 s, finder
  probe) and rand-2-40-180-84-090-24 8 -> 13 s.
- BUT harness: 45 failures (all --race 0 with --heur-drop): answer omega-1 with 0 nodes. Cause: the
  finder reduces the working graph for its larger target (here 10: all vertices deleted); the
  non-racing path then reduced that graph again instead of rebuilding it -> "no 8-clique". Racing
  rebuilds the graph per probe, so the campaign (racing on, all sizes = v14) is unaffected; v13/v14
  could not trigger it (the gap-1 CSP reduces for the same target as the search). Fixed: rebuild
  before the non-racing search. All 45 cases pass; harness 2000 graphs 0 failures.
  The --heur-drop test option added today is what exposed it.
- Adopted: v15 = v14 + root CSP finder + colourings from restarts (frozen bench/mcp-v15).
- Remaining gaps after v15: aim-50-6-0-sat-* (satisfiable SAT encodings: omega = colour count,
  heuristic 8-14 below, outside the finder's gap 4): --csp-gap 16 gives aim-50-6-0-sat-4 32.5 ->
  4.5 s, -sat-2 25 -> 4.7 s (clique found by the CSP at once). A failing finder is often cheap
  (vc-exact_038: "none" in 9 ms via preprocessing). Rule now: gap <= max(4, 5 % of best) (excludes
  p_hat/random families where colouring >> omega). aim-50-6-0-sat-1 (colour 291, omega 290 =
  partition bound) needs a slack CSP -- not done. vc-exact_038 and evil-N184-myc23x8 are different
  (search-bound): open. Campaign p17 vs v15.
- p17 campaign (14:58): v15 165 / 10673 s, p17 165 / 10627 s; only changes aim-50-6-0-sat-2 25 ->
  4.7, -sat-4 32.5 -> 4.4 s; harness 1200 graphs 0 failures. Adopted v16 = v15 + relative finder
  gap (frozen bench/mcp-v16).
- Day summary (union of 193 hard instances, 300 s, same-campaign pairs): v11-equivalent v12 163 /
  11788 s -> v16 165 / 10627 s; v12 -> v13 root CSP, v14 value order, v15 finder + colouring
  restarts, v16 relative gap.
- vc-exact_038 (51 s vs CliSAT DEG 1 s; omega found at once, all proof): fixed configurations all
  ~43 s (partite never triggers; 7.2k nodes/s). Complement view (vc instances = complements of
  sparse graphs): 12 vertices of complement degree 1, 143 dominated. Implemented --rdom (dominance
  in preprocessing: u, v non-adjacent, N(u) <= N(v) -> delete u; textbook MIS reduction, own
  code): 786 -> 634 vertices, but the search got SLOWER (43 s -> timeout 120 s, 46 root branches
  instead of 44): B&B is not monotone under vertex deletion (orders/colourings change). Rejected,
  option off. Other vc-exact (043, 093) and evil-N184: no dominated vertices at all.
- evil-N184-p98-myc23x8 (52 s vs 2.4 s): density 0.8952 just below the partition bound's 0.9
  threshold. Made it an option (--pbound-dens D): at 0.85 or 0.8 the bound gives omega <= 16 in
  < 1 ms -> 51 s -> 0.31 s. Campaign --pbound-dens 0.8 vs v16 (cost on other graphs?).
- p18 campaign (15:30): v16 165 / 10626 s, --pbound-dens 0.8 165 / 10571 s; evil-N138-p98-myc23x6
  5.6 -> 0.2 s, evil-N184 51 -> 0.3 s; partition-bound cost > 0.05 s on 10 instances, 2 s budget
  spent only on three rand-2-40-180-84 (timeouts anyway). Harness 1000 graphs 0 failures.
  Adopted v17 = v16 + partition bound from density 0.8 (frozen bench/mcp-v17).
- Start-up waste in racing: vc-exact_043 probe 1 had 65 % explored at 3 s (predicted total 4.6 s)
  but was stopped to probe the rest (total 10.2 s); rand-2-23-..-0: root CSP 41 % done, predicted
  3.6 s, then three more probes (total 16 s). New rule: at its deadline a probe continues at once
  if its predicted remaining time <= the cost of the probes still to come (soft_budget) and it is
  predicted best so far; the root CSP probe likewise (budget = all racing probes). vc-exact_043
  10.2 -> 7.2 s, _093 9.7 -> 6.7, rand-2-23-..-0 16.2 -> 7.6 s. Campaign p19 vs v17.
- p19 campaign (15:48): v17 165 / 10570 s, p19 165 / 10530 s; 6 wins (vc-exact_043/093 -30 %,
  rand-2-23-..-0/-6, rand-2-40-11-..-00 ~2x, rand-2-40-16 33 -> 25 s), 1 loss (aim-50-2-0-unsat-4
  5.2 -> 10.2 s: the CSP continued, prediction too optimistic). Harness 1000 graphs 0 failures.
  Adopted v18 = v17 + early continuation of nearly finished probes (frozen bench/mcp-v18).
- s3m25x30 (evil-big, the last one unsolved; partition bound 120 tight, heuristic 118, a random CSP
  at its threshold but with a PLANTED solution): new --plsearch T: after the partition bound,
  if every part is exact (<= 64 vertices) and ub > best: enumerate all maximum cliques of every
  part, precompute their common neighbourhoods, tabu min-conflicts search choosing one maximum
  clique per part (conflict = part pair not completely joined); zero conflicts = clique of size ub,
  optimal by the bound. s3m25x30: 27 parts, 36247 maximum cliques, 35691 moves, 120-clique found in
  8.2 s (total 10 s, verified). Unsolved by every solver in 30 min before. Default 20 s.
  Campaign p20 vs v18: evil-big 1800 s (10 + 10 jobs) and union 300 s (14 + 14 jobs).

## 2026-10-22 — Prompt 77

> Some additions. I checked, and most probably there are vc-exact instances from BHOSLIB. Namely 92
> should be frb30-15-5, 111 frb30-15-4, and 156 frb30-15-3

- Checked all vc-exact instances in the lists: frb sizes are N*K (450, 595, 760, 945, 1150, 1272,
  1400, 1534); only 092/111/156 have n = 450 (156: omega 30 = frb30). Excluded from every list
  (bench/excluded.txt; estbias, calib_all, calib_oos, union_hard, oos, oos_hard). Influence on past
  decisions: none on tuning (not in tune/dev lists); in the pscale bias fit vc-exact_156 finished
  within the probe (no prediction) and did not enter the medians; it appears in the out-of-sample
  and union results (e.g. root CSP win 7.4 -> 2.0 s) -- to be dropped from all report tables.
  The running p20 campaign still includes 156 (list read at start); analysis filters it.
- Note for the user: the rand-2-30-15-* instances (30 variables, domain 15) come from the same
  random-CSP model family (model RB) as frb30-15, but are not BHOSLIB files; kept unless told.

## 2026-10-22 — Prompt 78

> As you saw, BHISLIB has two flaws. 0 gap between the clique and coloring, and no reordering which
> means the simplest sequential coloring will find the optimum. Are the random-CSP files have the
> same flaw?

- Yes. All 75 rand-2-* files: vertices stored variable by variable (contiguous independent blocks),
  sequential greedy colouring in INPUT order gives exactly #variables colours, gap to omega 0
  (satisfiable) or 1 (unsatisfiable) on every instance with known omega.
- Same check on the other families (greedy in input order vs omega, union list): gap <= 1 for aim
  28/28, gordon_royle 21/21, ehi 11/11, composed 10/11, qcp 3/3, qwh 1/1, geometric 2/2; NOT for
  vc-exact 0/37, evil 0/7. => today's root CSP / value order / finder gains are concentrated on
  families with this built-in weakness; the gains on unflawed families today: partition-bound
  density threshold + partition local search (evil), racing early continuation (vc-exact).
- Does mcp depend on the input order? Randomly permuted files (vertices and edges shuffled), v18:
  rand-2-24-..-2 3.1 -> 4.4 s, qwh-15 3.7 -> 3.7 s, aim-50-6-0-sat-4 4.4 -> 4.5 s, but
  gordon_royle_25 1.8 s -> TIMEOUT 90 s: iterated greedy finds 85 colours instead of 81 (its start,
  the degeneracy order, breaks ties by vertex index, so the file's layout leaks in); gap 5 -> no
  root CSP. So mcp partly profited from flaw 2 as well.
- Consequences (my decision): (1) benchmark protocol: the structured CSP/SAT families are evaluated
  on randomly permuted copies (fixed seeds), as the original files leak the solution structure;
  (2) make the colouring stage robust to vertex order (it should find the 81-colouring of a
  permuted sudoku itself -- the CSP's random restarts already do, in 27 tries).
- p20 campaign: evil-big (1800 s) v18 19 / 1840 s, p20 20 / 50 s (s3m25x30 1800 -> 10 s); union
  (192 after exclusion) 164 / 10529 vs 164 / 10535 s, local search never triggered there; the
  two differences are racing noise (vc-exact_083: 45.8 % done = 3.5 s remaining vs 3 s budget, at
  the rule's threshold). Harness 1000 graphs 0 failures. Adopted v19 = v18 + --plsearch 20
  (frozen bench/mcp-v19). evil-big now 20/20, all in 50 s total.

## 2026-10-22 — Prompt 79

> I think I should strictly stick to my wording. BHOSLIB excluded because of those two properties
> together. Here is an explanation: a simple coloring and a strong heuristical clique search would
> solve these problems in very sort time undependent of size, etc. If the clique size is one less
> (as in the unsatisfiable CSP instances), that is not the case, and the maximum clique search is
> still can be a hard problem. So we should drop all such, and keep others basically. What do you
> think?

- Agreed. Rule per instance: exclude iff the sequential greedy colouring in INPUT order uses
  exactly omega colours (both properties at once: zero gap and the file order giving it). Gap-1
  instances (unsatisfiable CSPs etc.) stay. Helper bench/tools/inputgreedy.cpp (screening only, not
  part of mcp). 439 instances in all lists: 97 excluded so far (aim 19, composed 3, geometric 21,
  gordon_royle 21, hamming10 1, qcp 3, qwh 4, rand-2 25); 144 with unknown omega being solved
  (v18, 60 s) to decide.
- Screening finished (omega of 144 unknown instances by v18, 60 s): 439 instances; excluded 145
  (122 with known omega = input-order greedy colours: aim 26, composed 3, geometric 23, gordon_royle
  30, hamming10-2, qcp 4, qwh 6, rand-2 29; + the remaining 23 sudokus: valid puzzles have a
  solution, omega = 81 = colours) + the 3 frb (prompt 77) => bench/excluded.txt. 78 undecided
  (input-order colouring k, no k-clique found in 60 s: rand-2-50, aim-100, qcp/qwh-20/25, ehi,
  vc-exact, ...) are KEPT: exclusion only when the triviality is established.
  Lists filtered: union_hard 192 -> 134, oos_hard 122 -> 75, oos 356 -> 215, dev_struct 52 -> 42,
  calib_all 44 -> 27, tune 18 -> 17, all60 60 -> 59, estbias 39 -> 19, devtune, info_clique.
- Note: today's version comparisons (v12..v19) were measured on the unfiltered union; they must be
  re-evaluated on the filtered lists (the CSP-family gains largely fall away; evil, vc-exact and
  unsatisfiable CSP gains stay). Next: re-run v11 vs v19 on the filtered union (one campaign), then
  order-robust colouring (permuted-sudoku finding), then the report.

## 2026-10-22 — Prompt 80

> proceed with TODO.md!

- Plan (my decision, from TODO.md): (1) campaign R: v11 vs v19 on the filtered union (134, 300 s,
  24 + 24 jobs) -- the honest measure of today's gains after the exclusion; (2) meanwhile, order-
  robust colouring (TODO 1d); (3) then the remaining gaps.
- Campaign R (filtered union, 134 instances, 300 s, v11 vs v19 concurrently, 24 + 24 jobs):
  solved v11 106 / v19 108; total time (timeout = 300) 10127 vs 9630 s; geometric mean ratio
  v19/v11 0.86 on the 127 instances >= 1 s (1 s floor). Gains: evil 58 -> 2 s, qcp +1 solved
  (qcp-10-67-12_X2 300 -> 2.5 s), rand-2 unsat 2-4x and +1 solved, aim-50-2-0-unsat-3 13.8 -> 1.6 s,
  p_hat 68 -> 58 s; vc-exact roughly equal. Losses: start-up overhead on 2-10 s instances
  (ehi +1-3 s each, aim-50-2-0-unsat-4 2.3 -> 10.2 s). So after the exclusion, today's net
  gain on the hard union is modest (~5 % total time, 14 % geometric) and concentrated on a few
  families; the large CSP gains measured before were mostly on the now-excluded trivial instances.
- BUG found by R: v18/p20/v19 "CRASH" on vc-exact_039 and 169 (since campaign Q, overlooked) =
  not a crash but an overrun of -t: the runner kills at t+120 s.  tick() reads the clock every
  chkmask+1 nodes, chkmask started at 255 and only halved after a slow check; partite nodes over
  2595 classes (root CSP finder, gap 49 <= 5 % of 2546) take ~0.1-1 s, so the first check came
  minutes late.  Fix: chkmask starts at 0, drops to 0 after any check > 10 ms apart, grows by
  doubling.  Now vc-exact_039 stops at 100.02 s with -t 100.
- Order robustness (TODO 1d): new colouring-improvement stage (--tabucol T, default 2 s): when
  best+1 < colours <= best + max(G, 10 % best), iterated greedy from random start orders (half the
  budget), then TabuCol (Hertz-de Werra tabu k-colouring, own code in order.cpp), aiming at best+1
  colours (root CSP). Permuted gordon_royle_25: 87 -> 81 colours by restarts in 6 tries (0.2 s);
  TabuCol alone only 87 -> 85 in 2 s; then root CSP: optimal 81 in 1.7 s (v19: TIMEOUT).
  Harness (debug build) 600 graphs incl. 3 new configs: 0 failures.
- Benchmark protocol addition: bench/perm/ = permuted copies (bench/tools/permute.py, seed 1) of the
  142 excluded structured instances, list bench/perm_excl.txt: measures order dependence.
- Campaign p21 started (bench/run_p21.sh): harness, then v19 vs p21 on perm_excl (120 s) and on the
  filtered union (300 s), 4 x 12 jobs.
- p21 campaign (harness 500 graphs: 0 failures).  Permuted excluded instances (142, 120 s): v19 109
  solved / 4746 s, p21 131 / 2002 s (gordon_royle 28 -> 49 of 50; geometric mean 0.43).  Filtered
  union (134, 300 s): 108 -> 109 solved (ehi-90-315-40 300 -> 9.4 s: restarts 317 -> 315 colours),
  9623 -> 9346 s, geometric 0.987; cost up to 2 s where the stage finds nothing (keller5, MANN_a45,
  ehi, composed).  Of 90 runs entering the stage, the restarts lowered the count in ~46, TabuCol
  alone rarely (aim-100-6-0-sat 572 -> 562-566, ehi 316 -> 315, vc-exact_094 2126 -> 2123).
  Only regression: p1_aim-100-3-4-sat-1 6.8 s -> TIMEOUT -- not the new stage: v19's finder probe
  overran its 3 s by the late clock check and found the clique at 3.5 s; now it stops at 3.0 s.
  The two vc-exact "CRASH"es are now honest TIMEOUTs.  Adopted v20 = v19 + --tabucol 2 + tick fix
  (frozen bench/mcp-v20).
- v21 = v20 + the root CSP's gap-1 colouring search is skipped when the improvement stage already
  failed to reach that colour count (4 instances on the union+perm logs: composed-25-01-25-6, ehi x3;
  ehi-85-297-00 8.9 -> 7.8 s, ehi-90-315-40 9.4 -> 8.4 s).  Harness 600 graphs: 0 failures.  Frozen
  bench/mcp-v21 (no separate campaign: the change only removes a search that found nothing).
- Remaining gaps vs references (cross-campaign, rough): mid-size vc-exact 5-12 s vs ~1-2 s (start-up),
  vc-exact_038 52 vs 1 s, rand-2-24 unsat 25 vs 8-12 s, p_hat1000-2 39 vs 18 s.  25 union instances
  unsolved by every solver (8 vc-exact, 7 qcp, 2 qwh, 4 aim-100, rand-2-40-180/50, geometric).
- Idea tested and REJECTED (offline Python prototype, scratchpad): MIS kernelization on the sparse
  complement of the dense vc-exact graphs (PACE 2019 VC instances; complement avg degree 3.6-10):
  degree-0/1/2 (fold) + domination removes 0-3 vertices, 1 component; LP (bipartite double cover
  matching) is all-half (perfect matching): no crown reduction, LP bound n/2 (1490) far above the
  colouring bound (1060).  These are hard VC kernels already; nothing to gain from reductions.
- Next: Lovasz theta experiment (TODO 3, SDP solver approved): theta vs omega / colour bound on small
  unsolved instances (vc-exact_016 n=153: clique 25, colours 34; vc-exact_040 n=210: 65 vs 75).
- Theta experiment (TODO 3): cvxpy does not build on Alpine/musl (no wheels); SCS 3.3.1 + numpy +
  scipy install fine (venv .venv-theta, not in git).  Own formulation in SCS cone form:
  tools/theta/theta.py (offline, separate from mcp).  Validated: C5 sqrt 5 = 2.2361, MANN_a27
  132.763 (published value; 537 s).  First results:
    vc-exact_016 (n=153; unsolved by every solver in 300 s; clique 25, colours 34): theta = 25.0000
      -> optimality PROVED in 1.1 s;
    vc-exact_040 (n=210; clique 65, colours 75): theta = 69.38 -> omega <= 69.
  Running theta on all 60 union instances with n <= 450 (bench/run_theta.sh) to judge whether a
  root theta bound belongs in mcp (would mean linking SCS like nauty: ext/, documented, separate).
- Theta on the 60 union instances with n <= 450 (bench/results/theta-union.txt, 1-975 s each):
  proves optimality only on vc-exact_016 (25.000; otherwise unsolved), gen400_p0.9_55 (55.000) and
  matr-del-8 (30.000) -- the latter two mcp solves in < 4 s anyway.  Elsewhere far tighter than the
  colouring bound (vc-exact ~65-70 vs 77-84 colours, brock400 39.7 vs 79) but never omega; rand-2
  40.000 = colour bound.  SCS time usually exceeds mcp's whole solve.  vc-exact_016: TabuCol cannot
  go below 33 colours in 20 s (so no cheap combinatorial certificate).
  DECISION: theta NOT integrated into mcp (one decided instance of 134 does not justify linking SCS +
  OpenBLAS into the solver; the n >= 1000 instances, where it might matter, are where SCS is slowest).
  The offline tool + table go into the report as a bound comparison.
- The unsolved frontier is mostly CSP microstructure (qcp/qwh quasigroup completion, aim, rand-2).
  qwh are satisfiable by construction (omega = 400 for qwh-20-166-0; mcp reached 394).  The root
  CSP finder given all the time (--race 0 --order col) finds it in 5.9 s, but in racing mode it
  got a 3 s probe; qcp-15-120-05 found at 188 s; order-20/25 qcp/qwh not in 200 s.
- Heavy-tailed CSP search -> randomisation + restarts (Gomes et al.): finder runs of 50 * luby(i)
  partite nodes (--prestart), first run deterministic, then random ties in the smallest-class
  choice and support perturbed by <= 25 %; a run ending below its cutoff is complete ("none").
  qcp-15-120-05: 188 -> 3.0 s; qwh-20-166-0 5.9 -> 8.2 s; order 20/25 still not found.
  Rejected variants: dom/wdeg with weights kept across runs (qcp-15 3 -> 50 s, qwh-20 8 -> 21 s);
  lighter propagation --pflmode 1 / --pfl 0 (faster nodes, not better).  The clique encoding sees
  only binary constraints (no all-different reasoning): order 20/25 quasigroups stay out of reach.
- Finder budget: in campaign T every one of the 17 instances whose 3 s finder probe ended
  unfinished timed out anyway -> finder probe now max(--race, 10 % of the time limit), 30 s without
  a limit (--finder-share 0.1).  With racing at 300 s: qwh-20-166-0 OPTIMUM 14.0 s, qcp-15-120-05
  7.7 s (both TIMEOUT before).  Campaign p22 (bench/run_p22.sh) vs v21 started.
- p22 campaign (harness 600 graphs: 0 failures).  Filtered union (300 s): v21 109 / 9345 s ->
  p22 111 / 8774 s, geometric 0.948 (qcp-15-120-05 300 -> 7.7 s, qwh-20-166-0 300 -> 14.0 s; two of
  the 25 instances no solver had solved); no loss beyond noise (<= 2 %).  Permuted excluded (120 s):
  131 -> 132 (p1_aim-100-3-4-sat-1 120 -> 8.8 s: the v20 regression recovered by the finder budget).
  Adopted v22 = v21 + finder restarts (--prestart 50) + finder budget (--finder-share 0.1); frozen
  bench/mcp-v22.
- Gap analysis: vc-exact_038 is an order effect (CliSAT o1 1.0 s / 5374 nodes, CliSAT o2 TIMEOUT,
  sor and IncMC2 TIMEOUT 600 s, MoMC 13 s) -> not chased.  Mid-size vc-exact (5-9 s vs ~1 s):
  racing probes the non-preferred order first (3 s wasted) though the auto order rule chose
  degeneracy and that probe finishes in ~2 s.  The preferred configuration is last by design (it
  may continue without a restart).  Test --race-rev (preferred first): vc-exact_083 8.7 -> 5.7 s.
  Campaign p23 (bench/run_p23.sh, one binary, base vs --race-rev, union 300 s) started.
- p23 campaign (one binary, union 300 s): base 111 / 8785 s, --race-rev 111 / 8728 s; geometric
  0.74 (about 30 vc-exact 4 -> 1 s, matr-del-8 3.7 -> 0.7 s) but the instances of 10-30 s lose
  3-6 s to the restart of the preferred configuration (ehi 8 -> 14 s, aim-50-2-0-unsat-1 4 -> 10 s,
  monoton-8, brock400_4, rand-2-24 +3 s).  REJECTED (goal = hard instances: equal total, worse in
  the 10-30 s range, gains only below 5 s); option kept, default off.
- CORRECTION (my error): the claims above that vc-exact_016, qcp-15-120-05, qwh-20-166-0 (and the
  "25 instances") were "unsolved by every solver" are WRONG as stated: my filter counted an instance
  as unsolved by all when no reference result solved it -- including the 42 union instances on which
  no reference solver was ever run (references exist only for all60 / oos_hard / evil-big).  Correct
  wording so far: unsolved by mcp (and by the references where they were run).  Fix: the references
  (sor, MoMC, IncMC2, CliSAT o1/o2) run now on those 42 (bench/union_noref.txt, 300 s, solvability
  only; bench/run_union_ref.sh).
- The reference run on union_noref was STOPPED by Claude Code (system critically low on memory:
  ~806 of 1007 GB used, not by our processes -- nothing of ours is left running).  Partial logs
  remain (run_ref.py is resumable; CliSAT reruns from scratch).  Not restarted: waiting for the user.

## 2026-10-22 — Prompt 81

> It would be nice to update the technical report with the present times you already have. And the
> memory is mostly free now, you can go on!

- Restart the reference run on union_noref (resumable part) ; meanwhile update doc/mcp-report.tex
  with the measurements of this session (v12..v22 on the filtered lists, exclusion rule, permuted
  copies, theta table, negative results), marked as same-campaign comparisons.
- User (mid-turn): "By the way, it is you who eating up the memory!" -- CORRECT, and my earlier
  statement ("not by our processes") was wrong: when I checked, the reaper had already killed them.
  The restarted reference run filled the machine again (1004 of 1007 GB): sor.out processes (via the
  glibc-root2 wrapper) held 35-110 GB each on the large union instances (~10 at once).  All reference
  processes killed (memory back to ~240 GB used and falling).  Restart WITHOUT sor, with a 24 GB
  ulimit -v per process (MoMC, IncMC2 16 jobs; CliSAT o1/o2 7 + 7); sor held back for the user.
  Lesson for the process paper: check memory per process before scaling a campaign; the 48-process
  rule limited cores, not memory.
- Report updated (doc/mcp-report.tex): new Section "Fourth phase: hard instances only (v11--v22)"
  (protocol; benchmark revision with the exclusion rule and permuted copies; racing estimator and
  the withdrawn load diagnosis; root CSP + finder + restarts; partition bound/local search, evil-big
  20/20; early continuation and --race-rev; order robustness; the time-limit bug; theta experiment;
  rejected ideas; result; the reference-coverage correction), abstract paragraph, chronology item,
  10 bibliography entries.  Tables generated by bench/mktex_phase4.py (same-campaign pairs only,
  filtered lists): phase4_steps / _family / _perm / _theta.  Earlier sections' tables kept as the
  historical record (stated in the text: they predate the exclusion).  No LaTeX here: checked
  braces/environments/citations mechanically; the user compiles.

## 2026-10-22 — Prompt 82

> I think you can safely run sor with less instances and memory cap. It takes a bit more time, but it
> is doable.

- sor on union_noref: 5 concurrent jobs, ulimit -v 150 GB per process (worst case 750 GB; the
  running MoMC/IncMC2/CliSAT use < 1 GB each); bench/run_union_sor.sh.  A run hitting the cap
  counts as memory-out.  Memory watch (alert above 700 GB) stays on.
- References on union_noref (42 instances, 300 s, memory-capped): CliSAT COLOR (o2) 25 solved,
  v22 19, MoMC 18, IncMC2 16, CliSAT DEG (o1) 4.  (sor still running.)
  v22 better: ehi (5-8 s vs CliSAT 3-23 s, MoMC/IncMC2 129-280 s), evil (< 1 s vs 14-113 s / TO),
  qcp-15-120-05 (7.7 vs 36 s), qwh-20-166-0 (14 s vs MoMC 108 s, CliSAT TO), aim-100-2-0-unsat-3
  (3.5 vs 47 s).  Others solve what v22 does not (or far faster): aim-100-1-6-unsat-4 (CliSAT 0.4 s),
  composed-25-01-25-6 (0.1 vs 270 s), geometric-50-20-d4-75-52 (4.7 s), qcp-15-120-13 (10 s),
  vc-exact_033 (14.5 s), _040 (149-293 s), _142 (74 s), _172 (217 s), rand-2-40-* (0.7-14 vs 9-261 s).
  Unsolved by all four: vc-exact_016 (proved only by theta), _039, _094, _169, aim-100-6-0-sat-1/2/3,
  qcp/qwh order 20/25, rand-2-40-180, rand-2-50.
  => The earlier "frontier" was partly mcp's own weakness.  Next development targets from these
  gaps (largest first): composed-25-01-25-6, aim-100-1-6-unsat-4, qcp-15-120-13, geometric-50-52,
  vc-exact_033/142, rand-2-40-19/-16.
- sor on union_noref (5 jobs, 150 GB cap): 11 of 42 solved (rand-2-25/26/40-11/40-16/40-19, composed-
  25-01-25-6 0.12 s, ehi x4, qcp-10-67-12 61 s); 29 TIMEOUT; vc-exact_039 and _094 hit the 150 GB cap
  (std::bad_alloc) = memory-out.  Peak machine use stayed far below the watch threshold.
- CliSAT paper read by a subagent (PDF only): per-node scheme, filters, '#steps' = recursive calls,
  COLOR-SORT initial order = SEQUENTIAL MAXIMUM independent sets (each by its clique solver on the
  complement, 0.05 s), vertices by degree inside a class; mu caps (Russian-doll style).  Its Table 2:
  comp family easy even without its new filters -> the base machinery/order decides.
- TEST (new test option --map FILE: colour order read from a file): composed-25-01-25-6 with the
  sequential-maximum-independent-set order (computed by mcp on the complements; k = 36 classes:
  31 of size 9-12, then 8 5 3 2 1): v22 machinery solves it in 35 NODES (2.6 s, mostly start-up)
  vs 81M nodes / 270 s; without partite subtrees still timeout.  Greedy (min-degree) sequential
  independent sets: k = 36 too but TIMEOUT -> the classes must be MAXIMUM independent sets.
  Next: an own "--order mis" stage: sequential maximum independent sets via a small exact clique
  search on the complement with a node/time budget, as a racing candidate order.

## 2026-10-22 — Prompt 83

> you can run the remaining two problems by sor one by one maybe?

- sor on vc-exact_039 and _094 (memory-out at 150 GB): one at a time, ulimit -v 700 GB
  (bench/run_sor_big2.sh; the capped logs kept in bench/logs/ref-sor-capped150/); memory watch at
  850 GB.
- Meanwhile: own sequential-maximum-independent-set order implemented (order.cpp mis_order: small
  colouring B&B on the complement, node limit per class) as test option --order-mis T.
- --order-mis first results (own mis_order; 0.002-0.04 s, all classes exact): composed-25-01-25-6
  fixed config (--race 0 --order col) 37 nodes / 2.6 s; with racing 8.7 s (probes before the
  winning one); rand-2-40-16 25.9 -> 19.6 s; aim-100-1-6-unsat-4 still TIMEOUT (164 classes; the
  Python/mcp-computed order with 168 classes gave 98 nodes): which maximum sets are chosen matters
  -> fragile; judged by a campaign, not by single instances.  Campaign p24 (bench/run_p24.sh: one
  binary, base vs --order-mis 2, union 300 s + permuted 120 s, harness first) started.
- sor single runs (700 GB cap): vc-exact_039 and _094 both TIMEOUT at 300 s (no memory-out at this
  cap; peak stayed below the 850 GB watch).  sor on union_noref final: 11 solved, 31 TIMEOUT.
- p24 campaign (one binary, harness 600 graphs 0 failures): --order-mis 2 REPLACING the colour order:
  union 111 / 8775 s -> 108 / 10027 s (composed 289 -> 28 s, vc-exact +2 solved: _033 300 -> 166 s,
  aim-50-2-0-unsat-4 11 -> 1.9 s, rand-2-40-19 260 -> 157 s; but ehi 4 lost, 64 -> 1551 s, monoton-8
  28 s -> TO); permuted 132 / 1901 s -> 138 / 1204 s (rand-2, geometric, sudoku gain; aim-sat lose).
  Mixed -> not as a replacement; gains and losses on different instances = a racing question.
- --race-mis T: the sequential-independent-set order as a third racing order (own probe, partite as
  configured, probed first; root CSP/finder keep the iterated-greedy colourings).  Single tests
  (300 s): composed-25 2.6 s, vc-exact_033 178 s (TIMEOUT before; race winner = indep-sets),
  ehi-90-315-40 11.9 s (8.3), monoton-8 30.9 s (27.8).  Campaign p25 (bench/run_p25.sh) started.

## 2026-10-22 — Prompt 84

> While you are baking.. Can you add a simple table somwhere at the end, where you compare all
> solvers? Something like groupping the problems, how many solved, how many first place or similar?
> If yes, please keep this table updateed in the future (the technical report so long, that keeping
> track becomes difficult.. :-)

- New report Section "Summary: all solvers on all instances" (before the appendix) with
  doc/tables/summary.tex from bench/mktex_summary.py: 196 instances (in-sample 59 + filtered union
  134 - overlap 17 + evil-big 20), 6 groups, per solver solved within 300 s / first places (ties
  within 10 % or 0.1 s shared), "solved by none" column.  mcp column = current version (MCP line at
  the top of the script); v22 run on the 62 instances outside the union (bench/summary_extra.txt,
  label S_v22_extra) in progress.  Standing rule saved in memory: regenerate after every adoption.
- Summary table filled (S_v22_extra done, 62 runs, 0 wrong): over 196 instances solved within 300 s /
  first places: mcp v22 158 / 54, CliSAT DEG 93 / 58, CliSAT COLOR 140 / 53, MoMC 134 / 39, IncMC2
  129 / 9, sor 76 / 6; 31 solved by none.  mcp leads on DIMACS-classic solved (44 of 59), evil and
  evil-big (27/27); trails on vc-exact (37 vs 39-40, no first place: start-up overhead), composed/
  geometric (11 vs 12, no first place) and CSP/SAT (39 vs CliSAT COLOR 40).
- p25 campaign (one binary, harness 600 graphs 0 failures): --race-mis 2 vs base: union 111 / 8783 s
  -> 112 / 8534 s (composed-25 270 -> 2.6 s, vc-exact_033 TO -> 178 s, rand-2-24 26 -> 17 s, keller5
  7.7 -> 3.8, latin_square_10 4.7 -> 1.7; cost: +3 s probe on ~30 mid-size vc-exact (4 -> 7 s), geo
  1.10); permuted 132 / 1886 s -> 137 / 1328 s.  Adopted v23 = v22 + --race-mis 2 (default; frozen
  bench/mcp-v23); harness 300 graphs with the new default, 0 failures.  Summary table being
  regenerated with v23 (union = X_mis, extra = S_v23_extra).

## 2026-10-22 — Prompt 85

> OK, explain me where are you now in the project, and what is planed ahead to do yet!

- Status overview given (state v23, summary table, open gaps, plan: development targets, report,
  proper timing campaign, process paper).
- Summary table regenerated with v23 (union X_mis + S_v23_extra, 0 wrong): mcp v23 159 / 48 (v22:
  158 / 54) -- one more solved, six fewer first places (the extra 3 s probe on short instances);
  CliSAT DEG 93 / 60, COLOR 140 / 52, MoMC 134 / 39, IncMC2 129 / 9, sor 76 / 7 (first places shift
  with the mcp column).  Start-up cost is the next target besides the unsolved gaps.

## 2026-10-22 — Prompt 86

> we need to stop now, and continue tomorrow.

- Stopped. Nothing running. Resume point: TODO.md "Next" block (written now); state v23.

## 2026-10-23 — Prompt 87

> Morning. As for the todo list. 2: You already go around in lenghts pinpointing problems one by one.
> This must end at some point, as if you continue that can go on forever. Let's say you did that
> enough time already, and drop this item from your list. Agreed? You can proceed with the others!

- Agreed: per-instance gap hunting dropped (diminishing returns; the summary table records where mcp
  stands).  Remaining: (1) start-up cost, (3) summary/report upkeep, (4) report (v23 paragraph,
  self-evaluation chapter), (5) proper timing campaign when the user decides.
- info_clique.txt: 124 lines appended by the CliSAT binary (its own result log, written to its cwd)
  during yesterday's union reference runs; committed as before.

## 2026-10-23 — Prompt 88 (mid-turn)

> While you are doing this I prepared a low memory version of sor.out and placed in the same
> directory. It is virtually the same that crashed on some instances before, but instead of using
> more memory it exits gracefuly and writes this out. You can use that for wide testing, and the
> previous one for those where more memory needed!

- doc/literature/sor-lowmem.out; wrapper /workspace/ref/sor-lowmem (same glibc runtime); registered
  in bench/run_ref.py as solver 'sorlm' (ref_csv.py parses it like sor).  Smoke test on vc-exact_045
  runs.  Use: sorlm for wide runs (e.g. the proper timing campaign), sor (with memory caps, few jobs)
  where more memory is needed.
- Start-up cost (TODO 1).  v23 on vc-exact_045: heuristics 0.3 s, then two hopeless 3 s probes
  (predicted 1e8 / 5e4 s) before the probe that finishes in ~0.9 s.  Tried --race-pre T0 (short
  pre-round of all configurations, restart-based): 0.5 s too short (all slower), 1.2 s helps
  vc-exact_045 (7.2 -> 3.6 s) but costs 2-5 s elsewhere (same trade-off as --race-rev).  Root cause:
  probes RESTART.  New --race-fork: every configuration is a forked process, stopped/resumed by the
  controller (SIGSTOP/SIGCONT, one runs at a time, so timing stays sequential; children die with the
  parent, PR_SET_PDEATHSIG); round-robin slices 0.25 0.25 0.5 1 1 (x race/3) until each had --race s;
  early commit when the predicted best needs no more than the others' remaining probe time; the
  winner CONTINUES (no restart); a probe that finishes ends the race and prints the result.
  Single tests (300 s): vc-exact_045 7.2 -> 2.0 s, vc-exact_083 14.7 -> 8.7, ehi-90-315-40 12.0 ->
  10.0, composed-25 2.65 = 2.65, monoton-8 30.8 -> 32.4.  Harness 450 graphs with 4 fork configs
  (incl. --race 0.03: many pause/resume cycles), 0 failures, no stopped orphans.
  Campaign p26 (bench/run_p26.sh) started.
- Report: v23 subsection (sequential maximum independent sets; replacement vs racing order; the
  tie-breaking caveat), the reference-run results and the memory incident in the 'Reference solvers'
  paragraph, abstract updated to v23 + summary-table numbers, steps table + rows v22->v23 and the
  rejected --order-mis.  Mechanical checks (braces, environments, labels) pass; user compiles.
- Self-evaluation chapter: a subagent extracts the "information given to the AI" table data from
  the journal (all prompts: category, what was given, effect; user corrections; AI's own errors).
- Report: new Section "Self-evaluation of the process" (information given, the commissioner's 10
  corrections, errors found by the AI itself, what worked / did not, assessment of the result) and
  Appendix "Information given to the AI" (doc/tables/info_given.tex, 78 rows; source table
  bench/info_given.md extracted from the journal by a helper agent, spot-checked against the journal).
  Main weakness named in it: confident explanations reported before the confirming data was read.

## 2026-10-23 — Prompt 89

> Am I understanding it right, that you finished -- for now -- the developement of the program, and
> waiting for test results to put them into the tech report?

- Answer: almost. One development step is still under test (p26, --race-fork, the start-up-cost item);
  adopt or reject it, then update summary table + report. After that no further development item is
  planned; the remaining open item is the proper timing campaign (user's decision when).

## 2026-10-23 — Prompt 90

> OK, well wait for that. Till then I have one proposition. You named the last work as phase 3 and
> phase 4. But I honestly think it is just one phase (3). I see your point, that different
> approaches were made. But from my point, I gave you one instruction to work on (develop based on
> literature), and the next was just that I won't give you any answer, you must go on alone, and
> strenghtened the very original task (work on maximum clique solver for hard problems.) If you
> agree, then it is one phase indeed.

- Agreed: phases follow the commissioner's instructions, not the developer's changes of approach;
  after v10 no new development instruction was given (prompt 76 restated the goal and the autonomy
  rule; 77-79 concerned benchmark validity).  Report: Section sec:p3 "Third phase: development based
  on the literature (v10)" and sec:p4 "Third phase, continued: hard instances only (v11--v23)" with a
  protocol paragraph saying so; abstract, chronology, table caption and generator adjusted; no
  "fourth phase" left (the journal entries keep the old wording as written at the time).
- p26 campaign (one binary): --race-fork vs v23 racing: union 112 / 8518 s -> 111 / 8459 s, geo 0.737
  (mid-size vc-exact 7 -> 1.9 s: start-up cost solved); losses: vc-exact_033 177 s -> TO (BUG: after a
  0.25 s slice with ~1 s nodes the estimate said '100 % explored, predicted 1e-6 s' and the early
  commit took it) and rand-2-24-24-276-139-8 18.8 -> 30.5 s (root CSP at its continuation threshold
  in both runs: estimator noise, not fork-specific).  Permuted: 137 / 1366 vs 137 / 1346 s.
  Fix: a running probe reporting >= 99.9 % explored gives no information (pred = 1e30; no early
  commit on it).  (A node threshold < 8 was tried and dropped: base racing used 4-node estimates.)
  vc-exact_033 now 176 s (all four estimates tiny/tied -> probe 0, the MIS order, by order).
  Campaign p26b (bench/run_p26b.sh, harness first) started.
- bench/cmp_pair.py: the pair comparison tool (was in a scratchpad, lost).

## 2026-10-23 — Prompt 91 (mid-turn)

> Nice. After that finished then I propose to freeze the version, and also check on and fix the
> instructions I gave. That will finalize the 3rd phase. After that you may and should do the full
> measurement. I propose two things. First, to have the results in a summarizing table where the
> phase 1, 2, 3 program results described alongside. (maybe we should "rename" them as mcp
> ph1/ph2/ph3?) Second, maybe a graphplot where x is time and y is "how many instances were finished
> by time x" for all phase 1/2/3 programs and competitors.

- Plan (agreed): (1) after p26b: adopt/reject --race-fork -> freeze the final phase-3 version
  (= "mcp ph3"); (2) "check on and fix the instructions" = document the phase-3 inputs (the
  commissioner's instructions, as inputs-phase1-2.tex did for phases 1-2), check them, and freeze
  (read-only snapshot like 2026-10-21-phase1-phase2-final) -- to confirm with the user;
  (3) full measurement campaign: mcp ph1 (v3), ph2 (v9), ph3 (final) + CliSAT DEG/COLOR, MoMC,
  IncMC2, sor-lowmem (sor for memory-hungry instances) on all 196 summary instances, proper timing
  conditions (pinned cores, load logged, memory caps); (4) summary table with ph1/ph2/ph3 columns;
  (5) cactus plot (x = time, y = instances solved by time x) for all, as pgfplots .tex (only .tex in git).
- Context at 49 %: TODO/journal updated, /compact suggested.

## 2026-10-23 — Prompt 92

> Yes, that was what I ment on fixing the instructions. But we can leave it after you started the
> whole test, as I will be away from the computer for a while (sandbox will remain running.)

- Order: p26b decision -> freeze ph3 -> start the full measurement -> phase-3 inputs document and
  snapshot while it runs.  User away: decisions taken by me as planned, all logged here.
- Memory check before the full measurement (peak RSS, 60 s on the two largest instances n = 7200 /
  6795): mcp v3/v9/v23, CliSAT, MoMC, IncMC2 all <= 0.31 GB; sor-lowmem 58.6 / 52.2 GB.  Under a hard
  16 GB address-space cap sor-lowmem aborts with std::bad_alloc (its graceful exit evidently watches
  free memory, not a process limit) -> recorded as memory-out; those instances are rerun afterwards
  with the old sor one at a time with a large cap (user's suggestion).
- User (mid-turn): compaction only after the whole test.
- Full measurement tools: bench/final_run.py (8 solvers ph1 ph2 ph3 clisat-o1 clisat-o2 momc incmc2
  sorlm, 196 instances bench/final_list.txt, each job pinned to its own physical core via
  sched_setaffinity -- no taskset in the container -- cores 0..47, SMT siblings unused; RLIMIT_AS;
  resumable '#END' logs; load sampled every 60 s) and bench/final_csv.py (per-solver parsing; CliSAT's
  ANSI colours stripped).  Dry run 2 instances x 8 solvers, 20 s: all parse correctly.  Planned limit
  600 s (as the original in-sample campaign; table can report 300 and 600 s).

## 2026-10-23 — Prompt 93

> One: the sor-lowmem is not watching the memory, it exits on algorithmical decision not to use more
> memory for some arrays. the old one extends the arrays without limit. Two: why exactly you are
> rerunning all measurements with the competing programs if you already have some measurements from
> them?

- One: my guess ("watches free memory") was wrong -- sor-lowmem caps the growth of some arrays by its
  own rule; the old sor extends them without limit.  So its bad_alloc under the 16 GB cap means its
  base requirement on these largest instances exceeds 16 GB (it held 52-59 GB in the 70 s check).
- Two: answered (comparability of one campaign vs reuse of existing runs); user's choice requested.

## 2026-10-23 — Prompt 94

> OK, let's do a full rerun then if you think so.

- Full rerun of all 8 solvers (option a) after the p26b decision.
- p26b (harness 300 graphs 0 failures): --race-fork (with the fix) vs v23: union 112 / 8515 s ->
  112 / 8334 s, geo 0.735 (mid-size vc-exact 7 -> 1.8-2.0 s; vc-exact_033 solved again); worst
  rand-2-24-24-276-139-8 18.8 -> 30.4 s (estimator noise, see p26), ehi-90-315-92 +4 s; permuted
  137 / 1393 -> 137 / 1347 s.  ADOPTED v24 = v23 + --race-fork (default; --race-fork-off), harness
  200 graphs with the new default 0 failures.  v24 = mcp ph3 (frozen bench/mcp-v24 = bench/mcp-ph3).
- While the full measurement runs (started 08:30 UTC, 1568 runs): phase-3 inputs document
  doc/process-paper/inputs-phase3.tex (structure as inputs-phase1-2.tex; verbatim quotes extracted
  mechanically from this journal; 38 messages: task 1, rules 2, course-changing 6, evaluation 13,
  other 16) -- for the commissioner's check.  Snapshot /workspace/mcp-c-snapshots/2026-10-23-phase3-final
  (source archive of tag ph3-final = 35eedb4, binary, nauty, SHA256SUMS, README; read-only); the source
  rebuilds byte-identically to bench/mcp-ph3.  inputs-phase3.tex joins the snapshot after the check.
- Snapshot source archive rebuilt WITHOUT doc/literature (137 MB -> 12 MB): the literature PDFs are
  tracked in git (against the "only .tex in doc/" rule, apparently since the literature folder was
  set up); removing them from git is left to the user.  Rebuild still byte-identical; re-sealed.

## 2026-10-23 — Prompt 95

> There is a minor bug in the technical report tex: ! Misplaced \noalign. ... l.3 \toprule
> \# & date & category & what was given & effect recorded \\ \mid...

- Cause: in doc/tables/info_given.tex the caption line ended with '\' instead of '\\' and lost the
  '' after ``proceed: my conversion script wrote the caption as a Python raw string containing '',
  which Python read as the end of one literal and the start of another (the rest was no longer raw).
  Fixed in the .tex; all longtable captions checked (all end with \\).

## 2026-10-23 — Prompt 96

> now it is fine. reading both pdf-s!

- Report compiles; the user is reading the report and the phase-3 inputs document.

## 2026-10-23 — Prompt 97

> OK, I read the inputs tex. First, I think we should trim the text, as some contain two things and
> only the second affecting the program developement. I see such: 59. I already deleted the
> directory sorozat; 72. First, I downloaded the conference book for the Li’s publication, in
> LION2015.pdf pp 268–274 should find it; 87. Morning. Second, message 75 I think not of the kind
> that goes here. Finally, the verbatim formatting is a bit off, it is too long for the page.

- inputs-phase3.tex: quotes of 59, 72, 87 trimmed to the part that affected development (omission
  marked [...]); 75 moved from "changed the course" to the evaluation table (counts: course 5,
  evaluation 14); verbatim lines re-wrapped to <= 78 characters in \small (caveat updated).

## 2026-10-23 — Prompt 98

> Yes, it is fine, you can freze it.

- inputs-phase3.tex frozen: tag inputs-phase3-doc; copied into the read-only snapshot
  /workspace/mcp-c-snapshots/2026-10-23-phase3-final (README and SHA256SUMS updated, all checksums OK).
  Phase 3 is closed.
- Prepared while the campaign runs: bench/mktex_summary.py now reads the final campaign (8 solvers,
  600 s; sor = sor-lowmem with memory-outs from the old-sor rerun) and also writes the cactus plot
  doc/tables/cactus.tex (pgfplots, log time axis); report: pgfplots in the preamble, summary section
  rewritten for the final campaign, plot included.  Tables not committed until the data is complete.

## 2026-10-23 — Prompt 99

> I hope for phase 4, if there will be one, you won't insist to rerun the competitor programs?!?
> What is the count right now?

- No: the final campaign is the stored reference for the competitors; a later phase runs only new mcp
  versions in the same setup (pinned cores, 600 s, logged load) and compares against these results.
  A rerun only if machine or conditions change fundamentally -- the user's decision.  Count: 1036 /
  1568 after 94 min.

## 2026-10-23 — Prompt 100 (with mid-turn messages)

> Also, 10 minutes of maximum run does not give us a full picture. I propose you to start an agent
> who can run tests with biger timeouts in steps (1h, 2h, 4h?) for those which did not finished in 10
> minutes. Of course I would like to go on, so let's keep it say 10 jobs at a time? Your opinion?
> [mid-turn] You can refreze the program if the tests indicate so. Still the competitors results
> remain valid at least!
> [mid-turn] Also ph1 and ph2 results remain valid, right? Perhaps you should compare the results to
> previous runs timing to cross check everything. I suspect there should be no or little difference
> to all previous result. And one more thought: I assume all programs were compiled -O3
> -march=zenv3 ? sor.out was! If so, you may write it down in the tech report.
> [mid-turn] Except for CliSAT of course..

- Estimating the long-run job (from 1036 finished runs) exposed a BUG: mcp ph3 had 52 % unsolved
  (ph2 29 %): v24's forked racing HANGS when all its processes are pinned to one core (the final
  campaign pins each job): the probe writes its report then raise(SIGSTOP); on one core the parent
  can run in between, send SIGCONT before the child has stopped (lost), and the child then stops
  for ever.  Reproduced: affinity -> hang, no affinity -> 2.0 s; memory cap irrelevant.  Fix: the
  parent waits until the probe is actually stopped (waitpid WUNTRACED) before it may resume it.
  Pinned retest: 2.0 s.  Harness with all processes pinned to ONE core started (stress test).
  -> ph3 to be re-frozen (v25) and the ph3 column of the final campaign rerun; ph1/ph2 (no fork
  racing) and the competitors are unaffected.
- Builds: mcp -O3 -march=native (= znver3 here); sor.out -O3 -march=znver3 (user); MoMC/IncMC2
  built by me from Li's sources with gcc -O3 WITHOUT -march; CliSAT a prebuilt release binary.
  Asked the user whether to rebuild MoMC/IncMC2 with -march=znver3 and rerun those two columns.
- Long runs (1 h / 2 h / 4 h): opinion to follow with the numbers after the campaign.

## 2026-10-23 — Prompt 101

> yes, rebuild MoMC and IncMC2 with -march=znver3; and let us start longer runs, bun in this case
> start with 30 minutes, and then we see. it is also a possibility to run those out of the sandbox by
> me. that is you make a script, I run it for a week even if needed, and give you back the result
> csv. anyway, this affects our work little, those data can be added later to the tech report!

- Plan: rebuild MoMC/IncMC2 with -O3 -march=znver3 (new binaries; old kept) and rerun their columns;
  long runs start with a 30 min stage (10 jobs, pinned cores 48-57) after the ph3/MoMC/IncMC2 reruns;
  later possibly a portable script for the user to run outside the sandbox.

## 2026-10-23 — Prompt 102

> And obviously run with longer time limit only those which were not solved previously.

- Long stage (1800 s, 10 jobs, cores 48-57): per solver only the instances it did not solve within
  600 s in the final campaign (~600 pairs, <= ~30 h); solved pairs keep their 600 s result.
- MoMC/IncMC2 rebuilt with gcc -O3 -march=znver3 (/workspace/ref/li/bin/*-znver3; old -O3 binaries
  kept; new ones differ in code, neither uses popcnt); runner switched to them.

## 2026-10-23 — Prompt 103

> I would advise against using cores above 50, the load is 96 right now!

- Stay on cores 0-47 (<= 50).  The single-core harness stress test (pinned to core 60) stopped; it
  reruns pinned to a free core of 0-47 after the campaign.  The long stage uses cores 0-9 (not 48-57)
  once the main campaign and the reruns are done.

## 2026-10-23 — Prompt 104

> I think you should also keep an eye on load, as if it is over 90, in that case the timings get less
> reliable. Now the load from others is light, and my advice to be under 50 is for not to reach the
> 90 even is fomeone start a heavier load.

- Rule: at most 50 cores of my own (keeps headroom against others' load); watch the 1-min load
  average (sampled every 60 s by the runner); above 90 = timings less reliable -> alert, and runs
  that overlapped such periods are identified (logs/final-load.txt) and rerun if they matter.
- Final campaign finished 10:58:54 (1568 runs, 2 h 29 min).  Load: 9 samples above 90 (10:13-10:21,
  max 100.75) -- the window of my core-60 stress test plus others' load.  91 runs of ph1, ph2,
  clisat-o1/o2, sorlm overlapped it: logs moved to logs/final-*-highload, rerun.  Rerun 1 started
  10:59 (bench/run_rerun1.sh, cores 1-47): MoMC/IncMC2 znver3 builds on all 196 (old -O3 results kept
  as results/final-momc-O3.csv, final-incmc2-O3.csv) + the 91 high-load pairs = 483 runs.
  Harness stress test pinned to core 0 running; then ph3 re-frozen (v25) and its column rerun.
- Cross-check (user's request): final campaign vs earlier runs of the same binaries, instances
  solved by both with >= 1 s: median time ratio final/earlier 1.00 for ph1 (n=42), ph2 (39),
  CliSAT DEG (46), COLOR (97), 10-90 % range 0.99-1.01; sor-lowmem vs the earlier sor 0.87
  (0.68-1.02; different build).  No omega disagreement anywhere.  Timings on a pinned core at
  moderate load reproduce to +-1 %.
- Rerun 1 STOPPED at ~11:05: load rose to 93-105 right after it started (others' load ~50-55 on top of
  my 48 processes; 1-min load 16 at 10:59 -> 101 at 11:02).  All its results discarded (73 MoMC/IncMC2
  logs and the high-load pairs already redone); it restarts when the load allows.  (While stopping it,
  `pgrep -f` matched my own shell and killed it -- the known trap; PIDs then taken from ps output.)

## 2026-10-23 — Prompt 105

> something strange going on! there are some 10-15 processes run by me (that is you), all of them 1-2%
> cpu instead of 99-100%, and the load is 60!

- Cause: MY single-core stress test.  tests/run_random.sh runs cases with xargs -P ${JOBS:-48}; pinned
  to one core, 48 cases shared it (1-2 % CPU each) and every waiting process counted in the load
  average (+~18-48).  The earlier high-load window 10:13-10:21 (first stress run, core 60) was largely
  the same mistake.  Stopped (189 processes, by PID).  Rerun of the stress test with JOBS=1 (one case
  at a time on one core: +1 load).  The 91 runs flagged in that window are redone anyway.

## 2026-10-23 — Prompt 106 (mid-turn)

> there are 4 100% processes run by others the same time.

- So both high-load windows were almost entirely my stress test (48 waiting processes on one core).
  The solvers of the campaigns ran pinned on OTHER physical cores (0-47 vs 60, later 1-47 vs 0): their
  timings were not affected, only the load figure.  The 91 flagged logs restored (no rerun); rerun 1
  = MoMC/IncMC2 znver3 only (392 runs, cores 1-47), started; stress test now JOBS=1 on core 0.
  Lesson: a pinned job must not spawn parallel workers; the load average counts waiting processes.

## 2026-10-23 — Prompt 107

> can you compare the runtimes of the newly compited MoMC and IncMC2 to the old ones if they are
> different? Also the today test times to the old times?

- (partial, 183 of 392 rerun-1 runs) znver3 / O3, both today, >= 1 s: MoMC median 0.998 (0.97-1.02,
  n=79), IncMC2 1.021 (1.00-1.06, n=69); same solved counts, no omega disagreement: -march=znver3
  gives nothing (no popcount in their code).  O3 today / O3 earlier: MoMC 0.969 (0.70-1.00, n=83),
  IncMC2 0.990 (0.74-1.00, n=75); today up to ~30 % faster on a tenth (earlier: unpinned, up to
  48 jobs, high-load days); solved +2 / +1.  (mcp and CliSAT reproduced within +-1 %.)

## 2026-10-23 — Prompt 108

> And what about today CliSAT and sor times compared to old ones? Was the rerun needed in the end?

- CliSAT DEG/COLOR 1.00 (0.99-1.01); sor-lowmem vs earlier sor 0.87 (different build); no omega
  disagreements.  Honest answer: for the times mostly NOT needed (mcp ph1/ph2 and CliSAT +-1 %,
  MoMC/IncMC2 1-3 % median) -- the user's doubt was largely right.  It added: one uniform 600 s
  limit (earlier 300 / 600 / 1800 s by set) for the table and cactus plot, a clean run of
  sor-lowmem, and it exposed the ph3 hang under pinning.  For the report: timings of separate
  campaigns are trustworthy when pinned at moderate load.

## 2026-10-23 — Prompt 109

> Nice. What I do not understand is the difference of sor-lowmem. The program differs from the old
> one only in one if(). The lowmem exits if that if is true. The old sor that crashed crahhed at this
> point, as it overwrote some arrays. the new sor extends those arrays if the if() true, that is
> instead of crashing on overwriting the array extending the array by one (in steps). That means
> that the old sor times should be exactly the same as the new sor and sor-lowmem. And where the old
> one crashed the new one uses more memory, and the lowmem version exits.

- Split by earlier campaign: vs the union runs of 22 Oct (current sor.out, 5 jobs) median 1.015
  (0.96-1.02, n=8) = the same; vs the 19 Oct overnight runs (48 unpinned jobs, together with
  MoMC/IncMC2, which show 30 % outliers from that night too) 0.765 / 0.905.  So the user is right:
  same program, same times; the earlier "sor-lowmem 13 % faster" (prompt 108 entry) is WRONG --
  it was the 19 Oct run conditions.  sor appears more sensitive to them than CliSAT (+-1 %),
  presumably memory bandwidth (guess, not measured).
- Rerun 1 done 11:44 (392 runs, no load sample > 90).  Rerun 2 started: the ph3 column with v25
  (= v24 + the race fix; bench/mcp-v25), cores 1-47 (bench/run_rerun2.sh); v24's hung logs kept in
  logs/final-ph3-v24hang.  v25 becomes ph3 (re-freeze) once the JOBS=1 single-core stress test passes.
- Rerun 2 done 11:56: ph3 (v25) 161 of 196 solved within 600 s, 35 TIMEOUT, every run with its
  result line (no hang), no wrong answer.  (v24 in the hung campaign: see logs/final-ph3-v24hang.)
- MoMC/IncMC2 znver3 vs O3, full: 0.999 (0.97-1.02, n=84) / 1.022 (1.005-1.06, n=76); solved equal.
- sor-lowmem gave no result on 27 instances (its memory rule 'exiting', or bad_alloc at the 16 GB
  cap): MANN_a45/a81, aim-100-6-0-sat-1/2/3, ehi-90-315 x7, qcp-20/25 x5, qwh-20/25, rand-2-40-180 ...
  Rerun 3 started: the original sor on these 27, 4 jobs x 150 GB cap, cores 1-4 (bench/run_rerun3.sh).
- Long stage started (bench/run_long30.sh): 1800 s for the 463 pairs unsolved at 600 s (ph3 35,
  CliSAT COLOR 54, MoMC 58, IncMC2 65, CliSAT DEG 98, ph2 65, ph1 88), 10 jobs on cores 5-14,
  prefix long30 (separate logs/results); sor's pairs follow after rerun 3; <= ~23 h worst case.

## 2026-10-23 — Prompt 110

> only one sor using 100G of memory. maybe you can add a couple of those to finish faster?

- Rerun 3 restarted with 6 jobs (was 4), 150 GB cap each (<= 900 GB; memory watch at 850 GB), cores
  15-20 (long stage on 5-14); the 11 finished runs kept, the 4 running ones restarted.

## 2026-10-23 — Prompt 111

> looking at the tech report the summarizing table is too wide, maybe write instead of "evil-big
> (joined Mycielski etc.)" just "evil (big)"?

- Summary table: group labels shortened (evil (big), vc-exact (PACE), DIMACS, classic), two-row
  header (mcp over ph1/ph2/ph3, CliSAT over DEG/COLOR), footnotesize.  Generated from the final 600 s
  data (sor column provisional until rerun 3 ends).

## 2026-10-23 — Prompt 112

> One extra question, baceuse the data suspicious. mcp ph3 finishes 161 vs CliSAT color 142. That
> means at least 19 more wins, isn't it? But the win number 37 vs 49 makes me suspicious. How did you
> calculated out of time runs vs in time runs for win count?

- Unsolved runs never win; first place = fastest of ALL 8 columns (ties 10 % / 0.1 s shared).  The
  suspicion was justified: (1) the three mcp versions split first places among themselves -- without
  ph1/ph2: ph3 51 (not 37), DEG 60, COLOR 50, MoMC 48, IncMC2 8, sor 8; (2) solved vs fastest differ:
  head-to-head ph3 vs COLOR: ph3 better 82, COLOR 75, tie 9 (COLOR often faster on short instances:
  ph3's start-up).  Proposal: each mcp version's first places against the 5 references only; the
  references' first places against ph3.

## 2026-10-23 — Prompt 113

> Yes, my thoughts as well: count first places only against other solvers!

- Implemented: each mcp version's first places against the 5 reference solvers only; a reference
  solver's against the other references and mcp ph3.  Totals (sor provisional): ph1 108/19,
  ph2 131/25, ph3 161/51, CliSAT DEG 98/60, COLOR 142/50, MoMC 138/48, IncMC2 131/8, sor 97/8.
- Rerun 3 done 12:51 (old sor, 27 instances): 4 solved (ehi-90-315-00/40/60/92, omega 314; first shown
  as CRASH -- final_csv.py parsed the sor format only for 'sorlm', fixed), 21 TIMEOUT, 2 memory-outs at
  150 GB (vc-exact_039/094, as on 22 Oct).  Cross-solver check over all final results: 166 instances
  solved by someone, NO omega disagreement; 30 solved by none.
- FINAL 600 s table (first places against the other solvers only): mcp ph1 108/19, ph2 131/25,
  ph3 161/51, CliSAT DEG 98/60, COLOR 142/50, MoMC 138/48, IncMC2 131/8, sor 101/9.
- Harness with ALL processes pinned to one core (JOBS=1, core 0): 150 graphs, 0 failures (the condition
  that hung v24); a further 100 MULTI graphs running.  RE-FROZEN: mcp ph3 = v25 (tag ph3-final moved;
  v24 = tag ph3-v24); bench/mcp-ph3 = v25; snapshot renewed (source rebuilds byte-identically, README
  notes the renewal, checksums OK, read-only).
- Report updated with the final 600 s data: abstract, assessment, summary section (programs and builds;
  reproducibility cross-check; the bug found by the measurement).
- Long stage for sor started: 93 pairs (sorlm 72, original sor 21), 6 jobs x 150 GB, cores 15-20.

## 2026-10-23 — Prompt 114

> Nice. I would like to finish phase 3 and start phase 4. Is everything noted and frosen for phase
> 3? I would like to make a /compact. Make sure the on going runs remain and treated as needed after!
> Tell me if I can go on.

- Phase 3 closed: ph3 = v25 frozen (tag, snapshot, inputs document), report updated, all committed.
  Running jobs (long stage x2, harness stress batch 2) and their follow-up written into the TODO.md
  NEXT block for after the compaction.  Phase 4 waits for the user's instruction.

## 2026-10-23 — Prompt 115 (after /compact)

> Sorry, before starting next phase, I forgot something! Please examin the JOURNAL and find out if there
> was any idea that you was thinking about as useful, but never tried out. Give me a list of those if any!

- Journal searched for ideas judged useful but never tried (or only partly).  List given to the user
  (answer in the conversation): struction on 2-element classes; Russian-doll racing for EVIL; the
  remaining Szabo-Zavalnij kernelization rules (Property 2, beta transformation, red-black edges);
  nauty on the sparse complement (MANN_a81); --satrelax keeping absorbed vertices as clauses; slack
  root CSP (aim-50-6-0-sat-1); failed-vertex tests in the multi-colouring CSP; multi-colouring CSP
  inside the tree; reuse of colourings between the improvement stage and the root CSP / cheaper
  colouring generation; time-per-node racing estimator (gordon_royle_23); per-copy 4-clique partition
  CSP for s3m25x30; choice of maximum independent sets in mis_order (aim-100-1-6-unsat-4); all-different
  reasoning for quasigroup encodings; parallel layer (out of scope so far).  No code change.

## 2026-10-23 — Prompt 116

> Then I think we cannot go on to next phase. I suspect these ideas were untested (at least some)
> because your context filled up to 99%. So your next tast (still phase 3), to evaluate these ideas,
> and if you decide so try them out. The goal is still to build the best possible maximum clique
> solver (subsecond differences are not counted.)

- Phase 3 reopened (user): evaluate the 15 untried ideas of prompt 115, try those judged worth it.
  A resulting version may re-freeze ph3 (user allowed re-freezing, prompt 102); the competitors'
  final 600 s results stay valid.  Long stage (long30) keeps running on cores 5-20; development
  campaigns pinned to cores 21-47.
- Evaluation of the 15 ideas (2026-10-23 afternoon), first results:
  * Diagnostics on the 12 CliSAT-gap instances (fixed configs, 300 s, bench/results/tune-G_*.csv):
    mis/colour/degeneracy orders with and without partite, --root-seq, class orders 0/1/2: the root
    CSP decides these (identical times across order variants); no order variant closes the vc-exact /
    geometric / aim gaps.  Per prompt 87 not chased further (idea 13 dropped: no generic lever found).
  * Idea 3 (beta transformation, Prop. 2, red-black edges): offline count (scratchpad beta.py) on the 57
    instances unsolved or > 30 s: beta pairs exist only in the SAT encodings (aim: ~3000 pairs, ~90 % of
    the vertices) and rand-2-40-180; elsewhere none or plain dominance.  beta to a fixpoint halves aim
    (1088 -> 478, 3861 -> 1664 vertices) but v25 on the reduced graphs: same bounds, still TIMEOUT.
    REJECTED.  Prop. 2 (node, k-partite) is implied by the failed-vertex test + AC already in partite
    subtrees (Prop. 2 firing => AC empties a class under v).  Red-black edges build on Prop. 3/4
    (--pedge, neutral) -> not pursued.
  * Idea 4 (nauty on the sparse complement): ALREADY implemented (sym.cpp uses the sparser of graph and
    complement since phase 2; the journal note was stale).  Remaining waste: rand-2-40-180-84-090-80
    spends 143 of 600 s in nauty (groups found, little pruned) -> test option --sym-cap (nauty time
    <= 10 % of the elapsed time once above 5 s).
  * Idea 7 (all-different reasoning) -> NEW: class families + matching propagation (own design):
    - quasigroup graphs: every vertex's non-neighbourhood is a disjoint union of complement cliques
      (cell / row-value / column-value); class_families() finds the maximal independent sets and gives
      them families by DSATUR (sets meeting at a vertex differ; randomised retries); each family is a
      partition into independent sets (singletons for missing sets) = a colouring.
    - match_prop(): a clique takes vertices in distinct classes of the main partition AND of every
      family -> a matching in the bipartite multigraph (vertex = edge); no matching of the needed size
      -> fail; maximum = needed -> Regin's rule deletes vertices in no maximum matching (SCC + free-vertex
      alternating paths, also with slack).  Used in the root CSP (partite with restarts) when --ortho.
    - --ortho R also seeks R "orthogonal" colourings (k-colourings of G plus earlier same-class pairs as
      conflicts; IG + TabuCol, --ortho-time); found for qwh/qcp-20 but the 3rd never: families do it.
    - --csp-slack S: after the finder proves "no k-clique", it retries k-1 (one class may stay unused)
      with the same colourings, down to S unused classes.
    - --pmatch: families of the INPUT graph (original ids) also in every partite subtree of the search.
    Results (single runs, 120-600 s): qcp-20-187-02 OPTIMUM 400 in 11.8 s, qwh-25-235-2 625 in 31.7 s,
    qcp-25-264-07 625 in 85 s (all three unsolved by every solver in the final 600 s campaign);
    qcp-15-120-13: 225 refuted in 3.3 s, then 224 found with slack 1: OPTIMUM 224 in 16.7 s (CliSAT
    COLOR 10 s, all others unsolved); qwh-20-166-0 1 finder restart instead of 31; qcp-25-264-11: 625
    refuted in 4.6 s (families have 624 classes).  qcp-20-187-10, qcp-25-264-03: not found in 540 s.
    Bug found by the harness (new LATIN=1 quasigroup generator mode, tests/gen.cpp mode 4): orthogonal
    colouring builder zeroed only k class rows while families may have more classes -> fixed.
  * Harness note: pkill -f again killed my own shell (pattern in the command line); killed by PID instead.
- Campaign p27 (one binary mcp-p27, base vs "--ortho 2 --csp-slack 2 --pmatch --sym-cap", 24 jobs pinned
  to cores 21-44): union 300 s 112 / 8349 s -> 114 / 7828 s (qcp-15-120-13 300 -> 23 s, qwh-25-235-2
  300 -> 28.5 s, qwh-20 14 -> 7 s); permuted excluded 120 s 137 / 1312 -> 138 / 1227 s (p1_qwh-20-166-8
  120 -> 28 s, p1_rand-2-40-19f-19 67 -> 27 s); no wrong answers.  Losses: +0.5-1 s on many small
  instances, keller5 4.6 -> 9.0 s, rand-2-24-24-276-139-4 16.9 -> 28.4 s: all from the orthogonal-
  colouring attempt (0.5-1 s per root-CSP call, repeated per slack step; never found one where no
  families exist; on rand-2-24 it pushed the gap-1 CSP probe past its 3 s slice).  qcp-20-187-02 and
  qcp-25-264-07 not within 300 s here (finder budget 30 s; single runs needed 12-85 s, restart luck).
  Harness2 (bench/mcp-dbg-p27, new configs incl. --pmatch): LATIN 300 + MULTI 150 graphs 0 failures.
  Next: p27b = same with --ortho-time 0 (orthogonal colourings off, families + matching kept).
- p27b (orthogonal colourings off: --ortho-time 0; families + matching, slack, --pmatch, --sym-cap):
  union 300 s 112 / 8349 s -> 114 / 7797 s (geo 0.958); permuted 120 s 137 / 1345 -> 138 / 1182 s (geo
  0.966; p1_qwh-20-166-8 120 -> 28 s, p1_aim-50-6-0-sat-3 44 -> 11 s, p1_rand-2-40-19f-19 67 -> 27 s);
  worst keller5 4.6 -> 6.0 s (two slack steps), all else within noise.  Base reproduced p27's base
  exactly on the union (8349 = 8349 s, geo 0.999).  No wrong answers.
- Harness2 plain batch: 10 failures (3 graphs) = a crash: global family labels (input-graph classes)
  can exceed the working graph's size -> out-of-range map in the duplicate test.  Fixed (labels
  renumbered on the working graph); all failing cases re-checked against brute force (max and -k).
  (mcp-p27 had this bug; harmless in p27/p27b -- no crash, no wrong answer -- but v26 is measured anew.)
- ADOPTED v26 = v25 + class families + matching (--ortho 2, --ortho-time 0), --csp-slack 2, --pmatch,
  --sym-cap (defaults; off switches --ortho 0, --pmatch-off, --csp-slack 0, --sym-cap-off).  Frozen
  bench/mcp-v26.  Running: harness3 (v26 debug, LATIN/MULTI/plain 300/150/150) and the 600 s ph3 column
  of the final campaign with v26 (bench/run_rerun4.sh; v25's kept as final-ph3-v25).
- 600 s ph3 column with v26 (bench/run_rerun4.sh, 24 jobs cores 21-44, 14:53-15:14): 161 -> 165 solved,
  24378 -> 22138 s (geo 0.931); new: qcp-20-187-02 42 s, qcp-25-264-07 45 s, qwh-25-235-2 29 s,
  qcp-15-120-13 23.5 s (the first three solved by no solver at 600 s).  Losses checked: rand-2-40-19
  190 -> 263 s = racing picked another probe from near-equal predictions (no families there: v26
  changes nothing in its search); p_hat1000-2 35 -> 41 s with identical node count (timing noise);
  evil myc5 +2 s (slack steps).  Summary (mktex_summary): ph3 165 solved / 54 first places (CliSAT
  COLOR 142/50, DEG 98/60, MoMC 138/47); solved by no solver 30 -> 27; 169 solved by someone, no
  omega disagreement.  Harness3 (v26 debug): LATIN 300 + MULTI 150 graphs 0 failures (plain running).
- Decisions on the rest: idea 1 (struction on 2-element classes) not tried: such a class is already
  the branching class with two children cut by failed-vertex tests, folding adds bitset rows and pays
  only with further reductions; idea 8 (stronger satrelax) not tried: the weaker form was neutral;
  idea 12 (start-up) concerns instances of seconds only; idea 14 (parallel) out of scope.
- ph3 = v26 now: bench/mcp-ph3 = mcp-v26 (v25 kept as bench/mcp-ph3-v25), tags ph3-final -> v26,
  ph3-v25 added.  Report: new subsection sec:p4v26 (table of the 15 ideas), abstract, assessment,
  summary (ph3 = v26, rerun noted), chronology.  Pending: snapshot renewal and the inputs document
  (prompts 115/116 are course-changing: user to approve the addition); long stage for ph3 with v26 on
  the 31 instances v26 leaves unsolved at 600 s (the running long30 has v25's ph3 pairs).
- Harness3 (v26 debug build) complete: LATIN 300, MULTI 150, plain 150 graphs, 0 failures.

## 2026-10-23 — Prompt 117

> yes, add them to the inputs doc and freeze it

- inputs-phase3.tex extended to messages 57-117: 61 messages; course-changing 7 (72, 76, 78, 79, 87,
  115, 116; 115 and 116 quoted verbatim with effects), evaluation 28 (99-110, 112, 113 added), others
  23 (95-98, 111, 114, 117 added); title/abstract/timeline/tags for v26; tag inputs-phase3-doc moved.
- Frozen: NEW read-only snapshot /workspace/mcp-c-snapshots/2026-10-23-phase3-final-v26 (mcp-ph3 =
  v26, source = git archive of tag v26 without doc/literature, nauty tarball, inputs-phase3.tex,
  README, SHA256SUMS); the source rebuilds byte-identically (SHA-256 45681ad6...).  The v25 snapshot
  2026-10-23-phase3-final is left unchanged (superseded, noted in the new README).

## 2026-10-23 — Prompt 118

> Perfect! Before phase 4 I will /comp[act]

- (After /context at 38 %.)  No action; the user compacted.

## 2026-10-23 — Prompt 119 (after /compact) — PHASE 4 STARTS

> We shall go on with Phase 4. You have and read a lot of literature on the problem. You built up a very extended test suite. You tried out a lot of different ideas. Your next tast is the same as at the beginning of Phaze 2. Examine carefully everything at hand, and try to think of new ideas that can be added to build the program! The task is still the same, build the best possible maximum clique solver for hard instances -- subsecond problems are of no real interest. Take your time, and use as much thinking as possible, as hard as possible!

- Phase 4 = idea phase like the start of phase 2: survey the state (frontier instances, gaps vs the
  references, profile of where time goes), generate new ideas, evaluate and implement from data.
  Base: v26 (= ph3, frozen).  Long stage (long30) keeps running on cores 5-20 in the background.

## 2026-10-23 — Prompt 120 (mid-turn)

> What is the count of 1800s run?

- long30: 126 of 556 runs finished (ph3/v25 4 of 35); estimate ~17 h left for the main runner, ~4 h for sor.

## 2026-10-23 — Prompt 121

> Am I right that you are attacking medium sized problems (couple of 10 seconds run), and not the hardest ones (unsolved)? The task is to make the best solver for hard instances.

- Partly right (admitted): the survey started from the largest RATIOS against the references, which are
  10-300 s instances.  The new partite engine (2.4-2.8x per partite node) touches only the unsolved
  instances whose time goes to partite subtrees (rand-2-50, probably rand-2-40-180); the profiles of
  the other unsolved ones show colouring/MaxSAT (brock800, p_hat1500, vc-exact_040, qcp-20) or
  re-colouring (aim-100-6).  A constant factor rarely turns an 1800 s timeout into a solve.
  Refocus: the 31 unsolved instances by family, an estimate of how far each is from being solved,
  and ideas that change the tree size there.
- Partite engine work so far (pending, uncommitted): local class-range layout + incremental AC,
  same nodes as --pold, rand-2-40-16 11.7 -> 4.2 s.

## 2026-10-23 — Prompt 122

> The policy is still that you must decide!

- Understood (memory feedback_mcp_direction): no further questions on direction.  Decision: the partite
  engine goes through the harness and is kept; the main work is the frontier (31 unsolved at 600 s):
  distance-to-solved estimates, long-run profiles, family-specific ideas that change tree size.
- Frontier survey (v26, 600 s logs, progress estimate at timeout): near (15-85 %): brock800_3/4,
  p_hat1500-2, rand-n900/1000-p0.6, rand-n300-p0.9, p_hat1000-3, vc-exact_016, aim-100-1-6-unsat-4;
  far (0.1-0.4 %): p_hat1500-3, rand-n500-p0.8, rand-n800-p0.7, rand-2-50; ~0: 2dc.2048, MANN_a81,
  matr-del-9, monoton-9, big vc-exact, qcp-20/25, rand-2-40-180, geometric-52, aim-100-6-0-sat-1/2/3.
  Profiles (gdb sampling; perf not permitted, gprof impossible on musl): rand-2-* partite AC + failed-
  vertex tests; vc-exact_033 and aim-100-6 RE-COLOURING (95 % / 87 %); brock800/p_hat1500/vc-exact_040/
  qcp-20 colouring + MaxSAT propagation.
- (1) Partite engine on a local layout (search.cpp lpart/partite_run; --pold = old): classes are
  contiguous local index ranges, node = one domain bitset + open-class list, support/class-size tests
  are 1-2-word range operations, AC incremental (re-test only against classes that lost vertices,
  no slack).  Same trees (node counts identical), rand-2-40-16 11.7 -> 4.2 s / 28.8 -> 9.8 s.
  600 s: rand-2-50-23-587-230-29 TIMEOUT -> OPTIMUM 50 in 156 s (solved by no solver before);
  rand-2-40-19 263 -> 99 s.  match_prop refactored into match_core (shared by both engines).
  Harness (debug p28): LATIN/MULTI/DENSE/plain 600 graphs, 0 failures.
- (2) aim-100-6-0-sat-1/2/3 (SAT encodings, unsolved by all): input order greedy gives 559/559/561
  colours (iterated greedy from degeneracy: 570-578; TabuCol 565); with that colouring the root CSP
  finder finds the clique of the bound's size in 1.5-1.8 s: OPTIMUM 559/559/561 in ~10.5 s each.
  Slack descent (--csp-slack 45) instead: 0.4/2.6/24 s per step -> no.  Adopted: --input-seed (iterated
  greedy also from the input order, only when one input-order greedy pass beats the degeneracy greedy:
  one pass of cost otherwise) and --csp-gap-rel 0.1 (finder gap max(4, 10 % best); 5 % before);
  newly eligible elsewhere only MANN_a27/a45 (+0.5/+2 s).  NOTE for the report: this uses the
  generator's numbering; permuted copies would not profit (to be shown).
- (3) Re-colouring with member lists of the low classes when classes are small vs the row (per node:
  GW > 4 pc/kmin): vc-exact_033 probe-0 config 117 -> 19.7 s (same 1686 nodes); brock400_4 and
  dsjc1000.5 unchanged (lists everywhere would cost 15-30 % there: measured, hence adaptive).
- PGO test (gcc -fprofile-generate/-use, 9 training runs): same trees, 6-13 % faster (brock400_4 17.3 ->
  15.3 s, p_hat500-3 15.5 -> 14.6, rand-2-40-16 9.9 -> 8.6).  Deferred to the end of the phase (needs a
  deterministic training script; time-limited training makes the build non-reproducible).
- 600 s with p28c (engine + lists + input seed): vc-exact_033 207 -> 100.5 s (60 s of it a failed
  finder); 039/094/142/169/172/016, MANN_a81, qcp-20-187-10, 2dc.2048, aim-100-1-6-unsat-4 still
  TIMEOUT (incumbents up: 039 2536 -> 2579, 172 1372 -> 1377; nodes x3-8).
- (4) Sparse-complement mode of the partite engine (per subtree when (LW + mean non-degree)*2 < k):
  support = non-neighbour counts per class, failed-vertex test with a queue of classes down to one
  vertex.  Finder on vc-exact_033/142: 288 -> 5880 / 359 -> 5015 nodes in its 30 s, still no find.
- vc-exact_142/172/033: CliSAT's omega = mcp's colour bound (1060/1410/1685): pure FIND problems
  (transversal clique of the root colouring exists).  CliSAT climbs the incumbent +1 every ~2.5 s
  (incremental branching over the COLOR order: each top-level step is a gap-0 search in a class prefix).
  Python min-conflicts tabu on the 1060-class transversal of 142: stalls at 68 conflicts -> no.
  Testing a static class order (by class index) in the finder (MCP_STATIC experiment).
- vc-exact_172 SOLVED with the sparse mode (default order): finder finds the 1410-clique at 40.8 s,
  OPTIMUM 1410 in 48.5 s (v26 TIMEOUT; CliSAT COLOR 215 s); static class order (highest index first)
  12.5 s finder / 20.2 s total -> test option --pstatic (in the campaign).  vc-exact_142 not found.
- Ascending prefix finder (experiment: cliques on the first j classes, largest first, j = incumbent+1..):
  142 climbs 1040 -> 1051 then stalls; 172 stalls at 1359 and LOSES the solve; 033 fails at once.
  Rejected, code removed (also the colouring dump hook).
- Committed p28 (engine + sparse mode, member-list re-colouring, --input-seed, --csp-gap-rel 0.1,
  --pstatic/--psparse-off test options; harness configs added).  Harness p28c debug: LATIN/MULTI/DENSE
  0 failures (plain running); final harness of mcp-dbg-p28 queued (4 jobs).
- Campaign p28 started (bench/run_p28.sh): mcp-p28 default and --pstatic, union 300 s + permuted
  excluded 120 s, 24 jobs cores 21-44; base = p27b Y_new / Y_perm_new (= v26 defaults, same setup).
- Campaign p28 RESULT (union 300 s, base = p27b Y_new = v26 defaults): 114 -> 120 solved, 7797 -> 5848 s,
  geo 0.827; new: qcp-20-187-02 300 -> 9.5 s, qcp-25-264-07 300 -> 40, aim-100-6-0-sat-1/2/3 ~10.5,
  rand-2-24 28 -> 9.6, rand-2-25 51 -> 20, vc-exact_033 178 -> 71; losses ehi +1 s each, ehi-90-315-40
  9.7 -> 24.4, MANN_a45 8.6 -> 11.1.  Permuted excluded 120 s: 138 -> 141, 1182 -> 942 s (geo 0.932),
  no loss beyond noise.  --pstatic: union 118 (aim-100-1-6-unsat-4 300 -> 6.5 s, vc-exact_172 20 s,
  but qcp-15-120-13 -> TO, MANN_a45 38 s), permuted 132 (geo 1.246) -> stays off (test option).
- ehi-90-315-40 loss = the input-order colouring (315 vs 317 before TabuCol, which reaches 315 too)
  replacing the search order (probe 1: 35 -> 11628 nodes).  Fix: the input-order colouring is kept aside
  and used only if it still beats the colouring after the improvement stage: ehi-90-315-40 9.4 s,
  aim-100-6-0-sat-1 still 10.8 s.  Check run p28b (70 union instances where the input order competes,
  300 s, vs tune-Z_p28).  Final harness (mcp-dbg-p28): LATIN 0 failures so far.
- NOTE: a careless kill loop of mine killed every 'xargs -P' process (only the intended p28c harness
  batch and old zombies were affected; the long30 runners use final_run.py, verified alive).
- p28b (70 input-order instances, 300 s): solved v26 57 / p28 63 / p28b 63; sum 4667 / 2837 / 2825 s;
  ehi-90-315-40 24.4 -> 9.4 s; small composed/qcp-10 +0.3-0.7 s (sub-second, not counted).
- ADOPTED v27 = v26 + partite engine on a local layout (+ sparse-complement mode) + member-list
  re-colouring + input-order colouring seed (kept aside, used if still better after the improvement
  stage) + finder gap max(4, 10 % best).  Frozen bench/mcp-v27 (= mcp-p28b); harness of
  bench/mcp-dbg-v27 running (600 graphs); tag v27 after it passes.
- Honesty check, permuted copies (random relabelling, seed 1) of aim-100-6-0-sat-1/2/3 with v27, 300 s:
  p1 sat-1 OPTIMUM 559 (10-31 s: colouring stage 561-570 -> TabuCol 560, finder 560 none, slack step finds
  559 -- the wider finder gap alone suffices); p1 sat-2/3 TIMEOUT (colourings 562/572: the input order
  is what solves those two).  Report must state this.
- --ptie (smallest class, ties -> highest index): neutral, does not solve aim-100-1-6-unsat-4.  Static
  order's win there: probe 1's root-level partite subtree proves it in 322 nodes static.
- p29: --pstatic-try N (default 2000): a partite subtree at the root (csize 0, no restarts) first runs the
  static order for N nodes, then (unfinished) the standard order from the saved root state (the trial
  forces vertices in place -> fresh copy needed for soundness).  aim-100-1-6-unsat-4 TIMEOUT -> 6.5 s
  (v26/v27 unsolved; CliSAT 0.4 s); rand-2-40-16 +2000 nodes (10.9 s); vc-exact_172 48 s, ehi/qcp/
  MANN unchanged.  Campaign p29 started (W_base = --pstatic-try 0 = v27 vs W_try; union + permuted).
- CAUTION repeated: one_case.sh got configs with --ptie/--pstatic-try while the v27 harness (older
  binary) was running: its DENSE/PLAIN batches report those configs as failures (unknown option) ->
  judge with those configs filtered; p29 debug harness tests them.  Lesson: never edit one_case.sh
  while a harness runs (or freeze a copy of the script per harness).
- v27 harness: LATIN 150, MULTI 150 graphs 0 failures; DENSE 150: 675 "failures" = exactly the three
  configs with options unknown to that binary (--ptie, --pstatic-try; 225 each), all others clean.
  PLAIN batch STOPPED (by PID): with the p29 campaign (24) + long30 (16) + harness (16) my processes
  exceeded the 48 limit (load ~50) -- my error when starting p29.  Rerun after p29 with a frozen copy
  of one_case.sh.
- Campaign p29 (same binary, W_base = --pstatic-try 0 = v27): union 300 s 120 -> 121, 5822 -> 5528 s
  (geo 0.975; aim-100-1-6-unsat-4 300 -> 6.5 s; losses <= 0.8 s); permuted 120 s 141 = 141, 874 -> 939 s
  (geo 1.026): p1_rand-2-27-27-351-163-0 22.7 -> 82.8 s and p1_geometric-28 4.4 -> 15.6 s = racing
  near-ties flipped because the unfinished 2000-node trial ate ~10 % of a 3 s probe (probe 0's
  prediction 83 -> 92 s vs probe 3 89.9 s).  Budget halved to 1000 nodes (aim needs 322): the two
  losses vanish (22.8 / 4.5 s), aim-100-1-6-unsat-4 still 6.5 s.
- ADOPTED v28 = v27 + --pstatic-try 1000 (frozen bench/mcp-v28, bench/mcp-dbg-v28).  Harness of the v28
  debug build from a FROZEN copy of tests/ (scratchpad htests-v28; LATIN/MULTI/DENSE/plain x 200,
  24 jobs); it also covers v27's code (v28 = v27 + the trial, default only) -> tags v27/v28 after it.

## 2026-10-23 — Prompt 123

> The context is still just 43%, I think I let it be so for a while. I would not like you to loose information from before. Are you agree? And: are you using keller6 for testing? I put it among others quite a while ago.

- Agreed (no compaction now; files stay current anyway).
- keller6: NO -- noted at prompt 43 (/workspace/test/keller6.clq, n = 3361, 4.6 M edges) but never put
  into any campaign list (union_hard / final_list contain keller5 only).  My omission.  Started now:
  v28, 1800 s, core 47 (scratchpad keller6-v28.log); to be added to the frontier set.
- Harness v28 debug build (frozen tests copy): LATIN/MULTI/DENSE/plain 4 x 200 graphs, 0 failures (covers
  the v27 code too).  Tags v27, v28 set.  keller6 (v28, 1800 s run): 56 at 60 s, 57 at 4.5 min, 59 (the
  known optimum, Debroni et al. 2011) by 12.5 min; proof estimate ~4e-8 % at 24 min -> out of reach.
  Start-up heuristic finds only 53 (published local search finds 59): heuristic weakness noted.
- geometric-52 with v28: drop-one-class test (k 49 on 49 classes, 30 s): 8 of 50 drops found (6-25 s;
  v26: 2).  -k 49 (300 s) and max mode still TIMEOUT (finder spends its budget on target 50).
- Drop-portfolio finder (experiment: target incumbent+1.., random drop sets, random ties, Luby budgets):
  48 after 286 runs / 15 s, 49 not within the 60 s finder budget (CliSAT 1.3 s).  Rejected, removed.
- Dense random diagnosis: p_hat1500-2 v26 2.85 M branching nodes at 600 s (~4.2 M total, ~880 s) vs MoMC
  15.0 M branches in 678 s, CliSAT DEG 3.6 M steps in 748 s: our tree is small, our node is expensive
  (leaves with colouring + MaxSAT + FL).  Line profile brock800_3: flat (MaxSAT propagate, colour_sort,
  induce 6 %, estimator exp 2 %).  Settings probe on p_hat1000-2 / p_hat500-3 / brock400_4 (--fl 0/1/4,
  --flsize 4, --no-recolour): all within +-10 % -> no parameter lever; structural.  Not pursued further
  now (PGO +6-13 % remains the cheap lever).
- ph4 column: final_run.py / final_csv.py learn solver 'ph4' (PH4 = version under test); bench/run_ph4.sh
  runs v28 on all 196 final-campaign instances, 600 s, 24 jobs on cores 21-44 (started 19:25; marker
  bench/run_ph4.done) -> the summary table gets a "mcp ph4" column.
- ph4 column (v28, 196 instances, 600 s, 19:25-19:46): 171 solved (v26 165), 18330 s (22138), geo 0.851;
  new: aim-100-1-6-unsat-4 6.5 s (CliSAT COLOR 0.4), vc-exact_172 48 s (CliSAT COLOR 215), and four
  solved by no solver at 600 s: aim-100-6-0-sat-1/2/3 ~11 s, rand-2-50-23 171 s.  Losses: ehi ~+1 s
  (input-order iterated greedy), MANN_a45 +2.5 s.  Summary table (mktex_summary.py, ph4 column added,
  references now compete with ph4): ph4 171 / 63 first places; CliSAT DEG 98/61, COLOR 142/51, MoMC
  138/48, IncMC2 131/8, sor 101/9, ph3 165; solved by none 23.
- Report: new section sec:ph4 (frontier survey, local partite layout, member-list re-colouring, input
  order + finder gap with the permuted-copy caveat, static trial, results, rejected ideas, keller6
  oversight); abstract, summary paragraph and chronology updated.  (My first draft wrongly listed
  vc-exact_172 and aim-100-1-6-unsat-4 as solved by no solver; corrected before commit.)
- vc-exact_142 finder with cheaper partite nodes (--pflmode 2 / --pfl 0: 203 k nodes instead of 90 k in
  the 60 s finder probe): still no 1060-clique -> node cost is not the obstacle; the depth-first
  fail-first transversal search does not reach the solution (CliSAT's incremental order does).  Parked.
- Big vc-exact bounds (v28 600 s): 039 colour 2595 / incumbent 2579; 094 finder PROVES no 2123 (colour
  2123 not tight, needs a proof); 169 1696/1661; 142 1060/1040 (omega 1060).
- sor long stage finished (run_long30_sor.done).  Cores 15-20 now run the ph4 long stage:
  bench/run_long30_ph4.sh, v28 at 1800 s on its 25 unsolved final instances + keller6 (26 runs,
  logs/long30-ph4, marker run_long30_ph4.done).
- Ascending prefix finder re-tested with the whole budget (vc-exact_142, -t 900, --finder-share 0.9):
  1040 -> 1052 in 7 s, then one prefix step takes ~800 s (largest-first and colouring order alike).
  The steps are not uniformly easy for our transversal search -> definitively rejected, code removed.

## 2026-10-23 — Prompt 124

> What is the count of 1800s run now?

- 266 of 582 finished: main stage 172/463 (CliSAT DEG 35/98, COLOR 19/54, IncMC2 23/65, MoMC 22/58,
  ph1 32/88, ph2 30/65, ph3 11/35), sor 93/93 done, ph4 1/26; main ~14-15 h left, ph4 ~2-2.5 h.
- Campaign p30 started (bench/run_p30.sh, union 300 s, cores 21-44): with the 3x cheaper partite engine,
  revisit the entry rule: V_base (v28 = --partite 2), V_p1 (--partite 1), V_p1s1/V_p1s2 (+ --pslack 1/2;
  in phase 3 slack lost heavily, e.g. monoton-8 27 -> 87-140 s, with the old engine).
- p30 RESULT (union 300 s, base v28 121 / 5524 s): --partite 1: 121 / 6017 s (geo 1.056; dense random
  much worse, p_hat1000-2 40 -> 60, brock400_1 115 -> 184, ehi-90-315-92 -> TO); + --pslack 1: 122 /
  5605 (geo 1.054; p_hat1000-2 -> 94 s); + --pslack 2: 122 / 5514 (geo 1.036; mid-size vc-exact +1-5 s).
  All gain vc-exact_040 (300 -> 282 s) and ehi-90-315-92 (21 -> 9 s, slack variants).  Not adopted:
  the entry rule (MaxSAT first, partite at gap 0) stays.
- Root children in ascending order (doll-like top level, experiment, --race 0, 300 s): vc-exact_142,
  geometric-52 still TIMEOUT (1040 / 47), vc-exact_033 incumbent 1654 vs 1679, brock400_4 17 -> 109 s.
  The processing order alone is not CliSAT's advantage.  Rejected, reverted.
- Universal vertices of P (adjacent to all of P) per node, measured (120 s, --race 0): vc-exact_142 64.7
  of 2138, _039 1.4 of 5622, _033 0.2 of 3812, brock400_4 0.  Too few to matter (and they sit in low
  colour classes, not branched); complement-component decomposition likewise not pursued.  Reverted.
- PGO made reproducible (per-object profiles, committed pgo/*.gcda, byte-identical rebuild verified)
  and re-measured: training with default racing: brock400_4 -7 %, p_hat500-3 -4 %, rand-2-40-16 +1 %;
  training with --race 0: no gain at all (17.3 / 15.6 / 10.7 s = v28).  The first test's 6-13 % does
  not reproduce; the effect is within build-to-build and load noise.  DROPPED (targets and files removed).
- ph4 long stage (v28, 1800 s), 23/26 done: SOLVED brock800_3 855 s, brock800_4 671 s, rand-n900-p0.6
  1228 s, vc-exact_016 974 s, vc-exact_142 94 s (finder found the 1060-clique after 88 s),
  qcp-25-264-11 OPTIMUM 624 in 94 s (625 refuted in 2.3 s, slack finder found 624 after 83 s);
  TIMEOUT 2dc.2048, MANN_a81, keller6 (59), matr-del-9, monoton-9, p_hat1000-3, p_hat1500-3,
  qcp-20-187-10, qcp-25-264-03, rand-2-40-180 x2, rand-n1000-p0.6, rand-n300-p0.9, rand-n500-p0.8,
  vc-exact_039/094/169.
- The two 94 s solves are missed at 600 s only because the finder budget is 10 % of the limit (60 s).
  At 600 s, the finder gives up on 11 final instances: 10 of them time out anyway, only vc-exact_033
  is solved later (would pay ~+60 s).  Testing --finder-share 0.2 on these 11 (600 s, cores 21-31).
- --finder-share 0.2 on the 11 finder instances (600 s): vc-exact_142 TIMEOUT -> OPTIMUM 1060 in 94 s,
  qcp-25-264-11 TIMEOUT -> OPTIMUM 624 in 94 s (both solved by no solver within 600 s in the final
  campaign); vc-exact_033 100 -> 160 s; the other 8 time out as before.
- ADOPTED v29 = v28 + finder budget 20 % of the time limit (60 s without a limit; was 10 % / 30 s).
  Frozen bench/mcp-v29 (+ dbg); harness from a frozen tests copy (htests-v29, 4 x 100 graphs) running.
- ph4 long stage done (22:08): + p_hat1500-2 OPTIMUM 65 in 1593 s (MoMC 678, CliSAT DEG 748); rand-n800-p0.7,
  geometric-52 TIMEOUT.  v28 solves 7 of its 26 within 1800 s (-> 178 of 196 at 1800 s).
- Cores 15-20: ph3 (= v26) long stage started (bench/run_long30_ph3v26.sh, 31 pairs, prefix long30v26).
- Harness v29 (frozen copy): 4 x 100 graphs, 0 failures; tag v29.  ph4 column rerun with v29 (v28's kept as
  logs/final-ph4-v28, results/final-ph4-v28.csv).
- ph4 column with v29 (22:27-22:47): 173 solved (v28 171), 17361 s (18330), geo 0.981; new vc-exact_142
  94 s, qcp-25-264-11 94 s; nothing lost beyond noise.  Summary: ph4 173 / 64 first places, solved by
  none 21.  Report sec:ph4 (v27-v29), abstract, chronology, table caption updated.
- CORRECTION (my error, again of the same kind): vc-exact_142 WAS solved in the final campaign (CliSAT
  COLOR 74 s); the v29 entry above ("both solved by no solver") is wrong for it.  Solved by no other
  solver within 600 s and now by ph4: aim-100-6-0-sat-1/2/3, rand-2-50-23, qcp-25-264-11 (five).
  Report corrected.  Lesson: check every "solved by no solver" claim against the final CSVs.

## 2026-10-23 — Prompt 125

> I must stop this session now. I'll restart tomorrow.

- State saved.  Running at the stop (may not survive the session): main long stage bench/run_long30.sh
  (cores 5-14; ~214/463 done), ph3 = v26 long stage bench/run_long30_ph3v26.sh (cores 15-20).  Both are
  resumable (final_run.py skips finished logs): restart the same scripts if their .done markers are
  missing.  Current version v29 (tag), ph4 column = v29 (173 solved).

## 2026-10-24 — Prompt 126 (new session)

> I'll compact before we go on. Then you can resume. And if you are waiting for the 1800s results, then you should use 48 processes!

- Checked: both long runs died with the old session (no processes; main 236/463, v26 14/31; load ~4).
- To do after the compaction: restart the long stage with 48 jobs in all (cores 0-47; final_run.py is
  resumable): main pairs + ph3v26 pairs, e.g. main 40 jobs from core 0 and v26 8 jobs from core 40.

- 2026-10-24 (after compaction, prompt 126 carried out): both long stages restarted with 48 jobs in all —
  main long30 stage 40 jobs on cores 0-39, v26 stage 8 jobs on cores 40-47 (16 GB cap each, 950 GB free).
  `final_run.py` resumes from the finished pairs (main 236/463, v26 14/31). Expected wall time ~3 h.

## 2026-10-24 — Prompts 127-131

> I have two questions. Please explain me the --finder-share switch!

> Please explain me what was you doing yesterday that you called stress test, and run on core 0? (The
> one that caused extreme high load without actual work done.)

> Thanks. Please explain me also this racing probe!

> Please put both explanations you did to the technical report, if it is not there yet! One extra
> question: is there parallel running present, or it is still sequential?

> I mean the --finder-share and the racing probe explanation obviously, not the issue with the load.

- Explained in chat: the finder budget max(--race, F x limit) (60 s without a limit), its three
  outcomes and the v29 change 0.1 -> 0.2; the stress test (harness pinned to one core with xargs -P 48
  by default: 48 processes waiting on one core, load without work; see prompts 103-106); racing
  (configurations, learned estimate, t/s prediction, pscale, forked probes with slices
  0.25/0.25/0.5/1/1 x T/3, early commit, the winner continues).
- Report: these were described only historically (sec:race, sec:p4, sec:ph4).  New subsection
  sec:rootstage "The root stage in the current version: finder and racing" in "The program" (finder
  and --finder-share, root CSP probe, racing incl. fork mode, weak points, sequential execution) +
  a pipeline item; label sec:task added.  The load issue stays out (already in sec:summary as the v24 bug).
- Answer: mcp is sequential (one core, no threads); the forked probes exist only to stop/resume, one
  runs at a time; the task excluded a parallel solver.

## 2026-10-24 — Prompt 132

> please report on the progress!

- Interim 1800 s results reported (scratch CSVs).  Every instance another solver solves only at 1800 s
  is solved by v29 within 600 s, except rand-2-40-180-84-090-52: v26 1655 s, v28 (1800 s) and v29
  (600 s) time out.  Same racing winner (colour order, partite) in both; v28: 1.63 M nodes in 1788 s
  vs v26 6.9 M in 1644 s (4.5x slower per node); failed-vertex tests per partite subtree ~800 vs ~58.
- v26 long stage done 08:19.  Ablation on the freed cores 40-43 (v29, 1800 s): default, --pold,
  --psparse-off, --pstatic-try 0 (scratchpad r240/).  Total own processes 44.
- Ablation result (v29, 1800 s, rand-2-40-180): default, --psparse-off, --pstatic-try 0: OPTIMUM 40 in
  239 s -- the finder (budget 20 % = 360 s at 1800 s) finds the 40-clique at 226 s.  v28 at 1800 s had
  only 180 s, v29 at 600 s 120 s.  --pold: the old engine's finder does not finish in 360 s; TIMEOUT 39
  (6.9 M nodes, as v26 which finished at 1655 s with 180 s of finder).  So no regression at 1800 s; the
  new engine is the faster finder here.  Open: the search after a failed finder (v28 1.63 M nodes in
  1788 s vs old 6.9 M).  Second ablation with --csp-gap-off (no finder), same 4 variants, cores 40-43.

## 2026-10-24 — Prompts 133-134

> what is the count on running jobs?

- Correction: the main long stage is at 396/463 (my 435 counted other long30-* logs too); 40 running,
  27 queued, ~1-1.5 h left.  Own processes 44 (cores 0-43).

> There are no sor results listed, why? If you have pending jobs to do with sor, maybe you can utilize
> some remaining cores?

- sor's long stage finished 23 Oct 19:57 (sorlm 72 pairs: 21 solved; original sor 21 pairs: 0 solved).
  The 4 ehi instances were solved by the original sor at 600 s.  Pending: vc-exact_039/094, memory-out of
  the original sor at 150 GB, never run at 1800 s (at 700 GB: 300 s without memory-out, 22 Oct).
  Started bench/run_long30_sorbig.sh: 1800 s, one at a time, 700 GB cap, core 44 (950 GB free);
  memory watch kills sor below 150 GB available.

## 2026-10-24 — Prompt 135 (mid-turn)

> We need to note if the sor program solves some problem using extremely big memory (say more, than
> 16GB? need to be decided..), as it is not runable on a PC, and not exactly a fair comparision. Also,
> for any other program, were there extreme memory usage to your knowledge?

- Facts: every run of mcp, CliSAT, MoMC, IncMC2 (600 s and 1800 s) had a hard 16 GB address-space cap
  and none hit it (no CRASH in any of their CSVs); the pre-campaign check measured <= 0.31 GB peak on
  the two largest instances.  sor: sor-lowmem 52-59 GB in 60 s on those instances; at 600 s it had
  the 16 GB cap (27 memory-outs).  Runs with a 150 GB cap: original sor on those 27 at 600 s (4 ehi
  solved), the whole sor long stage (sor-lowmem 72 pairs, 21 solved; original sor 21, none solved).
  Now: vc-exact_094 at 700 GB cap holds 277 GB after 14 min.  No per-run peak RSS was recorded so far.
- Decision: threshold 16 GB (the cap of every other solver; an ordinary PC).  A sor result that needs
  more is marked as such and not counted as a solve in the common comparison (reported separately).
- final_run.py now records the solver's peak RSS (os.wait4, the wrappers exec the solver) in the #END
  line (maxrss_mb=...); tested.  bench/run_mem16.sh: the 25 sor solves made under the 150 GB cap
  rerun with the 16 GB cap (4 x sor 600 s, 21 x sor-lowmem 1800 s), 3 jobs cores 45-47, prefix mem16;
  more jobs once the main long stage frees cores.
- Profiling attempt of the rand-2-40-180 search failed (pgrep matched two PIDs, gdb got a wrong
  argument); the second ablation (finder off): v29 default/psparse-off/ptry0 TIMEOUT 38 with ~192 k
  partite subtrees in 1790 s; --pold OPTIMUM 40 in 1492 s with 811 k -- the new engine is ~5x slower per
  partite subtree on this instance (sparse mode and static trial are not the cause).  To profile.

## 2026-10-24 — Prompt 136

> Let's have the sor results as they came, but make a note of how many of those results used more,
> than 16GB of memory, so the reader may substract them in mind.

- Replaces my decision of prompt 135: sor's results stay in the tables as measured (150 GB / 700 GB caps
  included); the table notes say how many of sor's solves needed more than 16 GB (per time limit).
  The count comes from the mem16 reruns (a solve that fails under the 16 GB cap used more) plus the
  700 GB runs of vc-exact_039/094 (peak RSS recorded).

## 2026-10-24 — Prompt 137

> In the future I propose to run the bigmem sor with 16GB cap as well -- no other precautions needed as
> I see in such case, and only those which run with bigger memory change with more precaution. And one
> more idea: now you know which instances of the present list need more memory, you can reuse this
> information in the future!

- Rule (memory file updated): sor, also the original one, runs with the common 16 GB cap by default,
  no extra precautions; only deliberately bigger caps get few jobs + memory watch.
- bench/sor_memory.txt: per-instance memory needs of sor on the final list (sor-lowmem's 27 memory-outs
  at 16 GB; original sor: the 4 ehi fit in 5.9 GB; vc-exact_039/094 need > 150 GB); filled further from
  the mem16 reruns and the 700 GB run of vc-exact_039.

## 2026-10-24 — Prompt 138

> what is the count on running jobs?

- 09:47: main long stage 439/463 (24 running, none queued: 16 of its cores idle); sor 700 GB 1/2
  (vc-exact_094 TIMEOUT, _039 running); mem16 sor 4/4 (all solved, 5.9 GB), sor-lowmem 3/21 on 3 cores.
- final_run.py: FINAL_CORES (explicit core list).  The 3-job mem16 runner stopped by PID (3 partial logs
  removed) and restarted as bench/run_mem16b.sh: 18 jobs on the 18 free cores.  Own processes: 43.

## 2026-10-24 — Prompts 139-140

> what is the count on running jobs?

- 10:00: main 454/463, sor 700 GB 1/2, mem16 sor-lowmem 13/21: all 13 solve again under 16 GB with
  51-297 MB peak (+ 4 ehi at 5.9 GB): 17 of the 25 big-cap solves fit in 16 GB so far.

> I'll be away for an hour or two. The sandbox stays on. You can proceed without my interaction, or if
> you have any questions please ask me now!

- No questions.  Plan: (1) finish the 1800 s data: CSVs, summary table + cactus to 1800 s with the
  sor > 16 GB note, report text; (2) profile the new partite engine's slowdown on rand-2-40-180
  (finder off: 5x slower per partite subtree than --pold), fix if clear, harness + campaign check.

## 2026-10-24 — autonomous work (user away, prompt 140)

- Main long stage done 10:07; sor 700 GB stage done 10:13: vc-exact_039 and _094 TIMEOUT at 1800 s.
- mem16 done 10:14: ALL 25 sor solves made with the 150 GB cap succeed again under 16 GB (peak <= 5.9 GB,
  times within a few %).  So no sor result depends on more than 16 GB; bench/sor_memory.txt updated.
  mktex_summary.py: SUMMARY_CAP=1800 mode (summary1800.tex, cactus1800.tex; ph3 = v26 long runs, ph4 =
  v29 long runs) and a memory note in both captions (count of sor solves needing > 16 GB, from mem16).
- ph4 at 1800 s must be v29 (long30-ph4 was v28): bench/run_long30_ph4v29.sh, 23 pairs, cores 12-34,
  prefix long30v29, started 10:11.
- rand-2-40-180 slowdown, profiled (gdb, 60 samples): 92 % in building the local adjacency matrix of
  partite_run; almost every subtree then dies at its root by AC (192 427 of 192 430).  Fix: AC sweep
  on the working-graph rows BEFORE the layout (--ppre 1: one sweep; 2: to the fixpoint; --ppre-off =
  v29).  60 s, finder off, colour order: partite subtrees v29 29.5 k, --ppre 1 50.5 k, --ppre 2 58.5 k,
  --pold 61 k.  Candidate v30 = v29 + --ppre 2 (bench/mcp-v30c).  Harness (frozen htests-v30, 4 x 200,
  new configs --ppre-off/1/2) running, 20 jobs.
- v29 1800 s stage done 10:41: 6 of 23 solved (brock800_3 855, brock800_4 682, p_hat1500-2 1592,
  rand-2-40-180-84-090-52 241 by the finder, rand-n900-p0.6 1227, vc-exact_016 944 s).
- 1800 s table (tables/summary1800.tex, cactus1800.tex; report sec:summary paragraph "1800 s"): ph4 179,
  ph3 173, COLOR 152, MoMC 144, ph2 140, IncMC2 140, sor 122, ph1 117, DEG 104 of 196; none 14.  ph4 misses
  3 that a reference solves (geometric-52; vc-exact_039/169 by COLOR 751/721 s); 22 solved by ph4 and no
  reference (script-checked: 15 evil-big, qcp-20-187-02, qcp-25-264-07/11, qwh-25-235-2, aim-100-6-0-sat-2,
  rand-2-40-180-52, rand-n900-p0.6).  Memory note in both captions: 0 sor solves need > 16 GB.
- Harness v30c (frozen htests-v30, plain/LATIN/MULTI/DENSE x 200, 20 jobs): 0 failures.
- v30c (--ppre 2) on the 196 final instances, 600 s, cores 0-23: 173 solved = v29; total 17361 -> 17397 s,
  geo 1.001; slower: qcp-25-264-11 93.9 -> 119.5 s (identical tree: the finder's partite_run at the root
  pays a whole-graph sweep), vc-exact_172 48 -> 56, qcp-15-120-13 9.4 -> 11.7.  Permuted copies (p31,
  120 s, one binary): --ppre 1 = base (914 vs 915 s), --ppre 2 915 -> 983 s: p1_rand-2-27-27 22.8 -> 82.9
  (racing near-tie 90.3 vs 88.4 s flipped, as in the v28 trial), rand-2-40-19 16.5 -> 24.8.
- v30d: the sweep only below the root (csize > 0): qcp-25-264-11 92.9 s.  Rerun: 196 instances (v30d,
  cores 0-23) + permuted (p31b, Z2_base/Z2_pre2, cores 24-47).
- v30d results: 196 instances 600 s: 173 = v29, total 17361 -> 17354 s, geo 1.000 (largest differences
  2dc.1024 18.6 -> 16.1, ehi-90-315-92 20.8 -> 18.1, evil-N750 10.4 -> 13.1); permuted 120 s: 915 -> 914 s,
  geo 0.999, no loss.  Neutral at 600 s; the gain is the partite search on rand-2-40-180-type instances
  (2x subtrees per second).  Decision: adopt as v30 after the harness of its own debug build (running,
  frozen htests-v30d) and a 1800 s finder-off run on rand-2-40-180 (v29: TIMEOUT 38; --pold 1492 s).
- Harness v30d (frozen htests-v30d, 4 x 200): 0 failures.  rand-2-40-180 finder off, 1800 s: v30d
  OPTIMUM 40 in 1414 s (v29 TIMEOUT 38, --pold 1492 s); 808 662 of 810 985 partite subtrees end in the
  sweep.  (My waiter hung: `pgrep -f` matched its own shell -- the known trap; killed by PID.)
- ADOPTED v30 = v29 + AC sweep on the working-graph rows before a partite subtree's local layout, to the
  fixpoint, not at the root (--ppre 2; --ppre-off = v29).  Frozen bench/mcp-v30, bench/mcp-dbg-v30; tag
  v30.  ph4 column = v30 (results/final-ph4.csv = the v30d campaign, v29's kept as final-ph4-v29.csv).
  v30 at 1800 s on its 23 unsolved (bench/run_long30_ph4v30.sh, cores 12-34, prefix long30v30), started 12:10.

## 2026-10-24 — Prompt 141

> OK, while that is running, maybe we can do two things. One: start to extend the running time. I think
> ~4h, 15000 seconds can be a good next step. I thing ph1/2/3 is not worth to measure further, and ph4 is
> not ready yet, so let's postpone that. You can start measuring the competitors! I propose using two ~10
> cpu banches, so using using 20 cou-s, I think that is available now. The two benches I think better,
> because if we need stop one, the other will run on.

- Long stage 15000 s for the references only, on every pair unsolved at 1800 s: CliSAT DEG 92, COLOR
  44, MoMC 52, IncMC2 56, sor-lowmem 51, original sor 21 (where sor-lowmem ran out of memory); skipped
  vc-exact_039/094 for sor (needs > 150 GB, bench/sor_memory.txt).  316 pairs shuffled (seed 7) into two
  benches of 158 (bench/run_long4h_A.sh cores 0-9, run_long4h_B.sh cores 35-44), 10 jobs each, 16 GB cap
  for all (sor too, prompt 137), resumable, prefix long4h.  Started 12:23.  Worst case (all time out)
  316 x 15000 s / 20 = ~66 h per bench pair, i.e. ~2.7 days.

## 2026-10-24 — Prompt 142

> The second is to trim the technical report somehow. Now there are two different section of ph4
> results, and description for example about how sor memory runs went on. The main goal of the technical
> report is to show the results, and the background of those. The memory question of sor is neither.
> Please comb through the technical report with this perspective. As for the cactus plot, let's use
> colors consistently. sor is grey: OK; IncMC2 and MOMC are from the same author: let it be green; the
> two CliSAT: let them be blue shades; and ph 1/2/3/4 let be shades of red. And oviously continue
> developing ph4 on the free cores.

- Cactus colours by family (mktex_summary.py): mcp ph1-4 red shades (ph4 darkest, solid), CliSAT
  blue (DEG dashed), MoMC/IncMC2 green (IncMC2 dashed), sor grey.
- Report trimmed (copy of the previous version in the scratchpad): new abstract (current results only);
  process narration removed or reduced to the technical fact (sources-checking story, harness CSV
  race, racing history, protocol paragraphs of phase 3, commissioner/developer episodes, time-limit
  bug story, reference-run memory story, bug-found-by-measurement, keller6 omission, "tools that
  failed"); phase-4 results merged into one paragraph (development campaigns + the 8 new solves),
  the all-solver numbers only in sec:summary; sor memory reduced to one sentence + caption note; the
  self-evaluation moved to the appendix.  Refs/cites/braces checked; clique numbers agree on all 182
  instances solved by anyone in any result file.

## 2026-10-24 — Prompts 143-145

> [interrupted a tool call]  I think the v30 1800s did not finished properly, you may killed the last
> ones arount 25 minutes..

- Checked: all 23 v30 1800 s runs ended with their result line (timeouts at 1800.0-1801.7 s, runner
  done 12:40:14); my kill matched only "mcp-v30 -t 300 " (the 15 PIDs of the 8 test jobs and their
  probe children).  v30 at 1800 s: brock800_4 670, vc-exact_016 837, brock800_3 852, rand-n900-p0.6
  1233, p_hat1500-2 1596, rand-2-40-180-52 239 s; 17 timeouts (as v29).
- MY ERROR: the geometric-52 ablation was first pinned to cores 36-43 = bench B of the 15000 s stage;
  killed within ~1 min.  The 8 bench-B runs concerned: bench/long4h_overlap.txt (rerun if a timeout
  could be affected; solve times possibly up to ~1 min long).

> OK, go on then. The shell asked me if I OK some rm -f script and I refused. There was an option to
> make it more safe, use that!

- No deletions: every experiment writes into a new directory (geo52b).  Ablation restarted on cores
  12-19 (free after the v30 stage), 300 s, 8 variants (finder off; partite on/off; orders deg/col/mis;
  failed literals off).
- geometric-50-20-d4-75-52 (solved by CliSAT COLOR 4.7 s, IncMC2 11 s, MoMC 15 s with 22 963 nodes;
  mcp TIMEOUT 47, omega 49): ablation (finder off, partite on/off, orders, fl off; 300 s): all TIMEOUT
  47/48 with 23-51 M nodes.  k-mode: -k 50 NONE in 28 s, but -k 48/-k 49 not found in 120 s; tabu (any
  time) stops at 48.  So the gap is FINDING 49, not the bound.  MoMC's log shows its MaxIndSet order
  (50 sets = the 50 CSP variables) and an incremental search set by set (Russian dolls).
- New experimental option --root-doll (search.cpp search_doll; own implementation of Russian dolls
  over blocks = maximal independent runs of the vertex order, i.e. its colour classes): omega of each
  prefix is c or c+1; per block vertex one search with incumbent c stopping at the first (c+1)-clique;
  inside, a candidate set whose last vertex is in block b is bounded by doll_c[b].  --doll-rev: blocks
  from the last.  First run (colour order, 30 s): prefixes up to 47 blocks settled in 25 s.  Six 300 s
  runs (col/mis/deg x forward/reverse) on cores 12-17.

## 2026-10-24 — Prompts 146-147

> which three finished early by solving their instance?

- Correction: none solved.  The three are original-sor runs that hit the 16 GB cap (bad_alloc after
  15-19 s): qwh-25-235-2, vc-exact_142, qcp-25-264-11.

> Then you did not use the saved memory info for the sor!

- Right: sor_memory.txt says sor-lowmem fails under 16 GB on these 27 instances, so the original sor
  (unbounded arrays) must fail too; I only skipped the two "> 150 GB" ones and queued 21 hopeless
  original-sor runs under 16 GB.  Cost ~15-20 s each (~6 core-minutes); not removed now (would restart
  both benches and lose 20 running jobs).  Rule added to sor_memory.txt and the memory file.
- Doll runs on geometric-52 (300 s): best is --order-mis 2 --doll-rev: 48 of 50 blocks settled in 2.2 s
  (omega 48), then the step for block 1 (49) stalls; partite off is worse; the doll bound never prunes
  here (every prefix grows by one, so the colouring bound is as strong).  MoMC finds 49 inside set 1
  after ~6000 branches (its MaxSAT-filtered branching on a satisfiable CSP of 48 classes; our partite
  CSP search does not find it).  Within-block vertex order now follows the block direction.
- Stopped single-instance tuning (prompt 87): campaign p32 asks whether --root-doll helps anywhere:
  35 final instances v30 leaves unsolved or needs > 60 s for, 600 s, base vs doll(col) vs
  doll(mis, reverse), cores 18-34 (bench/run_p32.sh, binary mcp-doll3).

## 2026-10-24 — Prompts 148-149

> what is the count on running jobs?
> I'll be away again for couple of hours, the session remains open. Go on alone!

- 13:32: 37 jobs (bench A 3/158, B 2/158 done -- sor memory-outs; p32 base 35/35, doll-col 10/35).
- Plan while away: evaluate p32; continue phase-4 development on free cores (<= 48 in all, 15000 s
  benches untouched on 0-9 and 35-44).
- p32 result (35 hard final instances, 600 s): base 14 solved / 15102 s; doll(col) 11 / 16953; doll(mis,
  rev) 11 / 17177.  Doll wins only on CSP-type instances: rand-2-40-180-52 59 s (doll col; base TIMEOUT;
  all the time in the LAST block, 49 of 59 s), rand-2-40-19-09 106 -> 56 s, vc-exact_040 477 -> 309 s
  (mis,rev); geometric-52 588/432 s there was the FINDER (--race 0 gives it unlimited time: 50 refuted
  347 s, slack 49 found +238 s), not the doll.  Not adopted: worse in general, and a block-linear progress
  estimate cannot race it (all time in the last block).  --root-doll stays an experimental option.
- Next: sequential (MCS) root on p_hat (its old advantage there) as a possible racing slot: 4 instances x
  {default, --root-seq, --root-seq --race 0 --order deg}, 300 s, cores 18-29.
- --root-seq (300 s): p_hat700-3 203 -> 164 s (155 with --order deg fixed), C250.9 217 -> 204-213 s,
  p_hat1000-3/1500-2 TIMEOUT either way.  Frontier check: --root-seq --race 0 --order deg at 1800 s on 12
  dense instances (p_hat1500-2/1000-3/1500-3, brock800_3/4, rand-n*), cores 18-29, started 14:09.
- Finder after a "none" proof (all final logs): long proofs that starve the slack step: geometric-52
  (50 refuted in 346 s of 360 s at 1800 s; slack 49 needs 238 s), qcp-20-187-10 (400 refuted in 104 s;
  slack 399 ended unfinished).  Candidate v31: --finder-extend (default on): after a "none" the next slack
  step gets at least the time that proof took (bounded by the deadline; at most doubles the finder's
  share).  mcp-v31c; tests: geometric-52 and qcp-20-187-10 at 600 and 1800 s, cores 30-33.
- --root-seq --race 0 --order deg at 1800 s: p_hat1500-2 1596 -> 960 s (MoMC 678), brock800_3 852 -> 912,
  brock800_4 670 -> 747, rand-n900-p0.6 1233 -> 1226, rand-n800-p0.6 385 -> 372, rand-n500-p0.7 243 ->
  231; p_hat1000-3/1500-3, rand-n1000-p0.6/300-p0.9/500-p0.8/800-p0.7 TIMEOUT either way.
  p33: --root-seq with racing on the 35 hard instances (600 s), vs p32's D_base, cores 18-29.
- Candidate v31 finder extension, tests: geometric-52 at 1800 s OPTIMUM 49 in 590 s (50 refuted 348 s,
  49 found by the slack step at 587 s; was TIMEOUT 47); at 600 s unchanged (the refutation alone needs
  347 s); qcp-20-187-10 TIMEOUT either way (+85 s of finder at 600 s).  Check on the 15 final instances
  where the finder proves "none" (only they can change): bench/run_v31c.sh, 600 s, 10 cores.
- p33 (--root-seq globally, racing on, 35 hard, 600 s): 14 -> 13 solved, geo 1.001; rand-2-40-19-09
  106 -> 37 s, p_hat700-3 203 -> 164, but rand-2-50-23 171 s -> TIMEOUT: with the sequential root the
  race used the uniform estimate, which said 0 % for the partite probes -> wrong winner.  Fix (v31d): the
  sequential root pushes its children into the learned estimator (features: child candidate-set size,
  bound ub); the uniform share is used only for --root-doll.  Retest on 4 instances, cores 18-21.
- v31c on the 15 finals where the finder proves "none" (600 s): all within 0.2 s of v30 -> neutral at
  600 s; gain geometric-52 at 1800 s.
- --root-seq with the learned estimator (v31d): rand-2-50-23 still lost (near-tie flip, probe 3 2.9e4
  vs probe 0 3.7e4 s predicted; the sequential root changes the CSP probes' trees too).  v31e adds
  --root-seq-deg: sequential root only for the degeneracy order (where the p_hat gain comes from).
  p34 = --root-seq-deg on the 35 hard, 600 s, cores 18-34; harness of the v31 debug build (new
  configs: root-seq(-deg), root-doll(+rev, no-heur), finder-extend-off), frozen htests-v31b, 10 jobs.

## 2026-10-24 — Prompt 150

> what is the count on running jobs? add who solved and what also please.

- 16:10: 20 jobs (benches only).  15000 s stage solved so far: CliSAT DEG rand-n1000-p0.6 6295 s; IncMC2
  rand-n1000-p0.6 7297 s, aim-50-2-0-unsat-2 5495 s, evil-N200-p98-s3m25x8 13596 s; sor-lowmem
  rand-n1000-p0.6 6806 s, rand-n900-p0.6 3530 s, brock800_3 8029 s; MoMC aim-50-2-0-unsat-4 2276 s;
  original sor: 3 memory-outs.  Five of these are bench-B runs of long4h_overlap.txt (<= ~1 min shared).
- BUG (parser): IncMC2's branch counter overflowed (negative) -> final_csv.py recorded CRASH; regex now
  accepts '-?\d+'; no earlier log had a negative counter.
- BUG (experimental doll root): harness v31b 662 failures, all '--root-doll --race 0 --no-heur' in
  k-mode (the doll's restore of the heuristic incumbent overwrote the k-clique).  Doll limited to max mode
  (k-mode uses the colouring root).  (A first fix attempt disabled the doll altogether; caught before use,
  harness run stopped by PID, restarted as htests-v31d.)
- p34 (--root-seq-deg, 35 hard, 600 s): 14 -> 13; p_hat700-3 203 -> 156 s, but vc-exact_033 161 s ->
  TIMEOUT: with the sequential root the degeneracy probes report 1.6 % after 0.03 s (fast first children)
  and win the race wrongly.  Neither --root-seq nor --root-doll adopted; both stay options.
- Harness v31 (frozen htests-v31d, plain/LATIN/MULTI/DENSE x 200, configs incl. root-seq(-deg), root-doll
  (+rev, +no-heur), finder-extend-off): 0 failures.
- ADOPTED v31 = v30 + --finder-extend (default on: after a proof of "none" the finder's next slack step
  gets at least that proof's time).  Options added, off by default: --root-doll (+--doll-rev; max mode
  only), --root-seq-deg; the sequential root feeds the learned estimator.  Frozen bench/mcp-v31 (+dbg),
  tag v31.  Default behaviour differs from v30 only after a finder "none": ph4 column = v30's results
  with those runs redone by the frozen v31 (600 s: 15 instances, bench/run_v31_600.sh, cores 17-26;
  1800 s: 5 instances, bench/run_long30_ph4v31.sh, cores 12-16).
- v31 reruns (frozen binary, standard runner): 600 s, 15 affected instances: all as v30 (MANN_a81,
  qcp-20-187-10, vc-exact_094 TIMEOUT); 1800 s, 5 affected: geometric-52 OPTIMUM 590 s, the other 4
  TIMEOUT.  ph4 = v31: results/final-ph4.csv = v30 rows with the 15 replaced (v30's kept as
  final-ph4-v30.csv); 1800 s adds long30v31-ph4.  Tables: 600 s ph4 173/64 (unchanged); 1800 s ph4
  180/69, misses only vc-exact_039/169 (CliSAT COLOR 751/721 s), 22 ph4-only, 14 by none.  Report:
  abstract, rootstage (finder extension), sec:ph4 (v31 paragraph; doll and sequential root as options),
  summary 1800 paragraph, chronology.
- vc-exact_039/169 (the two 1800 s gaps; CliSAT COLOR 751/721 s): again a FINDING problem.  omega(169) =
  1696 = the colour bound (finding it certifies at once); omega(039) = 2595; mcp stays at 1661 / 2579.
  Complements very sparse (039: n 6795, ~11.5 k complement edges).  Tabu (30 s): 1677 / 2549.
- New: complement ILS (heur.cpp ils_complement; ARW 2012 idea -- free insertions, (1,2)-swaps, random
  forced insertions; own code) on adjacency lists of the complement, only when the complement average
  degree <= 32 (--ils-dmax); --ils T (default 5 s), --ils-slack.  30-60 s: 1689-1692 / 2588-2590 (slack
  0..8 all similar; plateau).  Candidate v32c (--ils 5) on the 45 vc-exact finals at 600 s vs v31
  (bench/run_v32c.sh, cores 10-33).
- ILS variants: perturbation near the solution (--ils-near 1/2) worse (1687-1688 / 2581-2582).
- NuMVC on the complement (--ils-mode 1; heur.cpp numvc_complement; Cai et al. JAIR 2013 idea, own code):
  20 s 1692 on 169; 150 s: 039 2593 (omega 2595), 169 1695 -- the run stopped early by a loop-condition
  bug (tested the target, not the best; exited when the target reached the bound), fixed.
- v32c (ILS mode 0, 5 s) on the 45 vc-exact finals at 600 s: 41 = 41 solved, every easy instance +5 s
  (the ILS cannot improve there but spends its budget), nothing new.  Fixed budgets are wrong: needs a
  stall stop (and NuMVC).  Full 600 s run of vc-exact_169 with NuMVC 300 s running on core 34.
- vc-exact_169 with NuMVC 300 s + search (600 s): incumbent 1661 -> 1690 (11 s), 1693 (35 s), 1695
  (128 s); 1696 not found, TIMEOUT 1695.  039: 2593 in 150 s.  Decision: complement ILS / NuMVC stay
  options, OFF by default (--ils 0): no measured gain on the finals, a fixed budget only costs; default
  behaviour = v31 (keller5 identical: 20653 nodes).  Report: "kept as options" paragraph + two
  references (from memory).  Harness configs --ils 0.05 (+ mode 1, dmax 1000 so the dense test graphs
  use it); harness htests-v32 running (20 jobs).
- Harness htests-v32 (4 x 200, with the --ils configs): 0 failures.
- Sequential root, structural trigger: degree coefficient of variation: p_hat 0.10-0.29; C250.9 0.021,
  brock800 0.026, rand-n 0.03, keller5 0.035, san1000 0.056, vc-exact_033 0.001, rand-2-50-23 0.025.
  New --root-seq-auto (rootseq 4; candidate v32s): the sequential root in the degeneracy-order probes iff
  degree cv >= 0.08 (--seq-cv).  Scanning the cv of all 196 finals (core 45).
- Degree cv >= 0.08 on the 196 finals: the 12 p_hat and 2dc.1024 (0.126) / 2dc.2048 (0.087); all others
  <= 0.062.  v32s (--root-seq-auto) on those 14, 600 s: sum 2693 -> 2641 s; p_hat1000-2 40 -> 25,
  p_hat700-3 204 -> 156, p_hat500-3 16 -> 13; 2dc.1024 16 -> 30 (race: seq-root probe predicted 8.9 s,
  took 30).  Frontier check at 1800 s on p_hat1500-2/1000-3/1500-3, 2dc.2048 (cores 10-13).
- --root-seq-auto at 1800 s with racing: p_hat1500-2 1596 -> 957 s (MoMC 678); p_hat1000-3/1500-3,
  2dc.2048 TIMEOUT as v31.  Decision: candidate v32 = v31 + --root-seq-auto as DEFAULT (opt_rootseq 4;
  --root-colour restores the colouring root): +640 s gain on a frontier instance vs +14 s on 2dc.1024;
  only the 14 instances with degree cv >= 0.08 can change.  Harness (htests-v32b; new configs
  --root-colour, --root-seq-auto --seq-cv 0 [+ race 0, deg, no-heur]) running.
- Harness v32 (htests-v32b, 4 x 200, configs incl. root-colour / root-seq-auto with cv 0): 0 failures.
- ADOPTED v32 = v31 + --root-seq-auto by default.  Frozen bench/mcp-v32 (+dbg), tag v32.  ph4 column:
  v31's results with the 14 cv >= 0.08 instances from the v32s runs (same logic, option given
  explicitly; v31's kept as final-ph4-v31.csv); 1800 s adds long30v32s.  Tables: 600 s ph4 173 solved /
  63 first places (64: 2dc.1024 lost to CliSAT DEG); 1800 s 180 / 68.  Report updated (abstract,
  rootstage, sec:ph4 v32 paragraph, summary, chronology).

## 2026-10-24 — Prompts 151-152

> what is the count on running jobs?

- 20:52: 20 jobs (benches only), A 24/158, B 27/158; 28 cores free.

> Seeing errors pop out, note down, that you must do an extensive testing on the final program including
> all switches, etc!

- Recorded as a MANDATORY task at the top of TODO.md and in memory: before the final program is declared,
  every switch (alone and in interacting combinations, extreme values, max and k-mode, all generators,
  debug build with proof checker, mutation tests, real instances with known omega), plus an
  option-to-test coverage list with the gaps closed.

## 2026-10-24 — Prompts 153-155 (153 = /compact)

> Now, in the beginning of phase 4 I asked you to think over HARD on novel ideas. I have a feeling, that yhis task was not well completed. You are again chasing after particular instances to improve runtimes a bit. But your taks is to find a relly good maximum clique program for hard instances. Stop chasing instances one by one. Use much more time for thinking over if you can have really novel ideas. And by novel I mean outside those, which are in the literature on this question. I want you to use much more time on thinking and reasoning on this, If you need, reread the literature or/and the JUORNAL. The taks in this final phase is to find novel ideas. First take your time, and jusy make a list of possible candidates. Think hard and as long as needed!

> And don't be limited by the instances! Obviously the goal is to solve any graph problem, not just these instances.

- Admitted: phase 4 drifted into instance-level tuning (v28-v32 are per-family fixes).
- Candidate list of novel ideas only (no code), given in the conversation; each with closest known work, why it could
  change the proof size, and a cheap first measurement deciding whether to build it.  Novelty: not in our
  literature notes (doc/literature/clique/notes-*.md); three quick web searches (pivot/excluded-set + colouring
  B&B, minrank/Haemers bound in B&B, CEGAR for clique) found nothing; the user judges novelty.
  N1 maximality propagation (excluded set X + pivot sets as must-hit clauses: prune, force, choose smallest branching
     hitting set; maximality clauses in the MaxSAT step); N2 rank (min-rank / Haemers) bounds generalising colouring;
  N3 CEGAR over quotient (homomorphic-image) graphs; N4 learned dead edges (binary nogoods from restarts / probes /
  k-steps) deleted from the matrix -> tighter colourings; N5 subproblem memo by canonical form (local isomorphism);
  N6 exact omega lookup tables for vertex blocks as a bound component; N7 predicted-cost choice among valid
  branching sets; N8 bit-sliced batch evaluation of siblings.  Not novel but untried: co-component decomposition
  in the tree (Campos et al.), edge colour index, VC branch-and-reduce engine for sparse complements, parallel layer.

## 2026-10-24 — Prompt 156

> Perfect, that is wat I wanted in the first place. By novel I ment not novel to anyone, but outside your focus for so far, so all these are good candidates. Still, no parallel program please. Note these down, so not to forget them! And start working on them. The policy stays: it is you, who must decide on the course of the work, I will not tell anything on it.

- Candidates N1-N8 recorded at the top of TODO.md (phase 4b block) and in memory; parallel layer excluded.
- Order decided: N1 first (sound, cheap to measure, any graph), then offline studies N2/N3, then N4-N6.
- N1 maximality propagation, measured (--mhit 1/2, new option; must-hit sets D_x = P \ N(x) of finished
  vertices passed down, compressed at compaction; harness configs added).  Fixed config --race 0, 300 s:
  p_hat500-3 806 843 children, 0 pruned; p_hat700-3 7.8 M, 0; sanr400_0.7 11.5 M, 10; brock800_4 59 M, 1;
  keller5 98 610, 408 (0.4 %); MANN_a45 0.  Must-hit singletons: about 0.  Smallest pivot set {u} + P\N(u)
  smaller than the colour branching set at 0.7-4 % of the branching nodes only.  Reason: colouring+MaxSAT
  closes nodes while |P| is still about twice the need, where an excluded vertex adjacent to all of P (or
  all but one) is improbable.  N1 REJECTED (option kept, off).
- New analysis tool: --dump-nodes F K (every K-th branching node: kmin, colours, branching count, C, P;
  "S id size" when its subtree is finished); tools/nodes/{oracle,spec,cert,rootcert,depth}.py.
- Oracle (exact omega(P) by mcp, theta by SCS) at sampled branching nodes: theta CLOSES almost every one,
  margins 3-12 (rand-n500-p0.6 depth 3: kmin 15, colours 19, omega 10-11, theta 10.0-12.7; p_hat500-3
  depth 3: kmin 48, colours 54, theta 39-43, omega 36-41; keller5 depth 7: kmin 21, theta 16.4-17.6).
  -> N9 (new): cheap theta-dual certificates, omega(G[P]) <= lambda_max(J + Y), Y on the non-edges.
  * one-parameter J - x*Abar (Hoffman type): 16-19, no better than colouring (irregular degrees).
  * first-order (smoothed lambda_max + Nesterov): below kmin after 60-270 iterations; the parent's
    certificate restricted to each child (interlacing) closed 369/369 children at depth 3-4.
  * one certificate for the whole graph restricted to deep nodes: useless (21-27).
  * per-depth subtree sizes (dump with S lines): rand-n500-p0.6 depth 2 mean 96 nodes, depth 3 6.8;
    p_hat500-3 depth 2 38, depth 3 4.2.  theta closes nodes 1-2 levels before colouring+MaxSAT, but
    there the subtrees cost <= 0.3-0.6 ms, a certificate >= 10^4 node-equivalents even in C; at depth 1
    (large subtrees) theta does not close.  The trees on dense random graphs are breadth-dominated.
    N9 REJECTED for dense random graphs; structured instances being checked (keller6, 2dc.2048,
    monoton-9, matr-del-9 dumps).
- N9 on structured instances (300 s dumps, certificates 400 iterations, 3 nodes per depth): theta closes
  at the depth where subtrees are already small -- keller6 depth 16 (2/3; mean subtree 27), monoton-9
  depth 6-7 (subtrees 12-85; depth 5 with 2612: 1/3), matr-del-9 depth 8 (20), 2dc.2048 depth 6 (15),
  keller5 depth 5 (18); none at the shallower depths with subtrees of 100s-1000s.  Root theta (first-order,
  certified lambda_max): matr-del-9 54.09 (omega >= 52), monoton-9 35.8 (28), 2dc.1024 20.3 (16): settles
  nothing.  General pattern on every family: theta is 1-2 levels ahead of colouring+MaxSAT, while subtrees
  grow ~5-10x per level and a certificate costs 250-400 eigendecompositions.  N9 REJECTED.
- N5 analysis option --iso-stat L H (canonical-form hashes of G[P] at depths L..H, repeats counted);
  sym_canon_hash() in sym.cpp (nauty canonical labelling, not counted against --sym-cap).
- N5 measured (--iso-stat, 300 s): repeats of canonical forms among visited subproblems: keller6 depths
  8-16 36 910 / 260 489 (14 %), keller5 0.8 %, monoton-9 0.4 %, 2dc.1024 0.2 %, 2dc.2048 ~0, matr-del-9 0,
  MANN_a81 (few nodes) 0.  A nauty call ~1 ms (~70 nodes).  N5 REJECTED (gain <= 14 %, keller6 only).
- N6 offline (tools/nodes/blocks.py; colour classes grouped into blocks of <= 16 vertices, exact omega per
  block): sum 17.30 vs 17.77 colours (rand-n500-p0.6), 55.8 vs 56.2 (p_hat500-3).  N6 REJECTED.
- Side finding (tools/nodes/altcol.py): at mcp's branching nodes a greedy colouring in degree order or
  DSATUR is below kmin at 64 % (monoton-9), 56 % (matr-del-9), 68 % (2dc.2048) of the nodes, 6 % keller6,
  0-4 % on random-like graphs; these nodes carry 14-24 % of the subtree work (mostly near-leaf).  A tuning
  item (colouring order on structured graphs), worth <= ~25 %, not a new direction.
- Co-components of G[P] at branching nodes (tools/nodes/cocomp.py): 0 splits on random-like graphs,
  monoton-9 2/663, 2dc.2048 6/328, keller6 155/2821 (second part 3-6 vertices).  Negligible.
- N3 feasibility (tools/nodes/twins.py): non-adjacent pairs with near-equal neighbourhoods (merge keeps
  omega): none (min symmetric difference 7 matr-del-9, 16 monoton-9, 28 2dc.2048, 168 keller6, 291
  p_hat1500-3); only MANN_a81 (Steiner structure, 3240 pairs differ by 2).  N3 REJECTED.
- N4 nogoods from the finder's restarts (--pnogood: values refuted at the root of a restart run are
  removed from the classes of later runs; --pnogood2: also pairs refuted below exactly one positive decision
  (no unused-class decision above) -> edge deleted in a private adjacency copy used by later runs (PA)).
  Unary/binary nogood recording from restarts is a CP technique (Lecoutre et al. 2007); the clique-specific
  part is that a binary nogood is an edge deletion, which strengthens the arc consistency of later runs.
  1800 s single runs (same binary): geometric-50-20-d4-75-52 refutation of 50: base gives up at the 360 s
  finder budget (4095 runs), unary 36 s (511 runs, 14 values), then 49 found by the slack finder: OPTIMUM
  in 117 s (v31: 590 s at 1800 s).  qcp-20-187-10 refutation of 400: base 103 s, unary 42 s, binary 22 s.
  qcp-15-120-13 9.5 -> 9.2 -> 9.0 s; qwh-25-235-2 26.3 / 26.3 / 29.2 s; qcp-25-264-11 and vc-exact_142
  (finding, not refuting) unchanged; qcp-25-264-03 no deletions.
  Campaign n4c (bench/run_n4c.sh): the 21 final instances with > 1 restart run, 600 s, both variants.
- Slips: (1) the --iso-stat runs were pinned to cores 30-36, overlapping bench B on 35-36 for ~5 min
  (recorded in bench/long4h_overlap.txt: incmc2 vc-exact_172, clisat-o1 rand-2-50-23-587-230-29); rule
  noted in memory (free cores during the 15000 s stage: 10-34, 45-47).  (2) mcp-dbg relinked in place
  twice while the harness ran: 145 empty-output "failures" on seeds 1007, 1014, 1049-1052 (artifacts, to
  rerun); debug builds for a running harness go to a separate file from now on.
- N2 probe (tools/nodes/rank2.py): rank over GF(2) of I + Abar (zero on edges, unit diagonal; the trivial
  member of the Haemers family): monoton-7 121 (omega ~19), MANN_a27 169 (126), keller5 495 (27), matr-del-8/9,
  hamming8-4, johnson16-2-4, 2dc.1024 ~ n.  A useful M needs a min-rank search (NP-hard), and even then
  faces the node economics measured for theta.  N2 REJECTED.

## 2026-10-24 — Prompt 157 (mid-turn)

> you certainly started some processes on the same core!

- Audit (~23:05): pinned campaign jobs one per core (pairs on one core = racing parent asleep + its probe);
  bench cores 0-9 / 35-44 one running solver each, SMT siblings (c+96) idle.  Confirmed slips: the --iso-stat
  runs on cores 35-36 (21:42-21:47, recorded in bench/long4h_overlap.txt), and the differential harness
  started 21:30 UNPINNED (8 jobs, free to land on bench cores or their siblings).  Fixed: the harness tree
  restricted to cores 48-95 (sched_setaffinity on every thread).  Rule: harness jobs always get an explicit
  core set that excludes running benches and their siblings (c+96).

## 2026-10-24 — Prompt 158 (mid-turn)

> So it is not a problem, that some processes run with 10-20% cpu utilization?

- Checked with top over 3 s: the low shares are (a) harness test cases living < 1 s (started/exited inside
  the window; now on cores 48-95), (b) racing probes of one run, time-shared on that run's own core by
  SIGSTOP/SIGCONT (state T while a sibling probe runs).  No core had more than one runnable process; all
  long-running solvers at 100 %.

## 2026-10-24 — Prompt 159 (mid-turn)

> There are still a lot of solvers running with 10-30% cpu utilization, before I dod not see such behaviour!

- Measured over 10 s (utime+stime from /proc): every process alive for the whole interval >= 85 % (almost all
  100 %), no core with two runnable processes.  What top shows at 10-30 %: (1) the harness's short-lived
  mcp-dbg calls (now 24 + 8 jobs on cores 48-95, so many more visible than before), (2) racing probes
  (SIGSTOP/SIGCONT on their own core), (3) ~360 zombies: processes I started with nohup ... & whose shell
  exited are re-parented to PID 1 (= claude in this container), which does not reap them; no CPU, but
  listed.  Rule: background jobs get a parent that waits for its children (no orphans).
- Side finding tested in the solver (--altcol M: greedy colouring in descending degree order within P as a
  closing test after colouring+MaxSAT; branching unchanged; M=1 gated off below 5 % closures after 2000 tests):
  --race 0, base vs --altcol 1: 2dc.1024 20.7 -> 23.8 s (nodes -7 %), monoton-8 24.0 -> 29.6 s (-1 %; 1.8 % of
  the tests close), keller5, latin_square_10, matr-del-8 unchanged; brock400_4, p_hat500-3, sanr400_0.7
  gated off (0-2 closures in 2000).  The offline 56-68 % (sampled monoton-9/matr-del-9/2dc.2048 nodes) does
  not carry over.  REJECTED, option kept off (harness configs added).
- CORRECTION: rand-2-40-180-84-090-52 was NOT unsolved by every solver at 1800 s (checked all result CSVs:
  ph3 v26 1655 s, ph4 v29/v30 240 s at 1800 s); it was unsolved by every solver within 600 s.  v33: 58 s.
  rand-2-40-180-84-090-80: no OPTIMUM in any result file (v33 on the original: TIMEOUT at 1800 s; solved only on
  the two permuted copies, 76 and 65 s).  Report text corrected.
- v33 1800 s runs (bench/run_long30v33.sh) on the 7 affected instances unsolved at 600 s: all TIMEOUT.
  Tables: 600 s ph4 175 solved / 64 first places (v32 173 / 63); 1800 s 180 / 68 (unchanged).

## 2026-10-25 — Prompts 160-161

> please report on the progress!

- Report given (idea phase results, v33, harness, 15000 s stage 64/316, slips).

> what are the 6 shells that are running?

- They were my own waiters (until-loops polling the harness done-file every 30 s): each "wait" that hit the
  10-min tool timeout went to the background and I started a new one instead of reusing it.  No CPU, but
  redundant; all six stopped by PID.  Rule: one waiter per event; after a timeout, check the existing task.
- v33 harness (bench/mcp-dbg-v33c, pinned to cores 48-95, JOBS 24): plain 200, dense 150, multi 200, LATIN
  150, SYMTEST 100 graphs: 0 real failures (12 in plain = the --altcol configs during the edit window, seeds
  20090-20091, rerun: 0); the earlier relink artifacts (dense seeds 1007, 1014, 1049-1052) rerun: 0.
  Old harness (hmh): plain 150, dense (artifacts only), multi 100, sym 100: 0 real failures.
  Final build (with the default-off --altcol code; bench/mcp-v33 refrozen from it, defaults identical):
  plain 72 + dense 48 graphs incl. the --altcol configs: 0 failures.
- ADOPTED v33 = v32 + unary nogoods from the finder's restarts (--pnogood default, --pnogood-off).  Frozen
  bench/mcp-v33 (+ -dbg), tag v33.  ph4 600 s column: v33 on the 21 affected instances (n4c1), v32's
  kept as final-ph4-v32.csv.
- Next (decided): re-tune the finder's budget and slack (--finder-share, --csp-slack) on the CSP family now
  that the finder refutes faster (generic parameters, not single instances).

## 2026-10-25 — Prompt 162 (mid-turn)

> The mcp-v33 program runs with low cpu usage in some cases, is this OK?

- Measured per core over 10 s: all 21 cores with mcp-v33 runs (12-32, finder-budget campaign) at 99.6-100.4 %.
  Low per-process shares = racing probes of ONE run time-sharing its own core (e.g. core 15: 41 % + 38 % + 22 %
  stopped/running probes, parent asleep 0 %).  Answered: OK.
- Finder budget re-tune (bench/run_fshare.sh; --finder-share 0.2/0.4/0.6, v33, the 7 final instances where the
  finder hits its budget + their 14 permuted copies, 600 s): 6/6/6 solved, 9534/9516/9516 s -- no effect;
  default stays 0.2.  Notable: permuted copies solve instances unsolved by every solver at 1800 s
  (rand-2-40-180-84-090-80 on p1 and p2, 76/66 s; qcp-25-264-03 on p2, 91 s, omega >= 625 = the colour bound,
  so OPTIMUM 625), the originals do not: the finder's success depends on the numbering.
- --pcol P (new option, off): the finder switches to a fresh random colouring (iterated greedy, dead values
  left out, at most TK classes, <= 0.5 s) every P restart runs, nogoods carried over (they do not depend on
  the colouring).  600 s: qcp-25-264-03 / qcp-20-187-10: 0-19 switches (no colouring with exactly TK classes
  found in time), no change; rand-2-40-180-84-090-80: 1-21 switches, unsolved; geometric-50-20-d4-75-52:
  81 / 142 / 124 s for P = 128 / 32 / 8 (v33 117 s): noise.  REJECTED (option kept; harness config added).
- Permutation sensitivity examined once (then stopped: no instance chasing): rand-2-40-180-84-090-80 original:
  finder 221 runs, 145 values dropped, budget exhausted; permuted copy: refutes 40 at run 63 (31 s), then
  OPTIMUM 39.  The finder's colouring is its own index-order greedy whenever that reaches the target, so
  --input-seed-off does not change it (same 221 runs); with --pcol (random colourings) still unrefuted.  Most
  likely Luby quantisation: a refutation completes only in a run below its cutoff, and long Luby runs are rare
  (63, 127, 255, 511, ...).  General follow-up: --pgeom G (new option): geometric run lengths base * G^(run-1)
  (nogood recording is commonly paired with geometric restarts in CP).  Campaign bench/run_pgeom.sh: G = 1.1 /
  1.3 on the 21 finder instances + 42 permuted copies, 600 s, against v33 (n4c1, n4p1).

## 2026-10-25 — Prompt 163 (mid-turn)

> I need to suspend my PC. I am connected through a VPN, so in idea the session is not killed and I can reconnect tomorrow. But who knows. So please save anything that needs saving so that it can be restarted if the session would not survide!

- RESUME block at the top of TODO.md (state, running jobs with restart commands, evaluation plan, rules);
  everything committed; memory updated.

## 2026-10-25 — Prompt 164 (new session)

> well, the sessin did not survived in the end. resume work please!

- All jobs had stopped at ~01:45 (session end).  State: 15000 s stage 75/316 finished, 20 runs in progress
  lost (no '#END', rerun from scratch); pgeom campaign 60/63 (pg11), 58/63 (pg13).  07:28: restarted
  run_long4h_A.sh (cores 0-9), run_long4h_B.sh (35-44) and run_pgeom.sh (12-34) unchanged, detached with
  setsid; checked one job per core.
- --pgeom result (600 s, 21 finder instances + 42 permuted copies): Luby (v33) 39 solved / 16 000 s, G = 1.1
  37 / 16 844 s, G = 1.3 36 / 17 278 s.  Per instance a lottery (e.g. rand-2-40-180-84-090-80 original solved
  only with G = 1.1, 43 s; qcp-25-264-11 95 s with Luby, TIMEOUT with both; vc-exact_142 101/93/TIMEOUT):
  the finder is heavy-tailed, Luby is the robust choice.  REJECTED (option kept off; harness config added).

## 2026-10-25 — Prompt 165 (after /compact)

> I did the /compact, you can resume working!

- Continue with the decided next step (TODO RESUME): interleaved finder slices.
- Interleaved finder slices: DROPPED without building -- the finder-share re-tune (0.2/0.4/0.6: 6/6/6 solved,
  same times) already shows that more finder time does not help; interleaving only redistributes it.
- New direction (generic graph class, from the open frontier): the vc-exact instances unsolved by every solver
  (016, 039, 094, 169) are complements of sparse graphs (039: n 6795, complement avg degree 3.1).  A maximum
  clique of G is a maximum independent set of the complement H; MIS reductions on sparse H are classic but
  were outside my focus.  Offline (tools/mis/compl.cpp + kern.py: degree 0/1, degree-2 triangle + folding,
  domination, unconfined vertices, LP/Nemhauser-Trotter): without the unconfined rule 039 6795 -> 4815; with
  it 039 -> 219 vertices (2522 forced), 033 4410 -> 138 (1639), 038 786 -> 482; 094/169/142/172 (mostly
  degree-3 complements with hubs) and 016/040 barely change.  v33 on the kernels: 039 OPTIMUM 73 in 0.4 s,
  033 46 in 0.2 s, i.e. omega(039) = 2595 (no solver solved it at 600 s; v33 2579, CliSAT 2548).
- Built kernel.cpp: --kernel D (default 64: runs when the complement's average degree <= D; --kernel-off).
  Sparse complement as dynamic adjacency lists; rules as above (domination is covered by unconfined); fold
  records + taken items; the kernel's complement replaces the input graph; at the output the clique is
  lifted (reverse fold order: x in -> u, w; else v) and verified against the input graph.  k-mode: k' =
  max(k - gained, 0).  First test: k = omega + 1 returned FOUND when the kernel was empty (k' clamped to 1
  -> 0 for an empty kernel was wrong); fixed (k' = max(k - gained, 0)).  1500 dense seeds (n 5-64, p 0.80-0.99)
  x 3 configs x (max, -k omega, -k omega+1) vs brute: 0 failures; the kernel empties 146 of 200 such graphs.
  039 OPTIMUM 2595 in 1.6 s, 033 0.7 s (v33 161 s), 038 7.5 s (v33 47 s).  Kernel time <= 0.05 s on all finals.
- Harness configs --kernel-off (+ variants, --kernel 2/5); full harness running (bench/run_kern_harness.sh,
  cores 48-95, bench/mcp-dbg-kern); 600 s campaign on the 33 finals whose kernel is smaller (bench/run_kern.sh,
  prefix kern, cores 12-34) against v33.
- Campaign kern (600 s, the 33 finals whose kernel is smaller, v33 = final-ph4): 29 -> 29 solved, 2771 -> 2466 s:
  vc-exact_039 TIMEOUT -> OPTIMUM 2595 in 1.7 s (no solver had solved it), 033 161 -> 0.7 s, 038 47 -> 7.5 s;
  loss vc-exact_142 101 s -> TIMEOUT (the kernel only folds 3 vertices; 142 is a finder lottery: v33 on its
  permuted copies p1 OPT 123 s / p2 TIMEOUT, pg11/pg13 likewise split).  Permuted copies p1/p2 of 142/039/033
  with the kernel: running (prefix kernp).  Harness (5 generators, mcp-dbg-kern = code before the refactor
  below): 0 failures.
- Observation (not kernel-related, 88 older logs too): on huge graphs with slow nodes the fork-racing probes
  can report "0.00 s, explored ~100 %" (no information); the first/best-looking probe then continues.
- Refactor: the reductions moved to mis.cpp (struct Dyn: dynamic sparse graph, dyn_reduce, dyn_lift);
  kernel.cpp uses them.
- Branch and reduce for the sparse complement (mis.cpp mis_solve: reduce, components, bound min(greedy clique
  cover, n/2), branch on max degree: take v | delete v + mirrors).  Offline (tools/mis/bnr): correct values
  but far slower than the clique engine on the kernels (039 40 s vs 1.6 s, 037 15 s vs 2 s, 041 63 s);
  172/094/142 TIMEOUT at 150 s.  As a stand-alone engine: REJECTED (bounds too weak without MaxSAT).
- But: --dump-nodes on 172 / 094 (--kernel-off --race 0) + tools/mis/nodekern (reductions on the complement
  of G[P] at the sampled branching nodes): 172: 1800 nodes, avg |P| 2477 -> avg kernel 3.6 vertices, 1566
  (87 %) closed by gained + clique cover; 094: 599 nodes, |P| 3517 -> 23.8, 386 (64 %) closed.  The input
  graph has no kernel, but every node does (taking clique vertices deletes complement neighbours: degree-3
  vertices drop to degree <= 2 and folds cascade).
- Built --nodekern D (search.cpp node_kernel, off by default for now): at nodes with |P| >= 8 whose complement
  has <= D |P| / 2 edges: reductions; gained + kernel size <= best - |C| prunes; a kernel <= --nk-max
  (64) vertices is solved exactly by mis_solve and closes the node (lifted clique recorded); --nk-mode 1:
  off after 2000 tries with < 10 % closed.  First look: 142 (-t 120): 46114 tries, 10658 pruned, 2606 exact
  (29 %), still TIMEOUT like without; 172: solved by the finder before any node (18 s either way).
  Sanitizer differential test (1000 seeds n 5-64 p 0.50-0.98, 5 configs, max/-k omega/-k omega+1): 0 failures.
  Campaign nk64 (600 s, 17 sparse-complement finals) running.
- Results (600 s).  Permuted copies with the kernel: 039 OPTIMUM 2595 on p1/p2 (2.0/1.9 s; v33 TIMEOUT both),
  033 0.7/0.9 s (v33 90/51 s); 142 TIMEOUT on p1/p2 (v33: p1 OPT 124 s, p2 TIMEOUT).  142 = 0/3 numberings with
  the kernel vs 2/3 without, although the kernel only removes 6 of 2980 vertices.
  nk64 (kernel + --nodekern 64, 17 sparse-complement finals): no new solves; 040 478 -> 282 s, but 038 7.5 ->
  52 s, MANN_a45 11 -> 17.5 s; 094/169/016 still TIMEOUT (nodekern closes 10-80 % of its tries there, not
  enough).  --nodekern stays OFF (option kept, harness configs added); the mechanism is right where the
  kernels are tiny, but the search on these instances is not where the time goes (finder / root).
- Decision: ADOPT the kernel front end as v34, installed only if it removes >= 1 % of the vertices (a marginal
  kernel gains nothing and renumbers the graph; the finder is numbering-sensitive: 142).  Final binary
  bench/mcp-v34; full harness (bench/run_k2_harness.sh, mcp-dbg-k2, incl. --kernel and --nodekern configs) and
  the 33-instance campaign with the final binary (prefix v34k) running.
- v34 campaign (final binary, 33 instances, prefix v34k): 29 -> 30 solved, 2771 -> 1967 s, no losses (142 back
  to v33 behaviour: the 1 % rule leaves its graph unchanged).  Harness on the final code (mcp-dbg-k2; plain 200,
  dense 150, multi 200, LATIN 150, SYMTEST 100; configs incl. --kernel-off/2/5 and --nodekern variants):
  0 failures.  ADOPTED v34 = v33 + kernel front end.  Frozen bench/mcp-v34 (+ -dbg).  ph4 600 s column: v34
  rows for the 33 instances (v33 kept as final-ph4-v33.csv): 176 solved / 66 first places (v33 175/64);
  1800 s: 181/70 (180/68); only vc-exact_169 is solved by a reference solver and not by mcp within 1800 s.
  Report: new subsection sec:kernel (+ bibitem xiao2013), abstract/summary/chronology updated to v34.

## 2026-10-25 — Prompt 166

> We agreed that you won't chase after specific problems. Do you have open ideas that was not tried out?

- Fair point: my last message named vc-exact_094/169/016 as "next" -- that is instance chasing.  Answered with the
  untried general ideas (list below in TODO.md, phase 4c); decided: (1) sparse front end for very large sparse
  graphs (a capability gap: the bit matrix needs n^2 bits), then (2) the racing-probe information fix.

## 2026-10-25 — Prompt 167

> 1 is out of the scope of "hard instances", the taks is definitely about dense problems. As for the others: the policy is still that you must chose!

- G1 dropped (out of scope).  Chosen: G2 (racing probes without information on slow-node graphs: small,
  general robustness fix), then G4 (bit-sliced evaluation of sibling nodes: the only remaining idea that lowers
  the node cost on any dense graph; bound ideas (G5) are unlikely to pay, trees are breadth-dominated).  G4
  starts with an offline measurement.
- G2 racing fix: cause found.  A probe's first slice (0.25 s) was set before the fork; on large graphs its set-up
  (working graph + preprocessing 1.5-2.4 s, qcp-25-264-03) outlasted it, the probe reported at its first node
  ("0.00 s", 12.5 %, predicted 0.013 s) and that meaningless prediction won the race (final-ph4 qcp-25-264-03,
  long30v33 rand-2-40-180-84-090-80, qcp-20-187-10, ...).  Fix: the child starts its first slice when its search
  starts.  qcp-25-264-03 now: each probe 3.0 s of search, honest predictions.  Tie rule unchanged.  Campaign
  v35c: all 196 finals, 600 s, cores 10-34 (bench/mcp-v35c).
- G4 (bit-sliced siblings) REJECTED by operation count, not built: near the leaves (where breadth-dominated
  trees have their nodes) P fits in 1-2 words, so a child's greedy colouring costs ~|P| word ops; 64 lanes in
  parallel still need a class test per vertex costing deg_P(u) ops, and the class assignment is sequential and
  differs per child -- no saving.
- G3 (gate for --nodekern) re-read from the nk64 logs: the 040 "gain" (478 -> 282 s) was noise (nodekern turned
  itself off after 2000 tries, 22 exact); 038 7x slower at 30 % closed (940 nodes/s); 016 85 % closed but 236
  nodes/s, TIMEOUT.  Same economics as theta.  One last variant: --nk-mode 3 = only at nodes predicted heavy
  (--gate predictor), where a closed node saves a large subtree; campaign nkh64 after v35c.

## 2026-10-25 — Prompt 168

> While we are waiting. Can you please explain more the 6.2 Symmetry: orbit pruning with nauty (idea 4) part in detail? Put it right into the technical report please!

- Section sec:sym rewritten from the code (sym.cpp sym_orbits, search.cpp node_orbits / branch_loop): the node
  subproblem = max clique of G[P0] (why per-node groups can exceed Aut(G)); the rule (after v's subtree, remove
  v's orbit-mates; effect on later siblings' candidate sets); a full correctness proof (invariant "no improving
  clique meets the removed set", why removal order matters, composition with filters/dominance); example
  (vertex-transitive node = one child; twin blow-ups); orbit computation (sparse nauty on G[P0] or its
  complement, least element as orbit label); where/when (root + heavy nodes, 50-trivial auto-off, 10 % cap,
  no call after the deadline; not in partite subtrees / finder); limitations (no stabiliser recomputation
  within a node).  Labels sec:gate, sec:notadopted added for the cross-references.
- v35c (racing slice fix, all 196 finals, 600 s): 176 -> 176 solved, 15455 -> 15463 s, no instance changed by
  > 5 s / 25 % -- neutral at 600 s (the affected instances, e.g. qcp-25-264-03, stay unsolved either way); kept
  as a correctness fix of the racing information.  Harness (mcp-dbg-v35c, + configs --nk-mode 3) running;
  campaign nkh64 (--nk-mode 3) running on cores 10-23.
- nkh64 (--nk-mode 3, heavy nodes only; vs v35c): 13 -> 13 solved, 3036 -> 3041 s, kernels at heavy nodes too
  large (one instance 2365 exact of 58k tries).  G3 REJECTED (option kept).
- Harness for the racing fix (mcp-dbg-v35c, + --nk-mode 3 configs): 0 failures (5 generators).
- ADOPTED v35 = v34 + racing slice fix.  Frozen bench/mcp-v35 (+ -dbg).  ph4 column = the v35c run of all 196
  finals (v34 kept as final-ph4-v34.csv): 600 s 176/66, 1800 s 181/70 (unchanged).  Report: v35 paragraphs
  (racing fix, --nk-mode 3, sibling batches by operation count), chronology.
- Correction: G5 (edge colour index) is NOT untried -- it was --pedge (Szabo-Zavalnij Prop. 3/4) in phase 2/3:
  pass reached at most once per instance, 0-15 edges deleted, default off.  My phase-4c list was wrong there.
  G6 (certificate) adds verifiability, not solving power.
- Unsolved by v35 at 1800 s, by class: large dense random (rand-n*, p_hat-3: B&B at its economic limit), CSP
  encodings (finder), cubic-complement vc-exact, and large structured graphs (2dc.2048, monoton-9, matr-del-9,
  MANN_a81).  For the structured class the most productive technique so far is orbit pruning (keller5 100x).
- Decided: G7 in-node group recomputation (--sym-re R).  Orbits are now taken from the group computed once at the
  node's start; after a branching vertex and its orbit are finished the remaining set P' may carry symmetry the
  first group did not show.  Proof extends: cliques meeting the removed set are excluded already, and a clique
  inside P' through sigma(v') (sigma in Aut(G[P'])) maps to one through the finished v'.  Measure the extra
  pruning on structured instances first.
- G7 --sym-re measured (300 s; R = 0 / 8 / 64; 9 structured instances): total vertices pruned by orbits does not
  grow (2dc.1024 793 -> 793 (+781 "further" are the same vertices found earlier by the recomputed group),
  latin_square_10 1693 -> 1693, monoton-8 212 -> 212, MANN_a45 95 -> 109 at +1.8 s; MANN_a81 nauty 1.2 -> 37 s,
  5092 -> 371 pruned (the cap cuts the root's useful computations)); times equal or worse.  Key finding: the
  unsolved structured instances have no usable symmetry at all -- 2dc.2048 and matr-del-9 trivial groups at
  every examined node (50 computations, 0 pruned), monoton-9 1 vertex.  REJECTED (option kept off; harness
  configs added).
- Idea pool exhausted on the evidence (what paid in phase 4 acts at the root: finder nogoods, complement
  kernel; every node-level idea failed on the same economics; the unsolved classes are dense random graphs --
  no solver -- and structured graphs without usable symmetry).  Decided: start the MANDATORY all-switch testing
  now (new ideas still welcome if data suggests them).
- Final testing step 1, option inventory: 114 options in main.cpp, 23 without a harness config (--eta-beta,
  --eta-eval, --finder-share, --heur-only, --ils-near, --ils-slack, --input-seed, --map, --mis-nodes,
  --no-select, --pval, --pwdeg-off, --race-fork-off, --race-part-off, --race-pre, --race-pscale, --race-rev,
  --rdom, --rdom-off, -o, -p, -t, -v).  All added to tests/one_case.sh: 19 as configs; -t 0.001 (OPTIMUM = omega
  or TIMEOUT <= omega), --heur-only (<= omega), -o FILE (omega distinct vertices), --map (identity order,
  --kernel-off) as separate checks.  Full harness (bench/run_cov_harness.sh, mcp-dbg-cov) running.

## 2026-10-25 — Prompt 169

> If you run out of ideas, that is perfectly fine. You managed to look at quite some. Then we finish the phase 4 developement. You need to make a thorough check of the program correctness, as we agreed previously. If that passed, then you freeze the program and the logs, and update the prompts document accordingly. Finally you can finish ph4 program testing for the missing data for 600, 1800, and 15000 second runs!

- Phase 4 development ends.  Plan: (1) thorough correctness check per the MANDATORY list (TODO.md top);
  (2) freeze program + logs, update the prompts document; (3) ph4 runs: 600 s (final binary), 1800 s for
  the pairs unsolved at 600 s, 15000 s for those unsolved at 1800 s.

## 2026-10-25 — Prompt 170

> As for the prompt documentation: I don't really see the point of separating the prompt documentation. Why is that not one document?

- No good reason: each document was written and tagged at the end of its phase (inputs-phase1-2-doc,
  inputs-phase3-doc) as the frozen record of that version, and phase 4 simply followed the pattern.  The tags
  keep those frozen states in git anyway.  Merged into one document doc/process-paper/inputs.tex (one part per
  phase, old files removed from the tree; their tagged versions stay in git).

## 2026-10-25 — Prompt 171

> Also, there are obvious typoes in the prompts, I think as the original JUORNAL will be alongside we can correct them purely for readability. U think just the typoes, if you agree. (We can note them with an example in the document.)

- Agreed: in doc/process-paper/inputs.tex the quoted messages get spelling typos corrected (nothing else:
  wording, grammar and punctuation as typed); JOURNAL.md keeps the originals; the document says so, with an
  example.
- Final testing A (coverage harness): LATIN 45 FAIL lines, all '--map', no result: a TEST bug -- the new --map
  check wrote an identity map of $n entries, but quasigroup graphs have more vertices than $n, so mcp stopped
  correctly with "bad map".  one_case.sh fixed (map size from the p line; edited while the SYMTEST stage ran --
  only that line, the config list unchanged); the 45 graphs rechecked with --map: 0 failures.
- Inputs document (prompt 170/171): merged into doc/process-paper/inputs.tex; 36 spelling corrections in the
  quotations, note with examples.

## 2026-10-25 — Prompt 172

> prompts.tex: 1: I think the sentence in the abstract "The parts were first written..." is not needed. 2: I think the 4 phases needs to get their own section. 3: I think the "and three .vc files" is not needed. Later "no clique numbers beyond the three .vc files" can be changet to something except for 3 problems. 4: the verbatim again too wide, you need to cap it to 78, I think? 5: "v25, reopened by messages 115–116" maybe add because of it turned out that the task was not finished? (Lost du to filled up context?) 6: Sources and caveats may not be several times, just in the beginning fully? 6: you state that the reference solvers are just black boxes. But you still find some useful ideas from ther output, right? Please add these. Or was this used only in ph 4? as noted there? If so, maybe that can be stressed more openly, maybe in some text as in the very beginning of the document. 7: in 3.1 Sources and caveats (phase 4) I think the "Sessions" part is not needed in this document. Such description maybe an appendix of the technical report? 8: Message 152 I think not concerned the developement. ALL other is fine. 9: As for the name of the programs. The "sor" (although maybe not listed in this document?) it was named $k$clique-seq in the original 2018 paper, and this version is the 2022 from graph coloring paper in Symmetry, which added node pruning. As for YOUR program, you named it just after the name of the directory and we need to find a proper name. I would propose Claude Clique, and in short cl^2 for the double letter alliteration. What do you think?
- Prompt 172, items 1-8 done in doc/process-paper/inputs.tex: abstract sentence on the earlier separate
  documents removed; one section per phase (1, 2, 3, 4; phase 1/2 timeline, channels and "not given" split;
  summary table of phases 1 and 2 kept at the end of phase 2); ".vc files" mention removed / "no clique numbers,
  except for three instances"; all 31 verbatim blocks re-wrapped to <= 78 characters, all {\small}; phase 3:
  reopened because the task turned out unfinished (untried ideas, most likely lost to a full context); one
  global "Sources and caveats"; new section "Reference solvers: black boxes, but their outputs were read"
  (phase 1: CliSAT's COLOR-SORT observation -> colour-sorted order, decisive; phase 3: CliSAT's 5 calls on
  composed-25 -> its paper -> independent-set order v23; phase 4: MoMC's log -> Russian-doll experiment,
  CliSAT's climb -> finding-gap diagnosis; phase 2: comparison only); "Sessions" removed from the inputs
  document and added to the report's appendix (paragraph after the chronology); message 152 moved to the
  evaluation (15 evaluation messages, task 1, course 8, other 28).  Item 9 (names) answered, awaiting the
  commissioner's choice.

## 2026-10-25 — Prompt 173

> The 2018 paper is this: https://ieeexplore.ieee.org/document/8750707

- The IEEE page returns no content to the AI's fetch tool and a web search does not identify document 8750707;
  asked the commissioner for the bibliographic data (authors, title, venue, pages, DOI).
- Final testing C: mutant lp-swap (the LP rule deletes the vertices it should take) was NOT caught by the
  harness (0 failing checks): the generators never produce graphs where the LP rule fires after the degree and
  unconfined rules.  Confirmed on the complement of K_{3,5} (mcp 5 = brute, mutant 3).  Test gap closed: gen.cpp
  mode 5 (complement of a crown-like sparse graph: A-B edges with p, A-A 0.1, B-B 0.03), harness family
  COMPL=1 (n 20-64, p 0.30-0.93); on 6 such graphs the mutant is wrong on 2 (9 vs 16, 6 vs 25).  COMPL harness
  with the coverage binary running; all mutants to be rerun on COMPL after the running mutation pass
  (one_case.sh got the COMPL block while the pass runs -- env-gated, no effect on it).

## 2026-10-25 — Prompt 174

> the not-an-Anthropic-product
>   sentence. obviously, put it in. S. Szabó and B. Zaválnij, "A Different Approach to Maximum Clique Search," 2018 20th International Symposium on Symbolic and Numeric Algorithms for Scientific Computing (SYNASC), Timisoara, Romania, 2018, pp. 310-316, doi: 10.1109/SYNASC.2018.00055.
> keywords: {Color;Search problems;Complexity theory;Heuristic algorithms;Optimization;Approximation algorithms;maximum clique search;k-clique search;combinatorial optimization},

- Names: the program becomes Claude Clique (cl^2) in all documents, the executable cl2 (renamed before the
  freeze, as proposed and not objected to); sentence "not an Anthropic product" added.  sor -> kclique-seq
  (Szabo-Zavalnij, SYNASC 2018, pp. 310-316, doi 10.1109/SYNASC.2018.00055), measured in the 2022 version with
  node pruning (Szabo-Zavalnij, Symmetry 14(8):1574, 2022).
- Renaming done: \mcp macro = cl$^2$ in all .tex files (report title "Claude Clique (cl^2)", abstract with
  executable cl2 and the "not an Anthropic product" sentence; inputs document likewise); bench/texnames.py
  rename() maps the internal names ('mcp' -> \mcp{}, 'sor' -> kclique-seq; paths and file names untouched,
  verbatim quotations untouched), hooked into mktex.py and mktex_summary.py and applied to all doc .tex files
  (21 files).  kclique-seq described with \cite{szabo2018different} (SYNASC 2018) and
  \cite{szabo2022symmetry} (Symmetry 2022, the measured version with node pruning).  Executable: Makefile
  targets cl2 / cl2-dbg, usage and messages "cl2", run_random.sh default ./cl2-dbg, README head; source files
  and frozen bench binaries keep "mcp".  Also fixed gendered pronouns for the commissioner (report: "built by
  him", "his own work", "his papers"; info_given) -> neutral.

## 2026-10-25 — Prompt 175 (mid-turn)

> In the name of my program the first letter, k is italic. $k$clique-seq!

- Written $k$clique-seq everywhere in the documents (texnames.py rename() too).
- Final testing C (mutants, early-stop driver, 6 families incl. COMPL; 4 in parallel): caught 7 of 9 --
  unconfined, deg2-take, lift-fold, kmode-kernel, nodekern (DENSE), lp-swap (COMPL), orbit (SYMTEST).  Two
  survived all 6 x 80 seeds, both EQUIVALENT mutants on inspection:
  * sat-bound 'nl < kmin - 2': absorption's soundness only uses the nl low classes (omega(U + A) <= nl, col
    rewritten to nl + d); the guard merely skips absorption when its bound is useless -- relaxing it is sound.
  * nogood 'if (pn_on)' (record also below "class unused" decisions): the unused-class child runs after all
    positive children of that class completed (those values are recorded dead); a value refuted below it lies
    in no improving clique avoiding the class, and every clique using the class contains a dead value -- so the
    pn_neg guard is conservative (probably a further nogood source; not pursued, development has ended).
  Replaced by definitely unsound mutants: nogood-incomplete (record a value whose subtree the restart cutoff
  interrupted), sat-bound 'col = nl + d - 1'.  All nine rerun.
- Final testing C, second run: all nine unsound mutants caught (nogood-incomplete and sat-bound in DENSE).
- Confirmation with the final binaries (bench/cl2-ph4, bench/cl2-ph4-dbg = make cl2 / cl2-dbg after the
  rename): plain 100, DENSE 60, COMPL 60, MULTI 40 seeds, all configurations: 0 failures.
- CORRECTNESS CHECK PASSED (tests/FINAL_TESTING.md).  Freeze: tag ph4-final; read-only snapshot
  /workspace/mcp-c-snapshots/2026-10-25-phase4-final (source, binary, nauty, testing logs, journal).
