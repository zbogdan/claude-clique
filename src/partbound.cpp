// partbound.cpp -- partition bound at the root, for very dense graphs.
//
// For any partition of V into parts B_1..B_r, omega(G) <= sum_i omega(G[B_i]) (a clique meets each
// part in a clique); a colouring is the special case omega(B_i) = 1.  On graphs built from copies of
// small graphs whose chromatic number exceeds their clique number, joined almost completely (the
// EVIL family: Szabo, Zavalnij, Informatica 43, 2019; decomposition idea after Campos, Carmo,
// Nogueira 2022), the copies are a partition with sum omega = omega(G), far below the colouring
// bound.  The copies are recovered from the complement graph H, which is dense inside a copy and
// sparse (random missing edges) between copies: for a threshold t, H-edges whose endpoints share at
// least t H-neighbours are kept and their connected components are the parts.  Each part's clique
// number is computed exactly when it has at most 64 vertices, else bounded by a greedy colouring.
// Parts larger than 64 vertices are re-clustered recursively with growing t (implementation our own).
#include "cl2.h"

double st_pbtime;
int st_pbt;

// exact clique number of a graph on m <= 64 vertices given as 64-bit rows
static int sm_best;
static word *sm_adj;
static int sm_colours(word P)
{
  int k = 0;
  while (P) {
    ++k;
    word Q = P;
    while (Q) { int v = ctz64(Q); Q &= Q - 1; Q &= ~sm_adj[v]; P &= ~(1ULL << v); }
  }
  return k;
}
static void sm_rec(word P, int sz)
{
  if (!P) { if (sz > sm_best) sm_best = sz; return; }
  if (sz + sm_colours(P) <= sm_best) return;
  while (P) {
    if (sz + popc(P) <= sm_best) return;
    int v = ctz64(P); P &= P - 1;
    sm_rec(P & sm_adj[v], sz + 1);
  }
}

static int find(int *uf, int x) { while (uf[x] != x) { uf[x] = uf[uf[x]]; x = uf[x]; } return x; }

static int pn, pW;
static word *pH;                                    // complement rows
static int *puf, *ploc;
static word *plad;
static double pdeadline;

static int exact_small(const word *S)               // |S| <= 64
{
  int m = 0;
  for (int w = 0; w < pW; ++w) for (word x = S[w]; x; x &= x - 1) ploc[m++] = (w << 6) + ctz64(x);
  for (int i = 0; i < m; ++i) {
    word row = 0;
    const word *a = A0 + (size_t)ploc[i] * pW;
    for (int j = 0; j < m; ++j) if (BTST(a, ploc[j])) row |= 1ULL << j;
    plad[i] = row;
  }
  sm_adj = plad; sm_best = 0;
  sm_rec(m == 64 ? ~0ULL : (1ULL << m) - 1, 0);
  return sm_best;
}

static int colour_bound(const word *S)
{
  word *U = (word *)malloc(sizeof(word) * 2 * pW), *Q = U + pW;
  bs_copy(U, S, pW);
  int k = 0;
  while (!bs_empty(U, pW)) {
    ++k;
    bs_copy(Q, U, pW);
    while (!bs_empty(Q, pW)) {
      int v = bs_first(Q, pW);
      BCLR(Q, v); BCLR(U, v);
      const word *a = A0 + (size_t)v * pW;
      for (int i = 0; i < pW; ++i) Q[i] &= ~a[i];
    }
  }
  free(U);
  return k;
}

// Upper bound on omega(G[S]): exact for <= 64 vertices; otherwise the smaller of a greedy colouring
// and the sum over the components of H[S] in which H-edges with >= t common H-neighbours inside S
// are kept (each component bounded recursively; a single component is retried with t+1).
// leaves of the chosen partition (bitsets of pW words) with their bounds
static word *lv; static int *lvub, nlv, caplv;
static void push_leaf(const word *S, int ub)
{
  if (nlv == caplv) {
    caplv = caplv ? 2 * caplv : 64;
    lv = (word *)realloc(lv, sizeof(word) * (size_t)caplv * pW);
    lvub = (int *)realloc(lvub, sizeof(int) * caplv);
  }
  bs_copy(lv + (size_t)nlv * pW, S, pW); lvub[nlv++] = ub;
}

