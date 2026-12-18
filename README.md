# Claude Clique (cl²) — an AI-built exact maximum clique solver

**cl2** is an exact solver for the maximum clique problem, with a *k*-clique mode that decides whether a clique of at
least *k* vertices exists. It is sequential, written in C++ on 64-bit bitsets, and aimed at **hard** instances.

The program, the experiments and the technical report were produced by **Claude**, an AI model of Anthropic
(Opus 5.5), under the direction of **Bogdán Zaválnij** (HUN-REN Alfréd Rényi Institute of Mathematics), who set the
task and the rules, chose the instances and steered the work. The AI wrote all of the code, from scratch, without
using code of other clique solvers. Claude Clique is not an Anthropic product.

The technical report, `doc/cl2-technical-report.pdf` (arXiv: *to be inserted*), describes the solver, the test suite,
the results, and how the program was made.

## Results in short

On a test suite of 280 hard instances, cl2 solves 216 within about four hours each; the best reference solver, CliSAT
with its COLOR order, solves 187, MoMC 174, IncMC2 162, CliSAT with its DEG order 154, and *k*clique-seq 146
(all single-threaded on the same machine). On the 163 instances collected only after cl2 was frozen and never used in
its development, cl2 solves 108 and CliSAT (COLOR) 100. Details, and where cl2 is weak, in the report.

## Building

```
sh ext/get-nauty.sh      # fetches and builds the core of nauty (symmetry pruning); needs network access
make                     # cl2 (optimised), cl2-dbg (sanitizers + proof checker), tests/brute, tests/gen
```

Run `get-nauty.sh` **before** `make` (if `make` came first, run `make -B` afterwards): without `ext/nauty`, cl2
builds and runs correctly but without symmetry pruning, much slower on symmetric graphs; `make` then prints a
warning and cl2 reports "symmetry unavailable". `-march=native` is used for `popcnt`, `tzcnt` and
BMI2 `pext`; without BMI2 a portable fallback is used. The only external code is nauty (B. McKay, A. Piperno; Apache
License 2.0), of which only the core automorphism routines are compiled; the Cliquer code shipped inside the nauty
package is not compiled or used.

## Usage

```
cl2 graph.clq                    # maximum clique; DIMACS text ("p edge n m" / "e u v") or DIMACS binary
cl2 -k 27 keller5.clq            # k-clique mode: a clique of at least 27 vertices, or a proof that there is none
cl2 -t 3600 -p 60 graph.clq      # time limit 1 h, a progress line with estimated completion every 60 s
```

The result lines:

```
s OPTIMUM 27                     status: OPTIMUM | TIMEOUT | FOUND | NONE (k-mode)
v 4 7 35 51 ...                  the clique, 1-based; verified against the input graph before it is printed
r OPTIMUM 27 23.4 1234567        machine-readable: status, size, seconds, search-tree nodes
```

All 114 options are documented in [`doc/OPTIONS.md`](doc/OPTIONS.md). Every technique of the solver can be switched off
with one of them (for example `--sym 0`: no symmetry pruning), so its effect can be measured on any graph.

## Contents of the repository

| path | content |
|---|---|
| `src/` | the solver: all of its code, written by the AI (`Makefile` at the top level) |
| `ext/` | `get-nauty.sh`: fetches and builds nauty, the only external code |
| `doc/cl2-technical-report.pdf` | the technical report |
| `doc/JOURNAL.md` | the development journal: every prompt of the author, verbatim, and every decision, up to the freeze |
| `doc/OPTIONS.md` | all command-line options |
| `tests/` | brute-force reference solver, graph generator, differential harness, mutation tests, record of the final testing |
| `tests/graphs.zip` | the 1000 small test graphs of the final testing with their clique numbers (`omega.txt`) |
| `tests/check_solver.py` | checks **any** maximum clique program on a set of graphs (see below) |
| `instances/` | the 280 instances of the test suite, one zip per family, with unpacking and verification (`instances/README.md`) |
| `instances/INSTANCES.md` | catalogue of the test suite: set, family, origin, clique number of every instance |
| `instances/results.csv` | every instance × every solver: best time and search-tree size |
| `tools/bhl/` | screen for the "BHOSLIB property" (an instance whose clique a greedy colouring in input order already proves) |
| `tools/evil3/` | the author's EVIL 3.0 generator of hard instances, with its input graphs |

Further data and scripts of the study (every measurement run, the scripts that made the report's tables, the
development versions) are available from the author on request.

## Testing a solver

```
unzip tests/graphs.zip -d graphs
python3 tests/check_solver.py graphs/omega.txt --cmd './cl2 {graph}' --size '^s OPTIMUM (\d+)' --clique '^v ([\d ]+)'
```

`--cmd` is the command line of any program (`{graph}` is replaced by the file), `--size` a regular expression for
the clique size in its output, and the optional `--clique` one for the clique's vertices, which are then checked to
form a clique. The same works on the test suite with `instances/omega.txt` (where only a lower bound is known, a
larger answer is reported as `NEW`). cl2's own harness: `sh tests/run_random.sh 1 200 ./cl2-dbg` (graphs from seeds,
compared with the brute-force solver in 174 option configurations, with the proof checker of the debug build).

## Licences

The source code is licensed under the [Apache License 2.0](LICENSE); the documentation (the technical report and the
Markdown files) and `instances/results.csv` under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). `tools/evil3/` is under
the Academic Free License 3.0, the DIMACS translator in `instances/translator/` is the original code of T. Badics
(1993) with two fixes, and the instances come from the collections named in `instances/INSTANCES.md`; the instances
made for this study (EVIL 3.0, the brick packings, the k-colourable-subgraph encodings) are under CC BY 4.0. nauty
(Apache License 2.0) is not included: `ext/get-nauty.sh` fetches it. See [`NOTICE`](NOTICE).
