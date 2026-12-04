# The test suite: 280 instances

The instances of the technical report's test suite (116 of the evaluation set, 164 of the held-out set), one zip per
family. `INSTANCES.md` lists every instance with its set, family, origin and clique number, `results.csv` the
results of all solvers on every instance (best time and search-tree size), and `omega.txt` the clique numbers in the
form `tests/check_solver.py` reads. The report (`../doc/`) describes the suite and the rules that formed it.

| zip | family |
|---|---|
| `csp-sat.zip` | CSP and SAT encodings |
| `symmetric.zip` | symmetric graphs, codes and designs |
| `evil.zip` | EVIL (the graphs of the evil2 repository, and EVIL 3.0) |
| `colouring.zip` | colouring encodings |
| `gnp.zip` | random graphs G(n,p) |
| `planted-random.zip` | planted and generalised random graphs |
| `pace.zip` | PACE graphs of the first round |
| `networks.zip` | real networks |

All graphs are in DIMACS format. Most are stored as DIMACS text; the 26 largest (those whose text would not fit the
size limits of the repository) are stored in the **DIMACS binary format** (`*.b`), the adjacency matrix as a bitmap,
which is far smaller for dense graphs. `cl2` reads both formats; most other solvers need the text format.

## Unpacking

```
sh unpack.sh /path/to/dir        # unzips everything into one directory and converts *.b back to text
python3 verify.py /path/to/dir   # checks every graph against graphs.tsv
```

`unpack.sh` builds the translator in `translator/` (needs `gcc`, `make`, `unzip`). `verify.py` compares the vertex
count, the edge count and a fingerprint of the edge set of every graph (`graphhash.py`; numpy makes it fast) with
`graphs.tsv`. The fingerprint does not depend on the order of the edge lines, so it also checks the converted graphs,
whose edges come back in a different order than in the original files. `SHA256SUMS` lists the checksums of the files
inside the zips.

## The translator

`translator/` holds the original DIMACS translator between the text and the binary format (Tamas Badics, 1993; from
https://archive.dimacs.rutgers.edu/archive/pub/challenge/graph/translators/binformat/ANSI/), with two changes, both
marked in the source:

- `genbin.h`: `MAX_NR_VERTICES` raised from 5000 to 10000. Six of the graphs have more than 5000 vertices (up to
  9877), and the original code does not check the limit.
- `asc2bin.c`, `bin2asc.c`, `showpreamble.c`: the comment lines of the graph were written with `fprintf(fp, Preamble)`, i.e. used as a
  format string; a `%` in a comment (as in `4-Insertions_4`: "4-Insertions graph of order 4%") corrupted the output.
  Now `fprintf(fp, "%s", Preamble)`.

The `Makefile` compiles with `-std=gnu89`, because the 1993 code uses implicit function declarations that current
compilers reject.