static int part_ub(const word *S, int t)
{
  int size = bs_count(S, pW);
  if (size <= 64) { int e = exact_small(S); push_leaf(S, e); return e; }
  int cb = colour_bound(S);
  if (t > 12 || now() > pdeadline) { push_leaf(S, cb); return cb; }
  int mark = nlv;
  word *T = (word *)malloc(sizeof(word) * 2 * pW), *X = T + pW;
  for (int w = 0; w < pW; ++w) for (word x = S[w]; x; x &= x - 1) { int v = (w << 6) + ctz64(x); puf[v] = v; }
  for (int w = 0; w < pW; ++w)
    for (word x = S[w]; x; x &= x - 1) {
      int v = (w << 6) + ctz64(x);
      const word *hv = pH + (size_t)v * pW;
      bs_and(T, hv, S, pW);
      for (int w2 = 0; w2 < pW; ++w2)
        for (word y = T[w2]; y; y &= y - 1) {
          int u = (w2 << 6) + ctz64(y);
          if (u <= v) continue;
          bs_and(X, T, pH + (size_t)u * pW, pW);
          if (bs_count(X, pW) >= t) { int a = find(puf, u), b = find(puf, v); if (a != b) puf[a] = b; }
        }
    }
  // collect components
  int *roots = (int *)malloc(sizeof(int) * size), nr = 0;
  for (int w = 0; w < pW; ++w)
    for (word x = S[w]; x; x &= x - 1) { int v = (w << 6) + ctz64(x); if (find(puf, v) == v) roots[nr++] = v; }
  int res;
  if (nr == 1) res = part_ub(S, t + 1);
  else {
    word *C = (word *)malloc(sizeof(word) * (size_t)nr * pW);
    for (int i = 0; i < nr; ++i) bs_zero(C + (size_t)i * pW, pW);
    for (int w = 0; w < pW; ++w)
      for (word x = S[w]; x; x &= x - 1) {
        int v = (w << 6) + ctz64(x), r = find(puf, v);
        for (int i = 0; i < nr; ++i) if (roots[i] == r) { BSET(C + (size_t)i * pW, v); break; }
      }
    res = 0;
    for (int i = 0; i < nr && res < cb; ++i) res += part_ub(C + (size_t)i * pW, t);
    free(C);
  }
  free(roots); free(T);
  if (res >= cb) { nlv = mark; push_leaf(S, cb); return cb; }
  return res;
}

