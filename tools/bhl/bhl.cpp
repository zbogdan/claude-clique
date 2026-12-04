// bhl.cpp -- BHOSLIB-like instance detector (separate tool, not part of cl2 and not measured).
//
// An instance is "BHOSLIB-like" when a sequential greedy colouring in the INPUT vertex order already
// uses only omega colours: then the exact proof of optimality is free (one colouring, no branching)
// and the whole difficulty lies in FINDING a clique of that size, which is a heuristic task.  Such
// instances test heuristics, not exact solvers (Szabo-Zavalnij, Informatica 43(2), 2019).
//
// The program proves this per instance: it computes upper bounds by colouring and a lower bound by
// a strong clique heuristic; when the clique reaches the input-order colour count, omega is proved
// without any search.
//   UB: sequential greedy colouring in input order (the test proper); smallest-last order; DSATUR;
//       iterated greedy (Culberson: classes reordered, colours never increase) for the rest of -c.
//   LB: greedy cliques from every vertex (static and dynamic greedy); then, until -t is spent or LB = UB:
//       partite tabu for a UB-clique, one vertex per colour class of a UB-colouring (a CSP; 50 % of the
//       rest), k-fixed tabu search for k = LB+1 .. UB (30 % of the rest), NuMVC on the complement (the
//       last two from cl2 heur.cpp).
//   Weighted partite (-m 8) is the strongest on frb/qcp; its tuning knobs (environment, experimental): BHL_T tabu
//   divisor (2), BHL_G forgetting threshold / n (0.5), BHL_R forgetting factor (0.3), BHL_M 1 = weights only at
//   local minima, BHL_X first restart interval in steps (0 = none).  Runtime is very seed-dependent: use many seeds.
// Input: DIMACS ('p edge n m' + 'e u v') or PACE vertex cover ('p td n m' + 'u v', complemented).
// Usage: bhl [-t secs] [-c secs] [-s seed] [-m mask] [-q] file...
//   -m clique searches to run: 1 partite tabu, 2 k-fixed tabu, 4 NuMVC, 8 weighted partite (default 7); the time split above
//      applies among the enabled ones, the last enabled one gets the rest.
//   -t total budget per file (default 60), -c colouring share of it (default 10 % of -t),
//   -q one line per file.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sys/time.h>
#include "../../src/bits.h"

static int n, W;
static long long m;
static word *A;                       // n x W adjacency matrix
static int *deg;

static double now() { struct timeval tv; gettimeofday(&tv, 0); return tv.tv_sec + 1e-6 * tv.tv_usec; }
static unsigned long long rs = 0x2545F4914F6CDD1DULL;
static inline unsigned rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 16); }
static void die(const char *s) { fprintf(stderr, "bhl: %s\n", s); exit(1); }

// ---------------- input ----------------
static int read_graph(const char *fn)
{
  FILE *f = fopen(fn, "r");
  if (!f) return 0;
  char line[1024]; int pace = 0; n = 0;
  A = 0;
  while (fgets(line, sizeof line, f)) {
    if (line[0] == 'c' || line[0] == '%' || line[0] == '\n') continue;
    if (line[0] == 'p') {
      char t[64]; long long mm;
      if (sscanf(line, "p %63s %d %lld", t, &n, &mm) < 2) die("bad p line");
      pace = !strcmp(t, "td");
      W = WORDS(n);
      A = (word *)calloc((size_t)n * W, sizeof(word));
      if (!A) die("out of memory");
      continue;
    }
    if (!A) continue;
    const char *s = line[0] == 'e' ? line + 1 : line;
    int u, v;
    if (sscanf(s, "%d %d", &u, &v) != 2) continue;
    if (u < 1 || v < 1 || u > n || v > n || u == v) continue;
    --u; --v;
    BSET(A + (size_t)u * W, v); BSET(A + (size_t)v * W, u);
  }
  fclose(f);
  if (!A) die("no p line");
  if (pace)                                   // vertex cover instance: the clique graph is the complement
    for (int v = 0; v < n; ++v) {
      word *r = A + (size_t)v * W;
      for (int w = 0; w < W; ++w) r[w] = ~r[w];
      if (n & 63) r[W - 1] &= (1ULL << (n & 63)) - 1;
      BCLR(r, v);
    }
  deg = (int *)malloc(sizeof(int) * (n + 1));
  m = 0;
  for (int v = 0; v < n; ++v) { deg[v] = bs_count(A + (size_t)v * W, W); m += deg[v]; }
  m /= 2;
  return 1;
}

// ---------------- colouring ----------------
static word *cls;                    // colour classes, n rows of W words
static int *colof;

// sequential greedy colouring in the order seq; returns the number of colours, fills colof
static int greedy(const int *seq)
{
  int k = 0;
  for (int i = 0; i < n; ++i) {
    int v = seq[i]; const word *r = A + (size_t)v * W;
    int c = 0;
    while (c < k && !bs_and_empty(cls + (size_t)c * W, r, W)) ++c;
    if (c == k) { bs_zero(cls + (size_t)k * W, W); ++k; }
    BSET(cls + (size_t)c * W, v); colof[v] = c;
  }
  return k;
}

