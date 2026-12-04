# EVIL 3.0 — generator of hard maximum clique instances

`evil3.cpp` is the EVIL generator (Extremely-hard and Versatile Instance Library for Clique Search Benchmarks) by
Bogdán Zaválnij, version 3.0, under the Academic Free License 3.0 (see its header). It is the author's work, not part
of cl2. The earlier version and the EVIL graphs made with it are published in the repository
[zbogdan/evil2](https://github.com/zbogdan/evil2) (generator version 0.9/1.0), hence the number 3.0 for this one.
Version 3.0 was called 1.2 during the study; the 16 EVIL 3.0 instances of the test suite were made with it before the
renaming, so their headers say "version: 1.2" (their file names were given the prefix `evil3-` afterwards; version
3.0 writes it itself).

```
g++ -O2 -o evil3 evil3.cpp
cd components && ../evil3 -g mycielski-4.clq -k 3 -g paley17.clq -k 2
# -> evil3-N67-p98-myc11x3-pal17x2.clq, omega(E) = 3*2 + 2*3 = 12 (written into the file's header)
```

Usage: `evil3 [-p PP] [-r RR -q Q [-t TT]] -g file.clq -k K [-g file.clq -k K ...]` — probabilities in per cent.
The output name is built from the first three letters of each input file name and its vertex count, so input files
must be given without a directory part (run the program in the directory of the inputs). The generator draws its
random numbers with the clock as seed: every run gives a new instance.

## Construction

Let G₁, …, Gₘ be the input graphs and k₁, …, kₘ their multiplicities. The output graph E has N = Σ kₗ |V(Gₗ)|
vertices and is built in four steps:

1. **Random fill.** Each pair {i, j} becomes an edge independently with probability p_ij (below).
2. **Embedding.** The copies are placed on the diagonal of the adjacency matrix: each copy of Gₗ occupies a block of
   consecutive vertices, and inside the block the random edges are replaced by the edges of Gₗ.
3. **Planting.** One maximum clique of each Gₗ is computed (Carraghan–Pardalos search with a greedy colouring bound);
   these cliques, one per copy, are joined completely to each other.
4. **Permutation.** The vertices are relabelled by a uniformly random permutation.

Since p_ij < 1 in general, the planted clique is maximum with high probability, and ω(E) = Σ kₗ ω(Gₗ); this value is
written into the header of the output file. If p_ij is close to 1, χ(E) is close to Σ kₗ χ(Gₗ), so input graphs with
a large gap χ(Gₗ) − ω(Gₗ) give an instance with a large gap.

## Edge probabilities

Parameters: p (`-p`, default 98 %), r ≤ p (`-r`, default p), q (`-q`, default N, i.e. not used) and t (`-t`, default
50 %). Before the fill, every vertex i draws a value rᵢ: rᵢ = p with probability t; otherwise rᵢ = max(r, p − Xᵢ) with
Xᵢ exponential of mean p − r (in the program Xᵢ = −(p − r) ln Uᵢ, Uᵢ uniform on (0, 1]). The pair {i, j}, i < j, then
uses p_ij = rᵢ if i ≥ q and j ≥ q, and p otherwise. So the value drawn by vertex i governs only its pairs with
higher-numbered vertices, in the numbering before the permutation; with `-q 0` every vertex takes part.

A vertex is dense (rᵢ = p) with probability t. Otherwise rᵢ is spread over [r, p) with an exponentially decaying
density truncated at the floor r: P(rᵢ = r | sparse) = e⁻¹ ≈ 0.37 and E[rᵢ | sparse] ≈ p − 0.63 (p − r). The sparse
rows thus do not form a single, easily separated class (as they do when every sparse vertex uses exactly r), and no
vertex is sparser than intended. A natural choice is r close to the edge density of the input graphs (for example
r = 50 for Paley graphs).

With the compile-time constant `STEP_FUNCTION = true` the sparse case uses rᵢ = r exactly, and the program behaves as
version 1.1.

Two old properties are kept on purpose: the density reported in the header is computed before the last filling step
(so it is slightly low), and the output name is built from the first three letters of each input name.

## Components

`components/` holds the small input graphs (DIMACS): `mycielski-3/4/5` (5, 11, 23 vertices; in instance names
myc5, myc11, myc23), `chvatal` (chv12), `paley17`, `paley37` (pal17, pal37), `s3myc-3x3` (25 vertices, s3m25),
`keller2`–`keller4` (kel16, kel64, kel171), `monoton-2`–`monoton-6` (mon8 … mon216). `keller5` (kel776) is the
suite instance of the same name, in `instances/symmetric.zip`.

The 16 EVIL 3.0 instances of the test suite are chv12 ×16, 18, 20, 22; myc11 ×19, 21, 23, 25; pal17 ×10, 11, 12, 13;
and s3m25 ×8, 9, 10, 11. They were made with p = 98 %, t = 95 % and the floor r equal to the edge density of the copied
graph: 36 % for myc11 and chv12, 50 % for pal17 and s3m25 (technical report, appendix on the test suite).
