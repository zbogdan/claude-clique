// order.cpp -- colour-sorted initial vertex ordering.
//
// A good colouring of the whole graph is computed by iterated greedy (Culberson): colour
// sequentially, then recolour visiting the vertices class by class in a new class order.
// Greedy colouring that visits the classes of a k-colouring one after the other never uses more
// than k colours, so the colour count never increases.  The vertices are then numbered class
// by class.  Since the bitset colouring at every search node scans vertices in index order, any
// subproblem is then coloured with at most as many colours as this colouring restricted to it.
#include "cl2.h"

// greedy sequential colouring of the vertices in seq[0..n-1]; returns #colours, cl[v] = class
static int greedy(const word *adj, int n, int W, const int *seq, int *cl, word *cb)
{
  int k = 0;
  for (int i = 0; i < n; ++i) {
    int v = seq[i];
    const word *r = adj + (size_t)v * W;
    int c = 0;
    while (c < k && !bs_and_empty(cb + (size_t)c * W, r, W)) ++c;
    if (c == k) bs_zero(cb + (size_t)k++ * W, W);
    BSET(cb + (size_t)c * W, v);
    cl[v] = c;
  }
  return k;
}

// number of colours of the greedy sequential colouring of seq[0..n-1]
int greedy_count(const word *adj, int n, int W, const int *seq)
{
  if (n == 0) return 0;
  int *cl = (int *)malloc(sizeof(int) * n);
  word *cb = (word *)malloc(sizeof(word) * (size_t)(n + 1) * W);
  int k = greedy(adj, n, W, seq, cl, cb);
  free(cl); free(cb);
  return k;
}

// init: starting sequence (e.g. degeneracy order); out: vertices class by class.
// Returns the number of colours of the colouring used.
int colour_order(const word *adj, int n, int W, const int *init, int *out, int iters, double tbudget, int *k0)
{
  if (n == 0) { if (k0) *k0 = 0; return 0; }
  int *cl = (int *)malloc(sizeof(int) * n), *seq = (int *)malloc(sizeof(int) * n);
  int *bestseq = (int *)malloc(sizeof(int) * n), *csz = (int *)malloc(sizeof(int) * (n + 1));
  int *cord = (int *)malloc(sizeof(int) * (n + 1)), *start = (int *)malloc(sizeof(int) * (n + 1));
  word *cb = (word *)malloc(sizeof(word) * (size_t)(n + 1) * W);
  double ts = now();
  memcpy(seq, init, sizeof(int) * n);
  int k = greedy(adj, n, W, seq, cl, cb), bestk = n + 1;
  if (k0) *k0 = k;
  unsigned rs = 12345;
  int lastimp = 0;
  for (int it = 0; ; ++it) {
    // bucket the vertices by class, in the order they were visited (keeps relative order)
    for (int c = 0; c <= k; ++c) csz[c] = 0;
    for (int i = 0; i < n; ++i) ++csz[cl[seq[i]]];
    // class order: alternate largest-first, reverse, and random (Culberson's mix)
    for (int c = 0; c < k; ++c) cord[c] = c;
    int mode = it % 3;
    if (mode == 0) {                       // decreasing size (insertion sort, k is small)
      for (int a = 1; a < k; ++a) {
        int x = cord[a], b = a - 1;
        while (b >= 0 && csz[cord[b]] < csz[x]) { cord[b + 1] = cord[b]; --b; }
        cord[b + 1] = x;
      }
    } else if (mode == 1) {                // reverse
      for (int a = 0; a < k / 2; ++a) { int t = cord[a]; cord[a] = cord[k - 1 - a]; cord[k - 1 - a] = t; }
    } else {                               // random
      for (int a = k - 1; a > 0; --a) {
        rs = rs * 1103515245u + 12345u;
        int b = (rs >> 8) % (a + 1), t = cord[a]; cord[a] = cord[b]; cord[b] = t;
      }
    }
    int pos = 0;
    for (int a = 0; a < k; ++a) { start[cord[a]] = pos; pos += csz[cord[a]]; }
    for (int i = 0; i < n; ++i) { int v = seq[i]; out[start[cl[v]]++] = v; }   // out: scratch
    memcpy(seq, out, sizeof(int) * n);
    // seq is now class by class; greedy over it uses at most k colours
    if (k < bestk) { bestk = k; lastimp = it; memcpy(bestseq, seq, sizeof(int) * n); }
    if (it >= iters || it - lastimp > 300 || now() - ts > tbudget) break;
    k = greedy(adj, n, W, seq, cl, cb);
  }
  memcpy(out, bestseq, sizeof(int) * n);
  free(cl); free(seq); free(bestseq); free(csz); free(cord); free(start); free(cb);
  return bestk;
}

