// gen.cpp -- seeded random graph generator, DIMACS ASCII on stdout.
//   gen n p seed [planted] [mode]
// mode 0 (default): G(n,p); if planted > 0, additionally a clique on `planted` random vertices.
// mode 1: circulant graph, i ~ j iff (j-i) mod n in a random symmetric set of density p
//         (vertex-transitive: tests symmetry pruning).
// mode 2: twin blow-up: G(m,p) on m = n/t vertices, each vertex replaced by t = 2 or 3
//         pairwise non-adjacent twins (many non-trivial orbits).
// mode 3: k-partite: k = 2..n/3+1 random classes (independent sets), edges between different
//         classes with probability p; planted > 0: a transversal clique (one vertex per class) is
//         added (omega = k = chromatic bound; tests the root transversal CSP).
// mode 4: quasigroup completion (CSP microstructure): order m = 3 or 4 (n is ignored), vertices =
//         (cell, value) pairs, adjacent iff compatible (different cells, no equal value in one row
//         or column); a random latin square, a share p of the cells preassigned, the other cells'
//         domains = the values not excluded by the preassigned row/column values, then each further
//         value dropped with probability 0.15 (satisfiable or not; tests class families + matching).
// mode 5: complement of a crown-like sparse graph H: vertices split into A (a quarter to a half) and B;
//         H has A-B edges with probability p, A-A edges with probability 0.1, B-B edges with 0.03;
//         G = complement of H (dense; the independent-set LP reduction of the kernel front end applies
//         where the degree and unconfined rules do not; added after a mutant of the LP rule survived).
// Vertices are written in a random order of edges to exercise the reader.
#include <cstdio>
#include <cstdlib>
typedef unsigned long long u64;
static u64 s;
static u64 rnd() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
static double urand() { return (rnd() >> 11) * (1.0 / 9007199254740992.0); }
int main(int argc, char **argv)
{
  if (argc < 4) { fprintf(stderr, "usage: gen n p seed [planted]\n"); return 1; }
  int n = atoi(argv[1]); double p = atof(argv[2]);
  s = 0x9E3779B97F4A7C15ULL ^ (u64)atoll(argv[3]) * 0x2545F4914F6CDD1DULL; if (!s) s = 1;
  for (int i = 0; i < 10; ++i) rnd();
  int planted = argc > 4 ? atoi(argv[4]) : 0;
  int mode = argc > 5 ? atoi(argv[5]) : 0;
  if (mode == 4) {
    int m = 3 + (int)(rnd() % 2), L[16], cell[64], val[64], nv = 0;
    int pr[4], pc[4], pv[4];
    for (int i = 0; i < m; ++i) { pr[i] = pc[i] = pv[i] = i; }
    for (int i = m - 1; i > 0; --i) { int j = rnd() % (i + 1), t;
      t = pr[i]; pr[i] = pr[j]; pr[j] = t; j = rnd() % (i + 1); t = pc[i]; pc[i] = pc[j]; pc[j] = t;
      j = rnd() % (i + 1); t = pv[i]; pv[i] = pv[j]; pv[j] = t; }
    for (int r = 0; r < m; ++r) for (int c = 0; c < m; ++c) L[pr[r] * m + pc[c]] = pv[(r + c) % m];
    int pre[16];
    for (int x = 0; x < m * m; ++x) pre[x] = urand() < p;
    for (int x = 0; x < m * m; ++x)
      for (int v = 0; v < m; ++v) {
        if (pre[x]) { if (v != L[x]) continue; }
        else {
          int bad = 0;
          for (int y = 0; y < m * m; ++y)
            if (pre[y] && (y / m == x / m || y % m == x % m) && L[y] == v) bad = 1;
          if (bad || (v != L[x] && urand() < 0.15) || (v == L[x] && urand() < 0.05)) continue;
        }
        cell[nv] = x; val[nv++] = v;
      }
    n = nv;
    char *b = (char *)calloc((size_t)n * n + 1, 1);
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j) {
        int ci = cell[i], cj = cell[j];
        int ok = ci != cj && !(val[i] == val[j] && (ci / m == cj / m || ci % m == cj % m));
        if (ok) b[(size_t)i * n + j] = 1;
      }
    long mm = 0;
    for (size_t i = 0; i < (size_t)n * n; ++i) mm += b[i];
    printf("c gen quasigroup m=%d p=%g seed=%s\np edge %d %ld\n", m, p, argv[3], n, mm);
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j)
        if (b[(size_t)i * n + j]) { if (rnd() & 1) printf("e %d %d\n", i + 1, j + 1); else printf("e %d %d\n", j + 1, i + 1); }
    free(b);
    return 0;
  }
  char *a = (char *)calloc((size_t)n * n + 1, 1);
  if (mode == 1) {
    char *s = (char *)calloc(n + 1, 1);
    for (int d = 1; d <= n / 2; ++d) if (urand() < p) { s[d] = 1; s[n - d] = 1; }
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j)
        if (s[j - i]) a[(size_t)i * n + j] = 1;
    free(s);
  } else if (mode == 2) {
    int t = 2 + (int)(rnd() % 2), m = n / t;
    if (m < 1) m = 1;
    char *h = (char *)calloc((size_t)m * m + 1, 1);
    for (int i = 0; i < m; ++i)
      for (int j = i + 1; j < m; ++j)
        if (urand() < p) h[(size_t)i * m + j] = h[(size_t)j * m + i] = 1;
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j) {
        int hi = i % m, hj = j % m;              // vertex i is a twin copy of hi
        if (hi != hj && h[(size_t)hi * m + hj]) a[(size_t)i * n + j] = 1;
      }
    free(h);
  } else if (mode == 3) {
    int k = 2 + (int)(rnd() % (unsigned)(n / 3 + 1));
    if (k > n) k = n;
    int *cl = (int *)malloc(sizeof(int) * n), *rep = (int *)malloc(sizeof(int) * k);
    for (int i = 0; i < n; ++i) cl[i] = i < k ? i : (int)(rnd() % k);
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j)
        if (cl[i] != cl[j] && urand() < p) a[(size_t)i * n + j] = 1;
    if (planted > 0) {
      for (int c = 0; c < k; ++c) rep[c] = -1;
      for (int i = 0; i < n; ++i) if (rep[cl[i]] < 0 || rnd() % 3 == 0) rep[cl[i]] = i;
      for (int c = 0; c < k; ++c)
        for (int e = c + 1; e < k; ++e) {
          int u = rep[c], v = rep[e]; if (u > v) { int t = u; u = v; v = t; }
          a[(size_t)u * n + v] = 1;
        }
      planted = 0;
    }
    free(cl); free(rep);
  } else if (mode == 5) {
    int na = n / 4 + (int)(rnd() % (unsigned)(n / 4 + 1));
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j) {
        int ia = i < na, ja = j < na;
        double q = ia != ja ? p : ia ? 0.1 : 0.03;
        if (!(urand() < q)) a[(size_t)i * n + j] = 1;   // G = complement of H
      }
  } else
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j)
      if (urand() < p) a[(size_t)i * n + j] = 1;
  if (planted > n) planted = n;
  if (planted > 0) {
    int *perm = (int *)malloc(sizeof(int) * n);
    for (int i = 0; i < n; ++i) perm[i] = i;
    for (int i = n - 1; i > 0; --i) { int j = rnd() % (i + 1); int t = perm[i]; perm[i] = perm[j]; perm[j] = t; }
    for (int i = 0; i < planted; ++i)
      for (int j = i + 1; j < planted; ++j) {
        int u = perm[i], v = perm[j]; if (u > v) { int t = u; u = v; v = t; }
        a[(size_t)u * n + v] = 1;
      }
    free(perm);
  }
  long m = 0;
  for (size_t i = 0; i < (size_t)n * n; ++i) m += a[i];
  printf("c gen n=%d p=%g seed=%s planted=%d mode=%d\np edge %d %ld\n", n, p, argv[3], planted, mode, n, m);
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j)
      if (a[(size_t)i * n + j]) {
        if (rnd() & 1) printf("e %d %d\n", i + 1, j + 1); else printf("e %d %d\n", j + 1, i + 1);
      }
  free(a);
  return 0;
}