// smallest-last (degeneracy) order, reversed for colouring
static void smallest_last(int *seq)
{
  int *d = (int *)malloc(sizeof(int) * n); char *gone = (char *)calloc(n, 1);
  for (int v = 0; v < n; ++v) d[v] = deg[v];
  for (int i = n - 1; i >= 0; --i) {
    int b = -1;
    for (int v = 0; v < n; ++v) if (!gone[v] && (b < 0 || d[v] < d[b])) b = v;
    gone[b] = 1; seq[i] = b;
    const word *r = A + (size_t)b * W;
    for (int w = 0; w < W; ++w) for (word x = r[w]; x; x &= x - 1) --d[(w << 6) + ctz64(x)];
  }
  free(d); free(gone);
}

// DSATUR: next vertex = most distinct neighbour colours, ties by degree; returns colours
static int dsatur(int *seq)
{
  word *sat = (word *)calloc((size_t)n * WORDS(n + 1), sizeof(word));   // colours seen, per vertex
  int SW = WORDS(n + 1);
  int *ns = (int *)calloc(n, sizeof(int)); char *done = (char *)calloc(n, 1);
  int k = 0;
  for (int i = 0; i < n; ++i) {
    int b = -1;
    for (int v = 0; v < n; ++v)
      if (!done[v] && (b < 0 || ns[v] > ns[b] || (ns[v] == ns[b] && deg[v] > deg[b]))) b = v;
    word *sb = sat + (size_t)b * SW;
    int c = 0; while (BTST(sb, c)) ++c;
    if (c + 1 > k) k = c + 1;
    colof[b] = c; done[b] = 1; seq[i] = b;
    const word *r = A + (size_t)b * W;
    for (int w = 0; w < W; ++w)
      for (word x = r[w]; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        word *su = sat + (size_t)u * SW;
        if (!BTST(su, c)) { BSET(su, c); ++ns[u]; }
      }
  }
  free(sat); free(ns); free(done);
  return k;
}