// Merge phase: two parts whose union (<= 64 vertices) has a smaller clique number than the sum of
// theirs are merged (fragments of one copy).  Candidate pairs need many non-edges between them
// (>= 20 % of the pairs), as fragments of one sparse copy have and different copies do not.
static int merge_parts(int target)
{
  word *U = (word *)malloc(sizeof(word) * pW);
  int *sz = (int *)malloc(sizeof(int) * (nlv + 1));
  for (int i = 0; i < nlv; ++i) sz[i] = bs_count(lv + (size_t)i * pW, pW);
  int cur = 0;
  for (int i = 0; i < nlv; ++i) cur += lvub[i];
  for (int improved = 1; improved && cur > target && now() < pdeadline; ) {
    improved = 0;
    int bi = -1, bj = -1, bsave = 0, bex = 0;
    for (int i = 0; i < nlv; ++i) {
      if (sz[i] > 63) continue;
      for (int j = i + 1; j < nlv; ++j) {
        if (sz[i] + sz[j] > 64 || lvub[i] + lvub[j] - 1 <= bsave) continue;
        long long non = 0;                         // non-edges between part i and part j
        const word *pi = lv + (size_t)i * pW, *pj = lv + (size_t)j * pW;
        for (int w = 0; w < pW; ++w)
          for (word x = pi[w]; x; x &= x - 1) {
            const word *a = A0 + (size_t)((w << 6) + ctz64(x)) * pW;
            for (int k = 0; k < pW; ++k) non += popc(pj[k] & ~a[k]);
          }
        if (5 * non < (long long)sz[i] * sz[j]) continue;
        for (int k = 0; k < pW; ++k) U[k] = pi[k] | pj[k];
        int ex = exact_small(U), save = lvub[i] + lvub[j] - ex;
        if (save > bsave) { bsave = save; bi = i; bj = j; bex = ex; }
      }
    }
    if (bi >= 0) {
      word *pi = lv + (size_t)bi * pW, *pj = lv + (size_t)bj * pW;
      for (int k = 0; k < pW; ++k) pi[k] |= pj[k];
      lvub[bi] = bex; sz[bi] += sz[bj];
      bs_copy(pj, lv + (size_t)(nlv - 1) * pW, pW); lvub[bj] = lvub[nlv - 1]; sz[bj] = sz[nlv - 1];
      --nlv; improved = 1; cur -= bsave;
    }
  }
  // vertex moves: v from part i to part j (v has >= 3 or >= 50 % non-neighbours there), accepted when the
  // two parts' exact clique numbers drop in sum (all parts <= 64 vertices involved)
  word *Ui = (word *)malloc(sizeof(word) * pW);
  for (int improved = 1; improved && cur > target && now() < pdeadline; ) {
    improved = 0;
    for (int i = 0; i < nlv && cur > target && now() < pdeadline; ++i) {
      if (sz[i] > 64 || sz[i] < 1) continue;
      word *pi = lv + (size_t)i * pW;
      for (int w = 0; w < pW; ++w)
        for (word x = pi[w]; x; x &= x - 1) {
          int v = (w << 6) + ctz64(x);
          const word *a = A0 + (size_t)v * pW;
          for (int j = 0; j < nlv; ++j) {
            if (j == i || sz[j] >= 64) continue;
            const word *pj = lv + (size_t)j * pW;
            int non = 0;
            for (int k = 0; k < pW; ++k) non += popc(pj[k] & ~a[k]);
            if (non < 3 && 2 * non < sz[j]) continue;
            bs_copy(Ui, pi, pW); BCLR(Ui, v);
            bs_copy(U, pj, pW); BSET(U, v);
            int ei = exact_small(Ui), ej = exact_small(U);
            if (ei + ej < lvub[i] + lvub[j]) {
              BCLR(pi, v); BSET(lv + (size_t)j * pW, v);
              cur -= lvub[i] + lvub[j] - ei - ej;
              lvub[i] = ei; lvub[j] = ej; --sz[i]; ++sz[j];
              improved = 1;
              break;
            }
          }
          if (!BTST(pi, v)) break;                  // part i changed: rescan it
        }
    }
  }
  // dissolve: a part of <= 8 vertices is removed when every vertex fits into another part without
  // raising that part's exact clique number (handles fragments that single moves cannot fix)
  word *save = (word *)malloc(sizeof(word) * (size_t)nlv * pW);
  int *saveub = (int *)malloc(sizeof(int) * nlv), *savesz = (int *)malloc(sizeof(int) * nlv);
  for (int i = 0; i < nlv && cur > target && now() < pdeadline; ++i) {
    if (sz[i] == 0 || sz[i] > 8 || lvub[i] == 0) continue;
    memcpy(save, lv, sizeof(word) * (size_t)nlv * pW); memcpy(saveub, lvub, sizeof(int) * nlv); memcpy(savesz, sz, sizeof(int) * nlv);
    word *pi = lv + (size_t)i * pW;
    int ok = 1;
    for (int w = 0; w < pW && ok; ++w)
      for (word x = pi[w]; x && ok; x &= x - 1) {
        int v = (w << 6) + ctz64(x), placed = 0;
        for (int j = 0; j < nlv && !placed; ++j) {
          if (j == i || sz[j] >= 64 || sz[j] == 0) continue;
          bs_copy(U, lv + (size_t)j * pW, pW); BSET(U, v);
          if (exact_small(U) == lvub[j]) { BSET(lv + (size_t)j * pW, v); ++sz[j]; placed = 1; }
        }
        if (!placed) ok = 0;
      }
    if (ok) { cur -= lvub[i]; bs_zero(pi, pW); lvub[i] = 0; sz[i] = 0; }
    else { memcpy(lv, save, sizeof(word) * (size_t)nlv * pW); memcpy(lvub, saveub, sizeof(int) * nlv); memcpy(sz, savesz, sizeof(int) * nlv); }
  }
  free(save); free(saveub); free(savesz);
  free(Ui);
  int sum = 0;
  for (int i = 0; i < nlv; ++i) sum += lvub[i];
  free(U); free(sz);
  return sum;
}

