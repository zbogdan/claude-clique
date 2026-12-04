// color.cpp -- greedy bit-parallel colouring of a candidate set.
//
// colour_sort builds colour classes one at a time (each a maximal independent set of the
// still uncoloured vertices, scanned in index order).  Vertices in classes 1..kmin-1 can
// never complete a clique better than the incumbent on their own, so they are not branched
// on; they are kept as bitsets in cls[] (needed by recolouring and the SAT filter).
// Vertices in classes >= kmin are returned in ord[] with their colour in col[], in
// non-decreasing colour order.
#include "cl2.h"

word *cU, *cQ, *cZ, *cls;
int nlow, ncls;

// Try to move v (about to open a class >= kmin) into one of the low classes 0..nl-1:
// directly if it has no neighbour there, or by moving its unique neighbour w in class k1
// into another low class k2 where w has no neighbour (MCS "Re-NUMBER").  opt_rcmode 1 (default)
// tries only k2 > k1 as MCS does; 0 tries every other low class (about twice the cost).
// The members of the low classes are also kept as lists (mhead[c], mnext[v]): with many small
// classes (vc-exact_033: 1659 classes of 2-3 vertices spread over 69 words) a word scan of every
// class per vertex dominated the run (95 % of the time); a list costs about two bit tests per class.
// Used when the classes are small against the row length (GW > 4 pc / kmin; per node): on ordinary
// dense graphs the word scan finds two conflicts in a word or two and the lists cost 15-30 %.
static int *mhead, *mnext, uselist;
static void lists_alloc(void)
{
  if (!mhead) { mhead = (int *)malloc(sizeof(int) * (N0 + 2)); mnext = (int *)malloc(sizeof(int) * (N0 + 2)); }
}
static inline void lpush(int c, int v) { mnext[v] = mhead[c]; mhead[c] = v; }
static void lremove(int c, int v)
{
  if (mhead[c] == v) { mhead[c] = mnext[v]; return; }
  for (int u = mhead[c]; u >= 0; u = mnext[u]) if (mnext[u] == v) { mnext[u] = mnext[v]; return; }
}
static int recolour_words(int v, int nl)
{
  const word *r = G + (size_t)v * GW;
  for (int k1 = 0; k1 < nl; ++k1) {
    word *c1 = cls + (size_t)k1 * GW;
    int cnt = 0, w1 = -1;
    for (int x = 0; x < GW; ++x) {
      word y = c1[x] & r[x];
      if (y) {
        cnt += popc(y);
        if (cnt > 1) break;
        w1 = (x << 6) + ctz64(y);
      }
    }
    if (cnt == 0) { BSET(c1, v); return 1; }
    if (cnt == 1) {
      const word *rw = G + (size_t)w1 * GW;
      for (int k2 = opt_rcmode ? k1 + 1 : 0; k2 < nl; ++k2) {
        if (k2 == k1) continue;
        word *c2 = cls + (size_t)k2 * GW;
        if (bs_and_empty(c2, rw, GW)) {
          BCLR(c1, w1); BSET(c1, v); BSET(c2, w1);
          return 1;
        }
      }
    }
  }
  return 0;
}
static int recolour(int v, int nl)
{
  if (!uselist) return recolour_words(v, nl);
  const word *r = G + (size_t)v * GW;
  for (int k1 = 0; k1 < nl; ++k1) {
    int cnt = 0, w1 = -1;
    for (int u = mhead[k1]; u >= 0; u = mnext[u])
      if (BTST(r, u)) { if (++cnt > 1) break; w1 = u; }
    word *c1 = cls + (size_t)k1 * GW;
    if (cnt == 0) { BSET(c1, v); lpush(k1, v); return 1; }
    if (cnt == 1) {
      const word *rw = G + (size_t)w1 * GW;
      for (int k2 = opt_rcmode ? k1 + 1 : 0; k2 < nl; ++k2) {
        if (k2 == k1) continue;
        int ok = 1;
        for (int u = mhead[k2]; u >= 0; u = mnext[u]) if (BTST(rw, u)) { ok = 0; break; }
        if (ok) {
          word *c2 = cls + (size_t)k2 * GW;
          BCLR(c1, w1); BSET(c1, v); BSET(c2, w1);
          lremove(k1, w1); lpush(k1, v); lpush(k2, w1);
          return 1;
        }
      }
    }
  }
  return 0;
}