// Tabu search for a k-colouring (TabuCol, Hertz & de Werra): colour classes may conflict; a move
// recolours one conflicting vertex, the best non-tabu move is taken (aspiration: a new best
// conflict count); moving v back to its old colour is tabu for 0.6 * conflicts + random(10) moves.
// seq: vertices class by class of a colouring with more than k classes (as from colour_order);
// the vertices of its classes beyond k start in their least conflicting class.  On success seq
// is rewritten class by class (k classes) and 1 is returned; 0 at the time or move limit.
int colour_tabu(const word *adj, int n, int W, int *seq, int k, double tbudget, long long maxit)
{
  if (n == 0 || k <= 0) return 0;
  int *col = (int *)malloc(sizeof(int) * n), *g = (int *)calloc((size_t)n * k, sizeof(int));
  long long *tb = (long long *)calloc((size_t)n * k, sizeof(long long));
  int *cs = (int *)calloc(k + 1, sizeof(int));
  unsigned long long rs = 0x9E3779B97F4A7C15ULL;
  // initial colouring: greedy over seq restricted to k classes (overflow -> least conflicting)
  word *cb = (word *)calloc((size_t)k * W, sizeof(word));
  for (int i = 0; i < n; ++i) {
    int v = seq[i], c = 0;
    const word *r = adj + (size_t)v * W;
    while (c < k && !bs_and_empty(cb + (size_t)c * W, r, W)) ++c;
    if (c == k) {
      int bc = 0, bn = 0x7fffffff;
      for (int d = 0; d < k; ++d) { int m = bs_and_count(cb + (size_t)d * W, r, W); if (m < bn) { bn = m; bc = d; } }
      c = bc;
    }
    BSET(cb + (size_t)c * W, v); col[v] = c;
  }
  free(cb);
  long long conf = 0;
  for (int v = 0; v < n; ++v) {
    const word *r = adj + (size_t)v * W;
    for (int w = 0; w < W; ++w)
      for (word x = r[w]; x; x &= x - 1) { int u = (w << 6) + ctz64(x); ++g[(size_t)v * k + col[u]]; }
  }
  for (int v = 0; v < n; ++v) conf += g[(size_t)v * k + col[v]];
  conf /= 2;
  long long bestconf = conf;
  double ts = now();
  int *cv = (int *)malloc(sizeof(int) * n);
  long long it;
  for (it = 0; conf > 0 && it < maxit; ++it) {
    if ((it & 255) == 0 && now() - ts > tbudget) break;
    int nc = 0;
    for (int v = 0; v < n; ++v) if (g[(size_t)v * k + col[v]] > 0) cv[nc++] = v;
    int bd = 0x7fffffff, bv = -1, bcol = -1, ties = 0;
    for (int i = 0; i < nc; ++i) {
      int v = cv[i]; const int *gv = g + (size_t)v * k; int g0 = gv[col[v]];
      for (int c = 0; c < k; ++c) {
        if (c == col[v]) continue;
        int d = gv[c] - g0;
        if (tb[(size_t)v * k + c] > it && !(conf + d < bestconf)) continue;
        if (d < bd) { bd = d; bv = v; bcol = c; ties = 1; }
        else if (d == bd) {
          rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17;
          if ((rs >> 16) % ++ties == 0) { bv = v; bcol = c; }
        }
      }
    }
    if (bv < 0) continue;                  // everything tabu: wait for tenures to expire
    int old = col[bv];
    col[bv] = bcol; conf += bd;
    rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17;
    tb[(size_t)bv * k + old] = it + (long long)(0.6 * nc) + (long long)((rs >> 16) % 10) + 1;
    const word *r = adj + (size_t)bv * W;
    for (int w = 0; w < W; ++w)
      for (word x = r[w]; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        --g[(size_t)u * k + old]; ++g[(size_t)u * k + bcol];
      }
    if (conf < bestconf) bestconf = conf;
  }
  int ok = conf == 0;
  if (ok) {                                // seq: class by class
    for (int v = 0; v < n; ++v) ++cs[col[v] + 1];
    for (int c = 0; c < k; ++c) cs[c + 1] += cs[c];
    for (int v = 0; v < n; ++v) seq[cs[col[v]]++] = v;
  }
  free(col); free(g); free(tb); free(cs); free(cv);
  return ok;
}

