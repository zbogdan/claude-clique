// preproc.cpp -- remove vertices that cannot lie in a clique of size >= target.
// To a fixpoint:  (a) degree peeling: deg(v) < target-1 in the remaining graph;
//                 (b) colour filter: greedy colouring of N(v) has < target-1 classes;
//                 (c) with --rdom: dominance: u, v non-adjacent and N(u) <= N(v) in the remaining
//                     graph -> delete u (in any clique u can be replaced by v; with N(u) = N(v)
//                     only one of the two goes).  Unlike (a)/(b) u may lie in a maximum clique,
//                     but some maximum clique avoids it.  Tested for u with <= 128 non-neighbours.
#include "cl2.h"

long long st_rdom;
int preprocess(int target, word *alive)
{
  bs_zero(alive, GW);
  for (int v = 0; v < GN; ++v) BSET(alive, v);
  int n = GN;
  if (target <= 1) return n;
  int need = target - 1;
  int *deg = (int *)malloc(sizeof(int) * (GN + 1));
  int *stk = (int *)malloc(sizeof(int) * (GN + 1));
  word *S = (word *)malloc(sizeof(word) * GW);
  for (int v = 0; v < GN; ++v) deg[v] = bs_count(G + (size_t)v * GW, GW);

  int changed = 1;
  while (changed && n > 0) {
    changed = 0;
    // (a) peeling
    int sp = 0;
    for (int v = 0; v < GN; ++v)
      if (BTST(alive, v) && deg[v] < need) { BCLR(alive, v); stk[sp++] = v; }
    while (sp > 0) {
      int v = stk[--sp]; --n;
      const word *r = G + (size_t)v * GW;
      for (int w = 0; w < GW; ++w)
        for (word x = r[w] & alive[w]; x; x &= x - 1) {
          int u = (w << 6) + ctz64(x);
          if (--deg[u] < need) { BCLR(alive, u); stk[sp++] = u; }
        }
    }
    // (b) colour filter
    for (int v = 0; v < GN && n > 0; ++v) {
      if (!BTST(alive, v)) continue;
      bs_and(S, G + (size_t)v * GW, alive, GW);
      if (colour_count(S, need) < need) {
        BCLR(alive, v); --n; changed = 1;
        const word *r = G + (size_t)v * GW;
        for (int w = 0; w < GW; ++w)
          for (word x = r[w] & alive[w]; x; x &= x - 1) --deg[(w << 6) + ctz64(x)];
      }
    }
    // (c) dominance
    if (opt_rdom)
      for (int u = 0; u < GN && n > 0; ++u) {
        if (!BTST(alive, u)) continue;
        const word *ru = G + (size_t)u * GW;
        int nn = 0;                                  // alive non-neighbours of u
        for (int w = 0; w < GW; ++w) nn += popc(alive[w] & ~ru[w]);
        if (nn - 1 > 128) continue;
        int del = 0;
        for (int w = 0; w < GW && !del; ++w)
          for (word x = alive[w] & ~ru[w]; x && !del; x &= x - 1) {
            int v = (w << 6) + ctz64(x);
            if (v == u) continue;
            const word *rv = G + (size_t)v * GW;
            int sub = 1;
            for (int i = 0; i < GW; ++i) if (ru[i] & alive[i] & ~rv[i]) { sub = 0; break; }
            del = sub;
          }
        if (del) {
          BCLR(alive, u); --n; changed = 1; ++st_rdom;
          for (int w = 0; w < GW; ++w)
            for (word x = ru[w] & alive[w]; x; x &= x - 1) --deg[(w << 6) + ctz64(x)];
        }
      }
  }
  free(deg); free(stk); free(S);
  return n;
}