int colour_sort(word *P, int pc, int kmin, int *ord, int *col)
{
  word *U = cU, *Q = cQ;
  bs_copy(U, P, GW);
  lists_alloc();
  int k = 0, cnt = 0, left = pc, wlo = 0;
  int nl = kmin - 1;                       // number of low classes wanted
  uselist = opt_recolour && (long long)GW * kmin > 4LL * pc;
  while (left > 0) {
    ++k;
    while (!U[wlo]) ++wlo;                 // first non-empty word of U
    for (int x = wlo; x < GW; ++x) Q[x] = U[x];
    if (k <= nl) {
      word *ck = cls + (size_t)(k - 1) * GW;
      bs_zero(ck, GW);
      mhead[k - 1] = -1;
      for (int w = wlo; w < GW; ++w)
        while (Q[w]) {
          int b = ctz64(Q[w]), v = (w << 6) + b;
          Q[w] &= Q[w] - 1;
          U[w] &= ~(1ULL << b);
          ck[w] |= 1ULL << b;
          if (uselist) lpush(k - 1, v);
          --left;
          const word *r = G + (size_t)v * GW;
          for (int x = w; x < GW; ++x) Q[x] &= ~r[x];
        }
    } else {
      int rc = opt_recolour && nl > 0;
      for (int w = wlo; w < GW; ++w)
        while (Q[w]) {
          int b = ctz64(Q[w]), v = (w << 6) + b;
          Q[w] &= Q[w] - 1;
          U[w] &= ~(1ULL << b);
          --left;
          if (rc && (++st_rcalls, recolour(v, nl))) { ++st_recoloured; continue; }
          const word *r = G + (size_t)v * GW;
          for (int x = w; x < GW; ++x) Q[x] &= ~r[x];
          ord[cnt] = v; col[cnt] = k; ++cnt;
        }
    }
  }
  nlow = k < nl ? k : nl;
  ncls = k;
  return cnt;
}

// Number of greedy colour classes of S, but stop counting once it reaches limit.
int colour_count(const word *S, int limit)
{
  word *U = cU, *Q = cQ;
  bs_copy(U, S, GW);
  int k = 0, wlo = 0;
  for (;;) {
    while (wlo < GW && !U[wlo]) ++wlo;
    if (wlo == GW || k >= limit) return k;
    ++k;
    for (int x = wlo; x < GW; ++x) Q[x] = U[x];
    for (int w = wlo; w < GW; ++w)
      while (Q[w]) {
        int b = ctz64(Q[w]), v = (w << 6) + b;
        Q[w] &= Q[w] - 1;
        U[w] &= ~(1ULL << b);
        const word *r = G + (size_t)v * GW;
        for (int x = w; x < GW; ++x) Q[x] &= ~r[x];
      }
  }
}

// ---------------------------------------------------------------------------------------
// Heavy colouring for nodes predicted to have large subtrees (see search.cpp, gate):
//  1. greedy colouring of P class by class (no k_min cut-off);
//  2. `passes` iterated-greedy passes: first-fit colouring visiting the vertices class by class,
//     classes in reverse order (even passes) or largest first (odd passes); visiting a legal
//     colouring's classes one after the other never needs more colours than it had;
//  3. the classes are sorted by size, largest first, and the first k_min-1 of them become the
//     low (never branched) classes: any nl classes give the bound omega(U) <= nl, and the largest
//     ones leave the fewest vertices to branch on;
//  4. the remaining vertices are offered to re-colouring and otherwise become branching vertices
//     with their class rank as colour.
// Output contract as colour_sort.
word *cls2;
static int *csize_, *corder_;