int partition_bound(double budget, int target)
{
  double ts = now();
  pn = N0; pW = W0;
  if (pn < 2) return pn;
  if (2.0 * (double)M0 < opt_pbdens * (double)pn * (pn - 1)) return pn;   // only very dense graphs (--pbound-dens)
  pH = (word *)malloc(sizeof(word) * (size_t)pn * pW);
  for (int v = 0; v < pn; ++v) {
    word *h = pH + (size_t)v * pW;
    const word *a = A0 + (size_t)v * pW;
    for (int i = 0; i < pW; ++i) h[i] = ~a[i];
    if (pn & 63) h[pW - 1] &= (1ULL << (pn & 63)) - 1;
    BCLR(h, v);
  }
  puf = (int *)malloc(sizeof(int) * pn); ploc = (int *)malloc(sizeof(int) * 64);
  plad = (word *)malloc(sizeof(word) * 64);
  word *V = (word *)malloc(sizeof(word) * pW);
  bs_zero(V, pW);
  for (int v = 0; v < pn; ++v) BSET(V, v);
  pdeadline = ts + budget;
  st_pbt = 1;
  nlv = 0;
  int b = part_ub(V, 1);
  pdeadline = now() + 5 * budget;                   // refinement: own budget, stops at the target
  int bm = b <= target ? b : merge_parts(target);
  if (bm < b) b = bm;
  free(pH); free(puf); free(ploc); free(plad); free(V);
  st_pbtime = now() - ts;
  return b;
}

// ---- partition local search (--plsearch T) ----
// After a partition bound ub = sum_i omega(B_i) > best with every part exact (<= 64 vertices), a
// clique of size ub takes a maximum clique of every part, all pairwise completely joined.  Tabu
// search over one maximum clique per part, minimising the number of incompatible part pairs
// (min-conflicts with tabu tenure; own design).  Zero conflicts: a clique of size ub, optimal.
// Stitched instances with a planted solution (EVIL s3m25x30) are random CSPs at their threshold,
// out of reach of exhaustive search, but a planted solution is a target for local search.
static int pl_nc;                                   // all maximum cliques of all parts
static word *pl_set, *pl_cn;                        // vertex set, common neighbourhood (pW words)
static int *pl_part, *pl_first, *pl_cnt;            // clique -> part; part -> its clique range
static int pl_cap, pl_lim;
static int pl_om, pl_m, pl_loc[64];
static word pl_adj[64];
static void pl_enum(word P, word C, int sz)
{
  if (pl_nc > pl_lim) return;
  if (sz == pl_om) {
    if (pl_nc == pl_cap) {
      pl_cap = 2 * pl_cap + 64;
      pl_set = (word *)realloc(pl_set, sizeof(word) * (size_t)pl_cap * pW);
    }
    word *s = pl_set + (size_t)pl_nc++ * pW;
    bs_zero(s, pW);
    for (word x = C; x; x &= x - 1) BSET(s, pl_loc[ctz64(x)]);
    return;
  }
  if (sz + popc(P) < pl_om) return;
  while (P) {
    if (sz + popc(P) < pl_om) return;
    int v = ctz64(P); P &= P - 1;
    pl_enum(P & pl_adj[v], C | (1ULL << v), sz + 1);
  }
}