// iterated greedy (Culberson): recolour with the classes as blocks in a new order; never worse
static int iterated(int *seq, int k, double tend, long long *iters)
{
  int *cnt = (int *)malloc(sizeof(int) * (n + 1)), *ord = (int *)malloc(sizeof(int) * (n + 1));
  int *nxt = (int *)malloc(sizeof(int) * n);
  long long it = 0;
  while (now() < tend && k > 1) {
    k = greedy(seq);
    for (int c = 0; c < k; ++c) { cnt[c] = 0; ord[c] = c; }
    for (int v = 0; v < n; ++v) ++cnt[colof[v]];
    int mode = rnd() % 10;
    if (mode < 5) {                                  // largest classes first
      for (int i = 1; i < k; ++i) { int x = ord[i], j = i; while (j > 0 && cnt[ord[j - 1]] < cnt[x]) { ord[j] = ord[j - 1]; --j; } ord[j] = x; }
    } else if (mode < 8) {                           // reverse
      for (int i = 0; i < k; ++i) ord[i] = k - 1 - i;
    } else {                                         // random
      for (int i = k - 1; i > 0; --i) { int j = rnd() % (i + 1), t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    }
    int p = 0;
    for (int i = 0; i < k; ++i) for (int v = 0; v < n; ++v) if (colof[v] == ord[i]) nxt[p++] = v;
    memcpy(seq, nxt, sizeof(int) * n);
    ++it;
  }
  k = greedy(seq);
  *iters = it;
  free(cnt); free(ord); free(nxt);
  return k;
}

// ---------------- clique heuristics ----------------
static int best; static int *bestC;
static double tbest, tstart;
static void take(const int *c, int sz)
{
  if (sz <= best) return;
  for (int i = 0; i < sz; ++i) bestC[i] = c[i];
  best = sz; tbest = now() - tstart;
}

static void greedy_cliques(double tend)
{
  int *c = (int *)malloc(sizeof(int) * (n + 1)); word *P = (word *)malloc(sizeof(word) * W);
  for (int s = 0; s < n; ++s) {                     // static greedy: lowest index candidate
    if (deg[s] + 1 <= best) continue;
    int sz = 0; c[sz++] = s;
    bs_copy(P, A + (size_t)s * W, W);
    int v;
    while ((v = bs_first(P, W)) >= 0) { c[sz++] = v; const word *r = A + (size_t)v * W; for (int w = 0; w < W; ++w) P[w] &= r[w]; }
    take(c, sz);
  }
  for (int s = 0; s < n && now() < tend; ++s) {     // dynamic greedy: most candidate neighbours
    if (deg[s] + 1 <= best) continue;
    int sz = 0; c[sz++] = s;
    bs_copy(P, A + (size_t)s * W, W);
    while (!bs_empty(P, W)) {
      int bv = -1, bc = -1;
      for (int w = 0; w < W; ++w)
        for (word x = P[w]; x; x &= x - 1) { int u = (w << 6) + ctz64(x); int cc = bs_and_count(A + (size_t)u * W, P, W); if (cc > bc) { bc = cc; bv = u; } }
      if (sz + 1 + bc <= best) break;
      c[sz++] = bv; const word *r = A + (size_t)bv * W;
      for (int w = 0; w < W; ++w) P[w] &= r[w];
    }
    take(c, sz);
  }
  free(c); free(P);
}

// k-fixed tabu search (from cl2 heur.cpp): S is a k-subset, f = edges inside S
static char *inS;
static int *dS, *Sl, *Spos, *candA, *candB;
static long long *tabu;
static void ls_add(int v)
{ inS[v] = 1; const word *r = A + (size_t)v * W; for (int w = 0; w < W; ++w) for (word x = r[w]; x; x &= x - 1) ++dS[(w << 6) + ctz64(x)]; }
static void ls_remove(int v)
{ inS[v] = 0; const word *r = A + (size_t)v * W; for (int w = 0; w < W; ++w) for (word x = r[w]; x; x &= x - 1) --dS[(w << 6) + ctz64(x)]; }
static long long ls_init(int k, word *P)
{
  for (int v = 0; v < n; ++v) { inS[v] = 0; dS[v] = 0; }
  int s = rnd() % n, mm = 0;
  Sl[mm++] = s; ls_add(s);
  bs_copy(P, A + (size_t)s * W, W);
  while (mm < k) {
    int c = bs_count(P, W);
    if (c == 0) break;
    int t = rnd() % c, v = -1;
    for (int w = 0; w < W && v < 0; ++w) for (word x = P[w]; x; x &= x - 1) if (t-- == 0) { v = (w << 6) + ctz64(x); break; }
    Sl[mm++] = v; ls_add(v);
    const word *r = A + (size_t)v * W; for (int w = 0; w < W; ++w) P[w] &= r[w];
  }
  while (mm < k) {
    int bd = -1, nb = 0;
    for (int v = 0; v < n; ++v) if (!inS[v]) { if (dS[v] > bd) { bd = dS[v]; nb = 0; } if (dS[v] == bd) candB[nb++] = v; }
    int v = candB[rnd() % nb]; Sl[mm++] = v; ls_add(v);
  }
  long long f = 0;
  for (int i = 0; i < k; ++i) { f += dS[Sl[i]]; Spos[Sl[i]] = i; }
  return f / 2;
}
static long long st_moves, st_restarts;
static int kfixed(int k, double tend, word *P)
{
  long long target = (long long)k * (k - 1) / 2;
  long long f = ls_init(k, P), bestf = f, it = 0, noimp = 0, L = 4000 + 10LL * n;
  for (int v = 0; v < n; ++v) tabu[v] = 0;
  for (;;) {
    if (f == target) { st_moves += it; return 1; }
    if ((it & 255) == 0 && now() > tend) { st_moves += it; return 0; }
    int mind = 0x7fffffff, maxd = -1, na = 0, nb = 0;
    for (int i = 0; i < k; ++i) { int u = Sl[i]; if (tabu[u] > it) continue; if (dS[u] < mind) { mind = dS[u]; na = 0; } if (dS[u] == mind) candA[na++] = u; }
    for (int v = 0; v < n; ++v) { if (inS[v] || tabu[v] > it) continue; if (dS[v] > maxd) { maxd = dS[v]; nb = 0; } if (dS[v] == maxd) candB[nb++] = v; }
    if (na == 0 || nb == 0) { f = ls_init(k, P); bestf = f; noimp = 0; ++it; ++st_restarts; continue; }
    int u = candA[rnd() % na], v = candB[rnd() % nb];
    for (int t = 0; t < 8 && BTST(A + (size_t)u * W, v); ++t) { u = candA[rnd() % na]; v = candB[rnd() % nb]; }
    int adj = (int)BTST(A + (size_t)u * W, v);
    f += dS[v] - dS[u] - adj;
    int p = Spos[u];
    ls_remove(u); ls_add(v);
    Sl[p] = v; Spos[v] = p;
    long long miss = target - f;
    long long Tu = 7 + rnd() % (miss > 2 ? miss : 2);
    tabu[u] = it + Tu; tabu[v] = it + (long long)(0.6 * Tu);
    if (f > bestf) { bestf = f; noimp = 0; }
    else if (++noimp > L) { f = ls_init(k, P); bestf = f; noimp = 0; ++st_restarts; for (int x = 0; x < n; ++x) tabu[x] = 0; }
    ++it;
  }
}

static void tabu_search(int ub, double tend)
{
  inS = (char *)malloc(n); dS = (int *)malloc(sizeof(int) * n);
  Sl = (int *)malloc(sizeof(int) * (n + 1)); Spos = (int *)malloc(sizeof(int) * n);
  candA = (int *)malloc(sizeof(int) * n); candB = (int *)malloc(sizeof(int) * n);
  tabu = (long long *)malloc(sizeof(long long) * n);
  word *P = (word *)malloc(sizeof(word) * W);
  for (int k = best + 1; k <= ub && now() < tend; ++k) {
    if (!kfixed(k, tend, P)) break;
    take(Sl, k);
  }
  free(inS); free(dS); free(Sl); free(Spos); free(candA); free(candB); free(tabu); free(P);
}

// NuMVC on the complement (from cl2 heur.cpp numvc_complement; idea: Cai, Su, Luo, Sattar, JAIR 46,
// 2013): a vertex cover of the complement is the complement of a clique.  Edge weights with forgetting,
// configuration checking, two-stage exchange.  Starts from the best clique; stops at ub or tend.
static int *ne_u, *ne_v, *ewt, *unc, *upos, nunc, *vedge, *vbeg;
static long long *dsc, *stamp;
static char *inV, *conf;
static long long st_nvsteps;
static void nv_uncover(int e) { upos[e] = nunc; unc[nunc++] = e; }
static void nv_cover(int e) { int p = upos[e]; unc[p] = unc[--nunc]; upos[unc[p]] = p; upos[e] = -1; }
static void nv_add(int v, long long t)
{
  inV[v] = 1; dsc[v] = -dsc[v]; stamp[v] = t;
  for (int i = vbeg[v]; i < vbeg[v + 1]; ++i) {
    int e = vedge[i], z = ne_u[e] == v ? ne_v[e] : ne_u[e];
    if (!inV[z]) { dsc[z] -= ewt[e]; nv_cover(e); } else dsc[z] += ewt[e];
    conf[z] = 1;
  }
}
static void nv_remove(int v, long long t)
{
  inV[v] = 0; dsc[v] = -dsc[v]; stamp[v] = t; conf[v] = 0;
  for (int i = vbeg[v]; i < vbeg[v + 1]; ++i) {
    int e = vedge[i], z = ne_u[e] == v ? ne_v[e] : ne_u[e];
    if (!inV[z]) { dsc[z] += ewt[e]; nv_uncover(e); } else dsc[z] -= ewt[e];
    conf[z] = 1;
  }
}
static void numvc(int ub, double tend)
{
  long long tot = (long long)n * (n - 1) / 2 - m;          // complement edges
  if (n < 2 || tot <= 0 || tot > 200000000LL) return;
  int me = (int)tot;
  ne_u = (int *)malloc(sizeof(int) * (me + 1)); ne_v = (int *)malloc(sizeof(int) * (me + 1));
  ewt = (int *)malloc(sizeof(int) * (me + 1)); unc = (int *)malloc(sizeof(int) * (me + 1)); upos = (int *)malloc(sizeof(int) * (me + 1));
  vbeg = (int *)calloc(n + 2, sizeof(int)); vedge = (int *)malloc(sizeof(int) * (2 * (size_t)me + 1));
  dsc = (long long *)calloc(n, sizeof(long long)); stamp = (long long *)calloc(n, sizeof(long long));
  inV = (char *)calloc(n, 1); conf = (char *)malloc(n);
  int *c = (int *)malloc(sizeof(int) * (n + 1));
  if (!ne_u || !ne_v || !ewt || !unc || !upos || !vedge) die("out of memory (numvc)");
  int e = 0;
  for (int v = 0; v < n; ++v) {
    const word *r = A + (size_t)v * W;
    for (int w = (v >> 6); w < W; ++w) {
      word x = ~r[w];
      if (w == (v >> 6)) x &= (v & 63) == 63 ? 0 : (~0ULL << ((v & 63) + 1));
      if (w == W - 1 && (n & 63)) x &= (1ULL << (n & 63)) - 1;
      for (; x; x &= x - 1) { int u = (w << 6) + ctz64(x); ne_u[e] = v; ne_v[e] = u; ewt[e] = 1; ++vbeg[v + 1]; ++vbeg[u + 1]; ++e; }
    }
  }
  me = e;
  for (int v = 0; v < n; ++v) vbeg[v + 1] += vbeg[v];
  int *fill = (int *)malloc(sizeof(int) * (n + 1));
  memcpy(fill, vbeg, sizeof(int) * n);
  for (int i = 0; i < me; ++i) { vedge[fill[ne_u[i]]++] = i; vedge[fill[ne_v[i]]++] = i; }
  free(fill);
  char *inK = (char *)calloc(n, 1);
  for (int i = 0; i < best; ++i) inK[bestC[i]] = 1;
  nunc = 0;
  for (int i = 0; i < me; ++i) upos[i] = -1;
  for (int v = 0; v < n; ++v) { inV[v] = !inK[v]; conf[v] = 1; }
  for (int i = 0; i < me; ++i) {
    int a = ne_u[i], b = ne_v[i];
    if (!inV[a] && !inV[b]) { nv_uncover(i); dsc[a] += 1; dsc[b] += 1; }
    else if (inV[a] && !inV[b]) dsc[a] -= 1;
    else if (!inV[a] && inV[b]) dsc[b] -= 1;
  }
  while (nunc > 0) nv_add(ne_u[unc[0]], 0);
  int csz = 0; for (int v = 0; v < n; ++v) csz += inV[v];
  long long step = 0, wsum = me; double gamma = 0.5 * n, rho = 0.3;
  int tabu_rm = -1;                                  // the vertex added last may not be removed next
  while (best < ub && now() < tend) {
    if (nunc == 0) {                                 // a cover = a clique: record, then shrink
      if (n - csz > best) { int k = 0; for (int v = 0; v < n; ++v) if (!inV[v]) c[k++] = v; take(c, k); if (best >= ub) break; }
      int u = -1;
      for (int v = 0; v < n; ++v) if (inV[v] && (u < 0 || dsc[v] > dsc[u])) u = v;
      nv_remove(u, step); --csz;
      continue;
    }
    ++step;
    int u = -1;
    for (int v = 0; v < n; ++v)
      if (inV[v] && v != tabu_rm && (u < 0 || dsc[v] > dsc[u] || (dsc[v] == dsc[u] && stamp[v] < stamp[u]))) u = v;
    nv_remove(u, step);
    int ed = unc[rnd() % nunc], a = ne_u[ed], b = ne_v[ed], v;
    if (!conf[a]) v = b; else if (!conf[b]) v = a;
    else v = (dsc[a] > dsc[b] || (dsc[a] == dsc[b] && stamp[a] < stamp[b])) ? a : b;
    nv_add(v, step); tabu_rm = v;
    for (int i = 0; i < nunc; ++i) { int f = unc[i]; ++ewt[f]; ++dsc[ne_u[f]]; ++dsc[ne_v[f]]; }
    wsum += nunc;
    if (wsum > gamma * me) {                         // forgetting
      wsum = 0;
      for (int i = 0; i < me; ++i) { ewt[i] = (int)(rho * ewt[i]); if (ewt[i] < 1) ewt[i] = 1; wsum += ewt[i]; }
      for (int x = 0; x < n; ++x) dsc[x] = 0;
      for (int i = 0; i < me; ++i) {
        int p = ne_u[i], q = ne_v[i];
        if (!inV[p] && !inV[q]) { dsc[p] += ewt[i]; dsc[q] += ewt[i]; }
        else if (inV[p] && !inV[q]) dsc[p] -= ewt[i];
        else if (!inV[p] && inV[q]) dsc[q] -= ewt[i];
      }
    }
  }
  st_nvsteps += step;
  free(ne_u); free(ne_v); free(ewt); free(unc); free(upos); free(vbeg); free(vedge); free(dsc); free(stamp);
  free(inV); free(conf); free(c); free(inK);
}

// Partite tabu: with a colouring of k = ub classes, a k-clique takes exactly one vertex per class,
// so the search is a CSP: choose sel[c] in class c, minimise the non-adjacent pairs among the chosen.
// Min-conflicts tabu (idea: Galinier-Hao style tabu for CSP / colouring; own implementation).
// nc[v] = number of classes other than v's whose chosen vertex is NOT adjacent to v.
static long long st_ptmoves, st_ptrestarts, st_ptbest;
static void partite_tabu(int k, const int *col, double tend)
{
  int *cbeg = (int *)calloc(k + 1, sizeof(int)), *mem = (int *)malloc(sizeof(int) * n);
  for (int v = 0; v < n; ++v) ++cbeg[col[v] + 1];
  for (int c = 0; c < k; ++c) cbeg[c + 1] += cbeg[c];
  int *fill = (int *)malloc(sizeof(int) * (k + 1)); memcpy(fill, cbeg, sizeof(int) * (k + 1));
  for (int v = 0; v < n; ++v) mem[fill[col[v]]++] = v;
  free(fill);
  int *sel = (int *)malloc(sizeof(int) * k), *nc = (int *)malloc(sizeof(int) * n);
  long long *tb = (long long *)malloc(sizeof(long long) * n);
  int *mc = (int *)malloc(sizeof(int) * n), *mx = (int *)malloc(sizeof(int) * n);
  long long it = 0;
  while (now() < tend) {
    for (int c = 0; c < k; ++c) sel[c] = mem[cbeg[c] + rnd() % (cbeg[c + 1] - cbeg[c])];
    for (int v = 0; v < n; ++v) { nc[v] = 0; tb[v] = 0; }
    for (int c = 0; c < k; ++c) {
      const word *r = A + (size_t)sel[c] * W;
      for (int v = 0; v < n; ++v) if (col[v] != c && !BTST(r, v)) ++nc[v];
    }
    long long cost = 0; for (int c = 0; c < k; ++c) cost += nc[sel[c]];
    cost /= 2;
    long long bestcost = cost, noimp = 0, L = 20000 + 20LL * n;
    while (cost > 0 && noimp < L) {
      if ((it & 255) == 0 && now() > tend) break;
      ++it;
      int bd = 0x7fffffff, nm = 0, ncf = 0;
      for (int c = 0; c < k; ++c) {
        int o = sel[c];
        if (nc[o] == 0) continue;
        ++ncf;
        for (int i = cbeg[c]; i < cbeg[c + 1]; ++i) {
          int x = mem[i];
          if (x == o) continue;
          int d = nc[x] - nc[o];
          if (tb[x] > it && cost + d >= bestcost) continue;    // tabu unless it beats the best
          if (d < bd) { bd = d; nm = 0; }
          if (d == bd) { mc[nm] = c; mx[nm] = x; ++nm; }
        }
      }
      if (nm == 0) { ++noimp; continue; }
      int j = rnd() % nm, c = mc[j], x = mx[j], o = sel[c];
      const word *ro = A + (size_t)o * W, *rx = A + (size_t)x * W;
      for (int v = 0; v < n; ++v)
        if (col[v] != c) nc[v] += (int)!BTST(rx, v) - (int)!BTST(ro, v);
      sel[c] = x; cost += bd;
      tb[o] = it + 10 + rnd() % 10 + ncf;
      if (cost < bestcost) { bestcost = cost; noimp = 0; } else ++noimp;
      if (cost < st_ptbest) st_ptbest = cost;
    }
    st_ptmoves = it;
    if (cost == 0) { take(sel, k); break; }
    ++st_ptrestarts;
  }
  free(cbeg); free(mem); free(sel); free(nc); free(tb); free(mc); free(mx);
}

// Weighted partite search: the same CSP (one vertex per class of a k-colouring), but driven like NuMVC.
// A conflict is a non-adjacent pair of chosen vertices; every non-adjacent pair of vertices in different
// classes carries a weight.  Step: take a random conflict, re-choose the value of one of its two classes to
// the vertex of least weighted conflict (vertex tabu, ties by age), then raise the weight of every
// remaining conflict by one; weights shrink (x rho) when their average exceeds gamma.  Work per step is
// proportional to the non-neighbours of the two vertices exchanged, not to n.
static long long st_wpsteps; static int st_wpbest;
static void partite_weighted(int k, const int *col, double tend)
{
  int *cbeg = (int *)calloc(k + 1, sizeof(int)), *mem = (int *)malloc(sizeof(int) * n);
  for (int v = 0; v < n; ++v) ++cbeg[col[v] + 1];
  for (int c = 0; c < k; ++c) cbeg[c + 1] += cbeg[c];
  int *fill = (int *)malloc(sizeof(int) * (n + 1)); memcpy(fill, cbeg, sizeof(int) * (k + 1));
  for (int v = 0; v < n; ++v) mem[fill[col[v]]++] = v;
  // non-adjacent pairs in different classes: CSR with edge ids
  int *nb = (int *)calloc(n + 1, sizeof(int));
  long long E = 0;
  for (int v = 0; v < n; ++v)
    for (int u = v + 1; u < n; ++u)
      if (col[u] != col[v] && !BTST(A + (size_t)v * W, u)) { ++nb[v + 1]; ++nb[u + 1]; ++E; }
  if (E > 300000000LL) { free(cbeg); free(mem); free(fill); free(nb); return; }
  for (int v = 0; v < n; ++v) nb[v + 1] += nb[v];
  int *adj = (int *)malloc(sizeof(int) * (2 * E + 1)), *aid = (int *)malloc(sizeof(int) * (2 * E + 1));
  int *eu = (int *)malloc(sizeof(int) * (E + 1)), *ev = (int *)malloc(sizeof(int) * (E + 1));
  int *w = (int *)malloc(sizeof(int) * (E + 1)), *vpos = (int *)malloc(sizeof(int) * (E + 1));
  if (!adj || !aid || !eu || !ev || !w || !vpos) die("out of memory (partite_weighted)");
  memcpy(fill, nb, sizeof(int) * n);
  long long e = 0;
  for (int v = 0; v < n; ++v)
    for (int u = v + 1; u < n; ++u)
      if (col[u] != col[v] && !BTST(A + (size_t)v * W, u)) {
        eu[e] = v; ev[e] = u; w[e] = 1;
        adj[fill[v]] = u; aid[fill[v]++] = (int)e; adj[fill[u]] = v; aid[fill[u]++] = (int)e; ++e;
      }
  int *sel = (int *)malloc(sizeof(int) * k), *viol = (int *)malloc(sizeof(int) * (E + 1)), nviol = 0;
  char *insel = (char *)calloc(n, 1);
  long long *wnc = (long long *)calloc(n, sizeof(long long)), *tb = (long long *)calloc(n, sizeof(long long));
  long long *stamp = (long long *)calloc(n, sizeof(long long));
  for (long long i = 0; i < E; ++i) vpos[i] = -1;
  for (int c = 0; c < k; ++c) {                  // start: best clique's vertices where possible, else random
    sel[c] = -1;
  }
  for (int i = 0; i < best; ++i) if (sel[col[bestC[i]]] < 0) sel[col[bestC[i]]] = bestC[i];
  for (int c = 0; c < k; ++c) if (sel[c] < 0) sel[c] = mem[cbeg[c] + rnd() % (cbeg[c + 1] - cbeg[c])];
  for (int c = 0; c < k; ++c) {
    int s = sel[c]; insel[s] = 1;
    for (int i = nb[s]; i < nb[s + 1]; ++i) {
      int u = adj[i], id = aid[i];
      wnc[u] += w[id];
      if (insel[u] && vpos[id] < 0) { vpos[id] = nviol; viol[nviol++] = id; }
    }
  }
  const char *ge = getenv("BHL_G"), *re = getenv("BHL_R"), *te = getenv("BHL_T"), *me = getenv("BHL_M");
  long long step = 0, wsum = E; double gamma = (ge ? atof(ge) : 0.5) * n, rho = re ? atof(re) : 0.3;
  int tdiv = te ? atoi(te) : 2, wmode = me ? atoi(me) : 0;
  const char *xe = getenv("BHL_X"); double rlen = xe ? atof(xe) : 0, rnext = rlen;   // restart after rlen steps, x1.5 each time (0: never)
  int bestv = nviol;
  while (nviol > 0) {
    if ((step & 1023) == 0 && now() > tend) break;
    ++step;
    if (rlen > 0 && step > rnext) {                // restart: new random values, weights reset
      rnext = step + (rlen *= 1.5);
      for (int c = 0; c < k; ++c) insel[sel[c]] = 0;
      for (long long i = 0; i < E; ++i) { w[i] = 1; vpos[i] = -1; }
      wsum = E; nviol = 0;
      for (int v = 0; v < n; ++v) { wnc[v] = 0; tb[v] = 0; }
      for (int c = 0; c < k; ++c) sel[c] = mem[cbeg[c] + rnd() % (cbeg[c + 1] - cbeg[c])];
      for (int c = 0; c < k; ++c) {
        int s = sel[c]; insel[s] = 1;
        for (int i = nb[s]; i < nb[s + 1]; ++i) { int u = adj[i], f = aid[i]; wnc[u] += w[f]; if (insel[u] && vpos[f] < 0) { vpos[f] = nviol; viol[nviol++] = f; } }
      }
      continue;
    }
    int id = viol[rnd() % nviol];
    int bx = -1, bc = -1; long long bd = 0;
    for (int side = 0; side < 2; ++side) {
      int c = col[side ? ev[id] : eu[id]], o = sel[c];
      for (int i = cbeg[c]; i < cbeg[c + 1]; ++i) {
        int x = mem[i];
        if (x == o || tb[x] > step) continue;
        long long d = wnc[x] - wnc[o];
        if (bx < 0 || d < bd || (d == bd && stamp[x] < stamp[bx])) { bx = x; bc = c; bd = d; }
      }
    }
    if (bx < 0) continue;
    int o = sel[bc];
    insel[o] = 0;
    for (int i = nb[o]; i < nb[o + 1]; ++i) {
      int u = adj[i], f = aid[i];
      wnc[u] -= w[f];
      if (vpos[f] >= 0) { int p = vpos[f]; viol[p] = viol[--nviol]; vpos[viol[p]] = p; vpos[f] = -1; }
    }
    sel[bc] = bx; insel[bx] = 1;
    for (int i = nb[bx]; i < nb[bx + 1]; ++i) {
      int u = adj[i], f = aid[i];
      wnc[u] += w[f];
      if (insel[u]) { vpos[f] = nviol; viol[nviol++] = f; }
    }
    tb[o] = step + 1 + (tdiv ? (cbeg[bc + 1] - cbeg[bc]) / tdiv : 0) + rnd() % 3; stamp[o] = stamp[bx] = step;
    if (nviol < bestv) bestv = nviol;
    if (wmode == 1 && bd < 0) continue;            // weights only at local minima
    for (int i = 0; i < nviol; ++i) { int f = viol[i]; ++w[f]; ++wnc[eu[f]]; ++wnc[ev[f]]; }
    wsum += nviol;
    if (wsum > gamma * E) {                          // forgetting, then recompute wnc
      wsum = 0;
      for (long long i = 0; i < E; ++i) { w[i] = (int)(rho * w[i]); if (w[i] < 1) w[i] = 1; wsum += w[i]; }
      for (int v = 0; v < n; ++v) wnc[v] = 0;
      for (int c = 0; c < k; ++c) { int s = sel[c]; for (int i = nb[s]; i < nb[s + 1]; ++i) wnc[adj[i]] += w[aid[i]]; }
    }
  }
  st_wpsteps += step; if (bestv < st_wpbest) st_wpbest = bestv;
  if (nviol == 0) take(sel, k);
  free(cbeg); free(mem); free(fill); free(nb); free(adj); free(aid); free(eu); free(ev); free(w); free(vpos);
  free(sel); free(viol); free(insel); free(wnc); free(tb); free(stamp);
}

static int check_clique(const int *c, int sz)
{
  for (int i = 0; i < sz; ++i) for (int j = i + 1; j < sz; ++j) if (!BTST(A + (size_t)c[i] * W, c[j])) return 0;
  return 1;
}

// ---------------- main ----------------
int main(int argc, char **argv)
{
  double T = 60, Tc = -1; int quiet = 0, mask = 7; unsigned long long seed = 1;
  int a = 1;
  for (; a < argc && argv[a][0] == '-'; ++a) {
    if (!strcmp(argv[a], "-t") && a + 1 < argc) T = atof(argv[++a]);
    else if (!strcmp(argv[a], "-c") && a + 1 < argc) Tc = atof(argv[++a]);
    else if (!strcmp(argv[a], "-s") && a + 1 < argc) seed = strtoull(argv[++a], 0, 10);
    else if (!strcmp(argv[a], "-q")) quiet = 1;
    else if (!strcmp(argv[a], "-m") && a + 1 < argc) mask = atoi(argv[++a]);
    else die("usage: bhl [-t secs] [-c secs] [-s seed] [-m mask] [-q] file...");
  }
  if (Tc < 0) Tc = 0.1 * T;
  if (quiet) printf("# file n density seqUB slUB dsatUB igUB UB LB omega_proved verdict tLB\n");
  for (; a < argc; ++a) {
    rs = 0x2545F4914F6CDD1DULL ^ (seed * 0x9E3779B97F4A7C15ULL); if (!rs) rs = 1;
    tstart = now();
    if (!read_graph(argv[a])) { printf("%s ERR\n", argv[a]); continue; }
    double tread = now() - tstart;
    cls = (word *)malloc(sizeof(word) * (size_t)(n + 1) * W); colof = (int *)malloc(sizeof(int) * (n + 1));
    int *seq = (int *)malloc(sizeof(int) * (n + 1));
    for (int v = 0; v < n; ++v) seq[v] = v;
    int kseq = greedy(seq);
    smallest_last(seq); int ksl = greedy(seq);
    int kds = dsatur(seq);
    int *bseq = (int *)malloc(sizeof(int) * (n + 1));
    if (kds <= ksl) memcpy(bseq, seq, sizeof(int) * n); else smallest_last(bseq);
    long long igit = 0;
    int kig = iterated(bseq, kds < ksl ? kds : ksl, now() + Tc, &igit);
    int ub = kseq;
    if (ksl < ub) ub = ksl;
    if (kds < ub) ub = kds;
    if (kig < ub) ub = kig;
    double tcol = now() - tstart;
    int *pcol = (int *)malloc(sizeof(int) * (n + 1));      // a colouring with ub classes, for partite tabu
    if (kseq == ub) for (int v = 0; v < n; ++v) seq[v] = v; else memcpy(seq, bseq, sizeof(int) * n);
    if (greedy(seq) != ub) die("internal error: colouring not reproduced");
    memcpy(pcol, colof, sizeof(int) * n);

    best = 0; bestC = (int *)malloc(sizeof(int) * (n + 1)); st_moves = st_restarts = st_nvsteps = 0;
    double tend = tstart + T;
    greedy_cliques(now() + 0.1 * (tend - now()));   // dynamic greedy is slow on big dense graphs
    int lbgreedy = best;
    st_ptmoves = st_ptrestarts = 0; st_ptbest = 1LL << 60;
    st_wpsteps = 0; st_wpbest = 0x7fffffff;
    if (best < ub && (mask & 8)) partite_weighted(ub, pcol, (mask & 7) ? now() + 0.5 * (tend - now()) : tend);
    int lbwp = best;
    if (best < ub && (mask & 1)) partite_tabu(ub, pcol, (mask & 6) ? now() + 0.5 * (tend - now()) : tend);
    int lbpart = best;
    if (best < ub && (mask & 2)) tabu_search(ub, (mask & 4) ? now() + 0.3 * (tend - now()) : tend);
    int lbtabu = best;
    if (best < ub && (mask & 4)) numvc(ub, tend);
    if (!check_clique(bestC, best)) die("internal error: clique check failed");
    const char *b = strrchr(argv[a], '/'); b = b ? b + 1 : argv[a];
    double dens = n > 1 ? 2.0 * m / ((double)n * (n - 1)) : 0;
    const char *verdict = best == kseq ? "BHOSLIB-LIKE" : best == ub ? "omega-by-colouring" : "open";
    if (quiet)
      printf("%s %d %.4f %d %d %d %d %d %d %s %s %.2f\n", b, n, dens, kseq, ksl, kds, kig, ub, best,
             best == ub ? "yes" : "no", verdict, tbest);
    else {
      printf("%s: n %d, m %lld, density %.4f (read %.2f s)\n", b, n, m, dens, tread);
      printf("  colours: input order %d, smallest-last %d, DSATUR %d, iterated greedy %d (%lld rounds)  -> UB %d (%.2f s)\n",
             kseq, ksl, kds, kig, igit, ub, tcol);
      printf("  clique:  greedy %d, weighted partite %d (%lld steps, min conflicts %d), partite tabu %d (%lld moves, %lld restarts, min conflicts %lld), k-fixed tabu %d (%lld moves), NuMVC -> LB %d at %.2f s (%lld steps)\n",
             lbgreedy, lbwp, st_wpsteps, st_wpbest == 0x7fffffff ? -1 : st_wpbest, lbpart, st_ptmoves, st_ptrestarts, st_ptbest, lbtabu, st_moves, best, tbest, st_nvsteps);
      if (best == kseq)
        printf("  VERDICT: BHOSLIB-like. omega = %d is proved by ONE sequential colouring in input order;\n"
               "           no branching is needed, only the clique has to be found (a heuristic task).\n", best);
      else if (best == ub)
        printf("  VERDICT: omega = %d proved by colouring + heuristic (input-order colouring gives %d).\n", best, kseq);
      else
        printf("  VERDICT: open: %d <= omega <= %d (input-order colouring %d).\n", best, ub, kseq);
    }
    fflush(stdout);
    free(A); free(deg); free(cls); free(colof); free(seq); free(bseq); free(bestC); free(pcol);
  }
  return 0;
}