int colour_heavy(word *P, int pc, int kmin, int *ord, int *col, int passes)
{
  if (!csize_) { csize_ = (int *)malloc(sizeof(int) * (N0 + 2)); corder_ = (int *)malloc(sizeof(int) * (N0 + 2)); }
  word *A = cls, *B = cls2, *U = cU, *Q = cQ;
  int k = 0;
  bs_copy(U, P, GW);
  for (int left = pc; left > 0; ++k) {              // 1. class-by-class greedy
    word *ck = A + (size_t)k * GW;
    bs_zero(ck, GW);
    bs_copy(Q, U, GW);
    for (int w = 0; w < GW; ++w)
      while (Q[w]) {
        int b = ctz64(Q[w]), v = (w << 6) + b;
        Q[w] &= Q[w] - 1; U[w] &= ~(1ULL << b); ck[w] |= 1ULL << b; --left;
        const word *r = G + (size_t)v * GW;
        for (int x = w; x < GW; ++x) Q[x] &= ~r[x];
      }
  }
  for (int p = 0; p < passes; ++p) {                // 2. iterated greedy
    for (int c = 0; c < k; ++c) { corder_[c] = c; csize_[c] = bs_count(A + (size_t)c * GW, GW); }
    if (p % 2 == 0) {
      for (int a = 0; a < k / 2; ++a) { int t = corder_[a]; corder_[a] = corder_[k - 1 - a]; corder_[k - 1 - a] = t; }
    } else {
      for (int a = 1; a < k; ++a) {
        int x = corder_[a], b = a - 1;
        while (b >= 0 && csize_[corder_[b]] < csize_[x]) { corder_[b + 1] = corder_[b]; --b; }
        corder_[b + 1] = x;
      }
    }
    int k2 = 0;
    for (int a = 0; a < k; ++a) {
      const word *ca = A + (size_t)corder_[a] * GW;
      for (int w = 0; w < GW; ++w)
        for (word x = ca[w]; x; x &= x - 1) {
          int v = (w << 6) + ctz64(x), c = 0;
          const word *r = G + (size_t)v * GW;
          while (c < k2 && !bs_and_empty(B + (size_t)c * GW, r, GW)) ++c;
          if (c == k2) bs_zero(B + (size_t)k2++ * GW, GW);
          B[(size_t)c * GW + w] |= 1ULL << (v & 63);
        }
    }
    word *t = A; A = B; B = t; k = k2;
  }
  for (int c = 0; c < k; ++c) { corder_[c] = c; csize_[c] = bs_count(A + (size_t)c * GW, GW); }
  for (int a = 1; a < k && opt_hsort; ++a) {       // 3. largest classes first (--heavy-sort)
    int x = corder_[a], b = a - 1;
    while (b >= 0 && csize_[corder_[b]] < csize_[x]) { corder_[b + 1] = corder_[b]; --b; }
    corder_[b + 1] = x;
  }
  for (int a = 0; a < k; ++a) bs_copy(B + (size_t)a * GW, A + (size_t)corder_[a] * GW, GW);
  if (B != cls) memcpy(cls, B, sizeof(word) * (size_t)k * GW);
  int nl = kmin - 1, cnt = 0;
  if (nl > k) nl = k;
  int rc = opt_recolour && nl > 0;
  uselist = rc && (long long)GW * kmin > 4LL * pc;
  if (uselist) {                                    // member lists of the low classes
    lists_alloc();
    for (int c = 0; c < nl; ++c) {
      mhead[c] = -1;
      const word *cc = cls + (size_t)c * GW;
      for (int w = 0; w < GW; ++w) for (word x = cc[w]; x; x &= x - 1) lpush(c, (w << 6) + ctz64(x));
    }
  }
  for (int c = nl; c < k; ++c) {                    // 4. branching vertices
    word *cc = cls + (size_t)c * GW;
    for (int w = 0; w < GW; ++w)
      for (word x = cc[w]; x; x &= x - 1) {
        int v = (w << 6) + ctz64(x);
        if (rc && (++st_rcalls, recolour(v, nl))) { ++st_recoloured; continue; }
        ord[cnt] = v; col[cnt] = c + 1; ++cnt;
      }
  }
  nlow = nl; ncls = k;
  return cnt;
}