int partition_lsearch(double budget, int target)
{
  int r = nlv, ub = 0, big = 0, mx = 0;
  for (int i = 0; i < r; ++i) {
    ub += lvub[i];
    int c = bs_count(lv + (size_t)i * pW, pW);
    if (c > 64) ++big;
    if (c > mx) mx = c;
  }
  if (big) {
    if (ub > target) printf("c partition local search: not applicable (%d of %d parts above 64 vertices, largest %d)\n", big, r, mx);
    return 0;
  }
  if (ub <= target || r < 2) return 0;
  double ts = now();
  pl_nc = 0; pl_cap = 0; pl_set = 0; pl_lim = 200000;
  pl_first = (int *)malloc(sizeof(int) * r); pl_cnt = (int *)malloc(sizeof(int) * r);
  for (int i = 0; i < r; ++i) {                     // maximum cliques of part i (exact omega lvub[i])
    const word *S = lv + (size_t)i * pW;
    pl_m = 0;
    for (int w = 0; w < pW; ++w) for (word x = S[w]; x; x &= x - 1) pl_loc[pl_m++] = (w << 6) + ctz64(x);
    for (int a = 0; a < pl_m; ++a) {
      pl_adj[a] = 0;
      for (int b = 0; b < pl_m; ++b) if (b != a && BTST(A0 + (size_t)pl_loc[a] * pW, pl_loc[b])) pl_adj[a] |= 1ULL << b;
    }
    pl_first[i] = pl_nc; pl_om = lvub[i];
    word all = pl_m == 64 ? ~0ULL : (1ULL << pl_m) - 1;
    if (pl_om > 0) pl_enum(all, 0, 0);
    pl_cnt[i] = pl_nc - pl_first[i];
    if (pl_nc > pl_lim || (pl_om > 0 && pl_cnt[i] == 0)) { free(pl_set); free(pl_first); free(pl_cnt); return 0; }
  }
  pl_part = (int *)malloc(sizeof(int) * (pl_nc + 1));
  pl_cn = (word *)malloc(sizeof(word) * (size_t)(pl_nc + 1) * pW);
  for (int i = 0; i < r; ++i) for (int c = pl_first[i]; c < pl_first[i] + pl_cnt[i]; ++c) pl_part[c] = i;
  for (int c = 0; c < pl_nc; ++c) {                 // common neighbourhood of clique c
    word *cn = pl_cn + (size_t)c * pW;
    for (int w = 0; w < pW; ++w) cn[w] = ~0ULL;
    const word *s = pl_set + (size_t)c * pW;
    for (int w = 0; w < pW; ++w)
      for (word x = s[w]; x; x &= x - 1) bs_and(cn, cn, A0 + (size_t)((w << 6) + ctz64(x)) * pW, pW);
  }
  int *vpart = (int *)malloc(sizeof(int) * pn);     // vertex -> part (-1: none)
  for (int v = 0; v < pn; ++v) vpart[v] = -1;
  for (int i = 0; i < r; ++i) {
    const word *S = lv + (size_t)i * pW;
    for (int w = 0; w < pW; ++w) for (word x = S[w]; x; x &= x - 1) vpart[(w << 6) + ctz64(x)] = i;
  }
  int *cur = (int *)malloc(sizeof(int) * r), *conf = (int *)malloc(sizeof(int) * r);
  int *tabu = (int *)malloc(sizeof(int) * (pl_nc + 1));
  char *seen = (char *)malloc(r);
  word *Sel = (word *)malloc(sizeof(word) * pW), *M = (word *)malloc(sizeof(word) * pW);
  unsigned rs = 2463534242u;
  long long it = 0;
  int found = 0, total = 0, besttot = 1 << 30;
  // conflicts of clique c with the current choices of the other parts: parts j != part(c) whose
  // chosen clique has a vertex outside cn(c)
  #define PL_RND() (rs ^= rs << 13, rs ^= rs >> 17, rs ^= rs << 5, rs)
  for (int c = 0; c < pl_nc; ++c) tabu[c] = 0;
  for (int i = 0; i < r; ++i) cur[i] = pl_cnt[i] ? pl_first[i] + (int)(PL_RND() % pl_cnt[i]) : -1;
  for (;;) {
    bs_zero(Sel, pW);
    for (int i = 0; i < r; ++i) if (cur[i] >= 0) for (int w = 0; w < pW; ++w) Sel[w] |= pl_set[(size_t)cur[i] * pW + w];
    total = 0;
    for (int i = 0; i < r; ++i) {
      conf[i] = 0;
      if (cur[i] < 0) continue;
      const word *cn = pl_cn + (size_t)cur[i] * pW;
      for (int j = 0; j < r; ++j) seen[j] = 0;
      for (int w = 0; w < pW; ++w)
        for (word x = Sel[w] & ~cn[w]; x; x &= x - 1) {
          int j = vpart[(w << 6) + ctz64(x)];
          if (j != i && !seen[j]) { seen[j] = 1; ++conf[i]; }
        }
      total += conf[i];
    }
    total /= 2;
    if (total < besttot) besttot = total;
    if (total == 0) { found = 1; break; }
    if ((it & 255) == 0 && now() - ts > budget) break;
    ++it;
    // a random conflicting part; its best non-tabu clique (aspiration: total below the best)
    int pick = -1, cntc = 0;
    for (int i = 0; i < r; ++i) if (conf[i] > 0 && (int)(PL_RND() % (unsigned)(++cntc)) == 0) pick = i;
    int i = pick, bc = -1, bv = 1 << 30, ties = 0;
    for (int w = 0; w < pW; ++w) Sel[w] &= ~pl_set[(size_t)cur[i] * pW + w];
    for (int c = pl_first[i]; c < pl_first[i] + pl_cnt[i]; ++c) {
      if (c == cur[i]) continue;
      const word *cn = pl_cn + (size_t)c * pW;
      for (int j = 0; j < r; ++j) seen[j] = 0;
      int v = 0;
      for (int w = 0; w < pW; ++w)
        for (word x = Sel[w] & ~cn[w]; x; x &= x - 1) {
          int j = vpart[(w << 6) + ctz64(x)];
          if (!seen[j]) { seen[j] = 1; ++v; }
        }
      int ok = tabu[c] <= it || total - conf[i] + v < besttot;
      if (!ok) continue;
      if (v < bv) { bv = v; bc = c; ties = 1; }
      else if (v == bv && (int)(PL_RND() % (unsigned)(++ties)) == 0) bc = c;
    }
    if (bc < 0) continue;
    tabu[cur[i]] = (int)it + 7 + (int)(PL_RND() % 10);
    cur[i] = bc;
  }
  printf("c partition local search: %d parts, %d maximum cliques, %lld moves, least conflicts %d, %s (%.3f s)\n",
         r, pl_nc, it, besttot, found ? "clique found" : "none", now() - ts);
  if (found) {
    int k = 0;
    for (int i = 0; i < r; ++i) if (cur[i] >= 0) {
      const word *s = pl_set + (size_t)cur[i] * pW;
      for (int w = 0; w < pW; ++w) for (word x = s[w]; x; x &= x - 1) bestC[k++] = (w << 6) + ctz64(x);
    }
    best = k; tbest = now();
  }
  free(vpart); free(cur); free(conf); free(tabu); free(seen); free(Sel); free(M);
  free(pl_set); free(pl_cn); free(pl_part); free(pl_first); free(pl_cnt);
  return found;
}