// Sequential maximum independent sets (as in the COLOR initial order of CliSAT, San Segundo et al.
// 2023; own implementation): I1 = a maximum independent set of G, I2 = one of G - I1, ...; inside
// a class by non-increasing degree.  Each set is a maximum clique of the complement, found by a
// small colouring branch and bound with a node limit (on reaching it the best set found is taken).
static const word *mi_H;                     // complement rows
static int mi_W, mi_bestsz, mi_sz, *mi_best, *mi_cur;
static long long mi_nodes, mi_limit;

static void mi_expand(word *P)
{
  if (++mi_nodes > mi_limit) return;
  int cnt = bs_count(P, mi_W);
  if (cnt == 0) {
    if (mi_sz > mi_bestsz) { mi_bestsz = mi_sz; memcpy(mi_best, mi_cur, sizeof(int) * mi_sz); }
    return;
  }
  int *ord = (int *)malloc(sizeof(int) * 2 * cnt), *col = ord + cnt, m = 0, c = 0;
  word *U = (word *)malloc(sizeof(word) * 2 * mi_W), *Q = U + mi_W;
  bs_copy(U, P, mi_W);
  while (!bs_empty(U, mi_W)) {               // greedy colouring of P in the complement
    ++c; bs_copy(Q, U, mi_W);
    while (!bs_empty(Q, mi_W)) {
      int v = bs_first(Q, mi_W);
      BCLR(Q, v); BCLR(U, v);
      const word *h = mi_H + (size_t)v * mi_W;
      for (int w = 0; w < mi_W; ++w) Q[w] &= ~h[w];
      ord[m] = v; col[m++] = c;
    }
  }
  word *NP = (word *)malloc(sizeof(word) * mi_W);
  for (int i = m - 1; i >= 0 && mi_nodes <= mi_limit; --i) {
    if (mi_sz + col[i] <= mi_bestsz) break;
    int v = ord[i];
    bs_and(NP, P, mi_H + (size_t)v * mi_W, mi_W);
    mi_cur[mi_sz++] = v;
    mi_expand(NP);
    --mi_sz;
    BCLR(P, v);
  }
  free(NP); free(U); free(ord);
}

// out: vertices class by class; returns the number of classes (0 if the time budget ran out:
// out is then not valid).  nodelim: node limit per class.
int mis_order(const word *adj, int n, int W, int *out, long long nodelim, double tbudget, int *nexact)
{
  double ts = now();
  word *H = (word *)malloc(sizeof(word) * (size_t)n * W);
  for (int v = 0; v < n; ++v) {
    word *h = H + (size_t)v * W;
    for (int w = 0; w < W; ++w) h[w] = ~adj[(size_t)v * W + w];
    for (int u = n; u < W * 64; ++u) BCLR(h, u);
    BCLR(h, v);
  }
  int *deg = (int *)malloc(sizeof(int) * n);
  for (int v = 0; v < n; ++v) deg[v] = bs_count(adj + (size_t)v * W, W);
  word *R = (word *)malloc(sizeof(word) * W), *P = (word *)malloc(sizeof(word) * W);
  bs_zero(R, W);
  for (int v = 0; v < n; ++v) BSET(R, v);
  mi_H = H; mi_W = W;
  mi_best = (int *)malloc(sizeof(int) * (n + 1)); mi_cur = (int *)malloc(sizeof(int) * (n + 1));
  int pos = 0, k = 0, ex = 0;
  while (!bs_empty(R, W)) {
    if (now() - ts > tbudget) { k = 0; break; }
    bs_copy(P, R, W);
    mi_bestsz = 0; mi_sz = 0; mi_nodes = 0; mi_limit = nodelim;
    mi_expand(P);
    if (mi_nodes <= mi_limit) ++ex;
    for (int i = 1; i < mi_bestsz; ++i) {     // by non-increasing degree
      int v = mi_best[i], j = i;
      while (j > 0 && deg[mi_best[j - 1]] < deg[v]) { mi_best[j] = mi_best[j - 1]; --j; }
      mi_best[j] = v;
    }
    for (int i = 0; i < mi_bestsz; ++i) { out[pos++] = mi_best[i]; BCLR(R, mi_best[i]); }
    ++k;
  }
  if (nexact) *nexact = ex;
  free(H); free(deg); free(R); free(P); free(mi_best); free(mi_cur);
  return k;
}
