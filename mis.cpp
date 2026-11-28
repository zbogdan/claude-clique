// mis.cpp -- maximum independent set of a sparse graph: reductions, and branch and reduce.
// Used on the complement of a dense input (a maximum clique of G is a maximum independent set of the
// complement).  Reductions (each keeps alpha(H) = alpha(H') + gained, and lifts any independent set of H'):
//   degree 0: take v;  degree 1: take v, delete its neighbour;  degree 2 in a triangle: take v, delete
//   both neighbours;  degree 2 otherwise: fold v, u, w into one new vertex x adjacent to
//   N(u) + N(w) - {v} (alpha drops by exactly one; x in the solution -> u and w, else v);
//   unconfined vertices (deleted; covers domination: N[v] in N[u] for an edge uv deletes u);
//   LP / Nemhauser-Trotter: a maximum matching of the bipartite double cover gives a half-integral
//   optimum of the vertex-cover LP; its 0-vertices are taken, its 1-vertices deleted.
// Branch and reduce (mis_solve): reduce, split into connected components, bound each component by
// min(greedy clique cover, n/2 (the LP optimum is all-half after the LP reduction)), branch on a vertex of
// maximum degree: take it, or delete it together with its mirrors (u at distance 2 with N(v) - N(u) a
// clique).  Own implementation of these textbook rules.
#include "cl2.h"

// ---- dynamic sparse graph ----
static int NTmax;                     // scratch capacity (vertices incl. fold vertices)
static int *stamp, curst;             // membership marks
static int *st2, *cnt, cur2;          // unconfined: |N(u) & S| with their own stamps
static int *uS, *uNS;
static int *mL, *mR, *vis, visst, *lq, *lz;

void dyn_scratch(int nt)
{
  if (nt <= NTmax) return;
  free(stamp); free(st2); free(cnt); free(uS); free(uNS); free(mL); free(mR); free(vis); free(lq); free(lz);
  NTmax = nt;
  stamp = (int *)calloc(nt, sizeof(int)); st2 = (int *)calloc(nt, sizeof(int)); cnt = (int *)calloc(nt, sizeof(int));
  uS = (int *)malloc(sizeof(int) * nt); uNS = (int *)malloc(sizeof(int) * nt);
  mL = (int *)malloc(sizeof(int) * nt); mR = (int *)malloc(sizeof(int) * nt); vis = (int *)calloc(nt, sizeof(int));
  lq = (int *)malloc(sizeof(int) * (nt + 1)); lz = (int *)calloc(nt + 1, sizeof(int));
  curst = cur2 = visst = 0;
}

void dyn_init(Dyn *D, int n)
{
  D->n = n; D->cap_n = n + n / 2 + 2;
  dyn_scratch(D->cap_n);
  D->adj = (int **)calloc(D->cap_n, sizeof(int *));
  D->deg = (int *)calloc(D->cap_n, sizeof(int));
  D->cap = (int *)calloc(D->cap_n, sizeof(int));
  D->alive = (char *)calloc(D->cap_n, 1);
  for (int v = 0; v < n; ++v) D->alive[v] = 1;
  D->taken = (int *)malloc(sizeof(int) * D->cap_n); D->ntaken = 0;
  D->fx = (int *)malloc(sizeof(int) * 4 * (D->cap_n / 2 + 1)); D->nfold = 0;
}

void dyn_free(Dyn *D)
{
  for (int v = 0; v < D->n; ++v) free(D->adj[v]);
  free(D->adj); free(D->deg); free(D->cap); free(D->alive); free(D->taken); free(D->fx);
}

void dyn_arc(Dyn *D, int u, int v)
{
  if (D->deg[u] == D->cap[u]) { D->cap[u] = D->cap[u] ? 2 * D->cap[u] : 4; D->adj[u] = (int *)realloc(D->adj[u], sizeof(int) * D->cap[u]); }
  D->adj[u][D->deg[u]++] = v;
}

static void del_arc(Dyn *D, int u, int v)
{
  int *a = D->adj[u];
  for (int i = 0; i < D->deg[u]; ++i) if (a[i] == v) { a[i] = a[--D->deg[u]]; return; }
}

static void dyn_remove(Dyn *D, int v)
{
  for (int i = 0; i < D->deg[v]; ++i) del_arc(D, D->adj[v][i], v);
  D->deg[v] = 0; D->alive[v] = 0;
}

static void dyn_take(Dyn *D, int v)
{
  D->taken[D->ntaken++] = v;
  while (D->deg[v] > 0) dyn_remove(D, D->adj[v][0]);
  dyn_remove(D, v);
}

static int dyn_adjacent(const Dyn *D, int u, int w)
{
  if (D->deg[u] > D->deg[w]) { int t = u; u = w; w = t; }
  for (int i = 0; i < D->deg[u]; ++i) if (D->adj[u][i] == w) return 1;
  return 0;
}

// degree <= 2 rules over all vertices until none applies
static int low_degree(Dyn *D)
{
  int any = 0, ch = 1;
  while (ch) {
    ch = 0;
    for (int v = 0; v < D->n; ++v) {
      if (!D->alive[v] || D->deg[v] > 2) continue;
      if (D->deg[v] <= 1) { dyn_take(D, v); ch = 1; continue; }
      int u = D->adj[v][0], w = D->adj[v][1];
      if (dyn_adjacent(D, u, w)) { dyn_take(D, v); ch = 1; continue; }
      if (D->n == D->cap_n) continue;               // (cannot happen: a fold removes 3, adds 1)
      int x = D->n++;                               // fold
      ++curst;
      stamp[v] = stamp[u] = stamp[w] = curst;
      for (int r = 0; r < 2; ++r) {
        int y = r ? w : u;
        for (int i = 0; i < D->deg[y]; ++i) {
          int z = D->adj[y][i];
          if (stamp[z] != curst) { stamp[z] = curst; dyn_arc(D, x, z); }
        }
      }
      dyn_remove(D, v); dyn_remove(D, u); dyn_remove(D, w);
      D->alive[x] = 1;
      for (int i = 0; i < D->deg[x]; ++i) dyn_arc(D, D->adj[x][i], x);
      int *f = D->fx + 4 * D->nfold++;
      f[0] = x; f[1] = v; f[2] = u; f[3] = w;
      ch = 1;
    }
    any |= ch;
  }
  return any;
}

// v unconfined: grow an independent S from {v}; while some u in N(S) has exactly one neighbour in S:
// with N(u) - N[S] empty v is unconfined, with one vertex w there w joins S, otherwise v is confined.
// (|S| is capped; the cap only answers "confined", which is safe)
static int unconfined(const Dyn *D, int v)
{
  int ns = 0, nn = 0;
  ++cur2;                                           // st2[x] == cur2: x in S (cnt -1) or N(S) (cnt > 0)
  uS[ns++] = v; st2[v] = cur2; cnt[v] = -1;
  for (int i = 0; i < D->deg[v]; ++i) { int x = D->adj[v][i]; st2[x] = cur2; cnt[x] = 1; uNS[nn++] = x; }
  while (ns < 64) {
    int bext = 1 << 30, bw = -1;
    for (int j = 0; j < nn; ++j) {
      int u = uNS[j];
      if (cnt[u] != 1) continue;
      int ext = 0, w = -1;
      for (int i = 0; i < D->deg[u] && ext < 2; ++i) {
        int x = D->adj[u][i];
        if (st2[x] != cur2) { ++ext; w = x; }       // outside N[S]
      }
      if (ext == 0) return 1;
      if (ext < bext) { bext = ext; bw = w; }
    }
    if (bext != 1) return 0;
    uS[ns++] = bw; st2[bw] = cur2; cnt[bw] = -1;
    for (int i = 0; i < D->deg[bw]; ++i) {
      int x = D->adj[bw][i];
      if (st2[x] != cur2) { st2[x] = cur2; cnt[x] = 1; uNS[nn++] = x; }
      else if (cnt[x] > 0) ++cnt[x];
    }
  }
  return 0;
}

static int unconfined_pass(Dyn *D)
{
  int any = 0;
  for (int v = 0; v < D->n; ++v)
    if (D->alive[v] && unconfined(D, v)) { dyn_remove(D, v); any = 1; }
  return any;
}

// LP reduction: Kuhn matching on the double cover (left copy -> right copy along edges)
static int augment(const Dyn *D, int u)
{
  for (int i = 0; i < D->deg[u]; ++i) {
    int v = D->adj[u][i];
    if (vis[v] == visst) continue;
    vis[v] = visst;
    if (mR[v] < 0 || augment(D, mR[v])) { mL[u] = v; mR[v] = u; return 1; }
  }
  return 0;
}

static int lp_pass(Dyn *D)
{
  int n = D->n;
  for (int v = 0; v < n; ++v) mL[v] = mR[v] = -1;
  for (int u = 0; u < n; ++u)                       // greedy start
    if (D->alive[u]) for (int i = 0; i < D->deg[u]; ++i) if (mR[D->adj[u][i]] < 0) { mL[u] = D->adj[u][i]; mR[D->adj[u][i]] = u; break; }
  for (int ch = 1; ch; ) {
    ch = 0; ++visst;
    for (int u = 0; u < n; ++u) if (D->alive[u] && mL[u] < 0 && augment(D, u)) ch = 1;
  }
  // Z: reachable from free left vertices (left->right along edges, right->left along the matching);
  // lz bit 1: left copy in Z, bit 2: right copy in Z
  int qh = 0, qt = 0;
  for (int u = 0; u < n; ++u) { lz[u] = 0; if (D->alive[u] && mL[u] < 0) { lz[u] = 1; lq[qt++] = u; } }
  while (qh < qt) {
    int u = lq[qh++];
    for (int i = 0; i < D->deg[u]; ++i) {
      int v = D->adj[u][i];
      if (lz[v] & 2) continue;
      lz[v] |= 2;
      int w = mR[v];
      if (w >= 0 && !(lz[w] & 1)) { lz[w] |= 1; lq[qt++] = w; }
    }
  }
  int any = 0, nin = 0;
  for (int v = 0; v < n; ++v) if (D->alive[v] && lz[v] == 2) { dyn_remove(D, v); any = 1; }   // LP value 1
  for (int v = 0; v < n; ++v) if (D->alive[v] && lz[v] == 1) lq[nin++] = v;                   // LP value 0
  for (int i = 0; i < nin; ++i) if (D->alive[lq[i]]) { dyn_take(D, lq[i]); any = 1; }
  return any;
}

void dyn_reduce(Dyn *D)
{
  for (;;) {
    if (low_degree(D)) continue;
    if (unconfined_pass(D)) continue;
    if (lp_pass(D)) continue;
    break;
  }
}

// in[] over D's vertices (taken ones are added here): reverse fold order, x in -> u, w; else v
void dyn_lift(const Dyn *D, char *in)
{
  for (int i = 0; i < D->ntaken; ++i) in[D->taken[i]] = 1;
  for (int f = D->nfold - 1; f >= 0; --f) {
    const int *r = D->fx + 4 * f;
    if (in[r[0]]) { in[r[0]] = 0; in[r[2]] = in[r[3]] = 1; }
    else in[r[1]] = 1;
  }
}

// ---- branch and reduce ----
long long mis_nodes;
int mis_abort;
static double mis_deadline;

// greedy clique cover of a CSR graph (vertices by increasing degree): an upper bound on alpha
static int cover_bound(int n, const int *off, const int *ad)
{
  int *cl = (int *)malloc(sizeof(int) * (n + 1)), *csz = (int *)calloc(n + 1, sizeof(int));
  int *ord = (int *)malloc(sizeof(int) * (n + 1)), *bucket = (int *)calloc(n + 2, sizeof(int)), ncl = 0;
  for (int v = 0; v < n; ++v) ++bucket[off[v + 1] - off[v] + 1];
  for (int d = 1; d <= n + 1; ++d) bucket[d] += bucket[d - 1];
  for (int v = 0; v < n; ++v) ord[bucket[off[v + 1] - off[v]]++] = v;
  for (int v = 0; v < n; ++v) cl[v] = -1;
  for (int i = 0; i < n; ++i) {
    int v = ord[i], bc = -1;
    // a clique c fits v iff all its csz[c] members are neighbours of v: count marked neighbours per clique
    for (int j = off[v]; j < off[v + 1]; ++j) {
      int u = ad[j], c = cl[u];
      if (c < 0) continue;
      int k = 0;
      for (int jj = off[v]; jj < off[v + 1]; ++jj) if (cl[ad[jj]] == c) ++k;
      if (k == csz[c] && (bc < 0 || csz[c] > csz[bc])) bc = c;
    }
    if (bc < 0) bc = ncl++;
    cl[v] = bc; ++csz[bc];
  }
  free(cl); free(csz); free(ord); free(bucket);
  return ncl;
}

static int bnr(int n, const int *off, const int *ad, int lo, int *out);

// CSR of the vertices with keep[v] (renumbered in order); map: new -> old
static void sub_csr(int n, const int *off, const int *ad, const char *keep, int *nn, int **noff, int **nad, int **map)
{
  int *loc = (int *)malloc(sizeof(int) * (n + 1)), k = 0, m = 0;
  for (int v = 0; v < n; ++v) loc[v] = keep[v] ? k++ : -1;
  *map = (int *)malloc(sizeof(int) * (k + 1));
  *noff = (int *)malloc(sizeof(int) * (k + 1));
  for (int v = 0; v < n; ++v) if (keep[v]) for (int j = off[v]; j < off[v + 1]; ++j) if (keep[ad[j]]) ++m;
  *nad = (int *)malloc(sizeof(int) * (m + 1));
  m = 0;
  for (int v = 0; v < n; ++v) {
    if (!keep[v]) continue;
    (*map)[loc[v]] = v; (*noff)[loc[v]] = m;
    for (int j = off[v]; j < off[v + 1]; ++j) if (keep[ad[j]]) (*nad)[m++] = loc[ad[j]];
  }
  (*noff)[k] = m; *nn = k;
  free(loc);
}

// one connected, reduced component: bound, then branch on a vertex of maximum degree
static int branch(int n, const int *off, const int *ad, int lo, int *out)
{
  if (n <= 1) { if (n == 1) out[0] = 0; return n; }
  int ub = cover_bound(n, off, ad);
  if (ub > n / 2) ub = n / 2;
  if (ub <= lo) return ub;
  int v = 0;
  for (int u = 1; u < n; ++u) if (off[u + 1] - off[u] > off[v + 1] - off[v]) v = u;
  int best = lo, *tmp = (int *)malloc(sizeof(int) * (n + 1));
  char *keep = (char *)malloc(n + 1);
  int sn, *soff, *sad, *smap;
  // take v: delete N[v]
  memset(keep, 1, n);
  keep[v] = 0;
  for (int j = off[v]; j < off[v + 1]; ++j) keep[ad[j]] = 0;
  sub_csr(n, off, ad, keep, &sn, &soff, &sad, &smap);
  int r = bnr(sn, soff, sad, best - 1, tmp);
  if (!mis_abort && r + 1 > best) {
    best = r + 1;
    for (int i = 0; i < r; ++i) out[i] = smap[tmp[i]];
    out[r] = v;
  }
  free(soff); free(sad); free(smap);
  // delete v and its mirrors: u at distance 2 with N(v) - N(u) a clique
  if (!mis_abort && best < ub) {
    memset(keep, 1, n);
    keep[v] = 0;
    dyn_scratch(n + 1);
    int st = ++curst;                               // stamp == st: in N(v)
    for (int j = off[v]; j < off[v + 1]; ++j) stamp[ad[j]] = st;
    int st1 = ++curst;                              // stamp == st1: a distance-2 vertex already examined
    int *rest = (int *)malloc(sizeof(int) * (off[v + 1] - off[v] + 1));
    for (int j = off[v]; j < off[v + 1]; ++j)
      for (int jj = off[ad[j]]; jj < off[ad[j] + 1]; ++jj) {
        int u = ad[jj];
        if (u == v || stamp[u] == st || stamp[u] == st1) continue;
        stamp[u] = st1;
        // rest = N(v) - N(u)
        int nr = 0;
        for (int a = off[v]; a < off[v + 1]; ++a) {
          int x = ad[a], adjx = 0;
          for (int b = off[u]; b < off[u + 1] && !adjx; ++b) if (ad[b] == x) adjx = 1;
          if (!adjx) rest[nr++] = x;
        }
        int clique = 1;
        for (int a = 0; a < nr && clique; ++a)
          for (int b = a + 1; b < nr && clique; ++b) {
            int x = rest[a], y = rest[b], e = 0;
            for (int c = off[x]; c < off[x + 1] && !e; ++c) if (ad[c] == y) e = 1;
            clique = e;
          }
        if (clique) keep[u] = 0;
      }
    free(rest);
    sub_csr(n, off, ad, keep, &sn, &soff, &sad, &smap);
    r = bnr(sn, soff, sad, best, tmp);
    if (!mis_abort && r > best) {
      best = r;
      for (int i = 0; i < r; ++i) out[i] = smap[tmp[i]];
    }
    free(soff); free(sad); free(smap);
  }
  free(tmp); free(keep);
  return best;
}

// alpha of a CSR graph if > lo (solution in out, local ids), else some value <= lo
static int bnr(int n, const int *off, const int *ad, int lo, int *out)
{
  if (n == 0) return 0;
  ++mis_nodes;
  if ((mis_nodes & 255) == 0 && mis_deadline > 0 && now() >= mis_deadline) mis_abort = 1;
  if (mis_abort) return lo;
  Dyn D;
  dyn_init(&D, n);
  for (int v = 0; v < n; ++v) for (int j = off[v]; j < off[v + 1]; ++j) dyn_arc(&D, v, ad[j]);
  dyn_reduce(&D);
  int gained = D.ntaken + D.nfold;
  // components of what is left
  int *comp = (int *)malloc(sizeof(int) * (D.n + 1)), *q = (int *)malloc(sizeof(int) * (D.n + 1)), nc = 0;
  for (int v = 0; v < D.n; ++v) comp[v] = -1;
  for (int s = 0; s < D.n; ++s) {
    if (!D.alive[s] || comp[s] >= 0) continue;
    int qh = 0, qt = 0;
    q[qt++] = s; comp[s] = nc;
    while (qh < qt) {
      int u = q[qh++];
      for (int i = 0; i < D.deg[u]; ++i) { int w = D.adj[u][i]; if (comp[w] < 0) { comp[w] = nc; q[qt++] = w; } }
    }
    ++nc;
  }
  // per component: CSR, bound
  int **coff = (int **)malloc(sizeof(int *) * (nc + 1)), **cad = (int **)malloc(sizeof(int *) * (nc + 1));
  int **cmap = (int **)malloc(sizeof(int *) * (nc + 1)), *cn = (int *)calloc(nc + 1, sizeof(int)), *cub = (int *)malloc(sizeof(int) * (nc + 1));
  int *loc = (int *)malloc(sizeof(int) * (D.n + 1)), sumub = 0;
  for (int v = 0; v < D.n; ++v) if (D.alive[v]) loc[v] = cn[comp[v]]++;
  for (int c = 0; c < nc; ++c) {
    coff[c] = (int *)malloc(sizeof(int) * (cn[c] + 1)); cmap[c] = (int *)malloc(sizeof(int) * (cn[c] + 1));
  }
  int *cm = (int *)calloc(nc + 1, sizeof(int));
  for (int v = 0; v < D.n; ++v) if (D.alive[v]) cm[comp[v]] += D.deg[v];
  for (int c = 0; c < nc; ++c) { cad[c] = (int *)malloc(sizeof(int) * (cm[c] + 1)); cm[c] = 0; }
  for (int v = 0; v < D.n; ++v) {
    if (!D.alive[v]) continue;
    int c = comp[v], l = loc[v];
    cmap[c][l] = v; coff[c][l] = cm[c];
    for (int i = 0; i < D.deg[v]; ++i) cad[c][cm[c]++] = loc[D.adj[v][i]];
  }
  for (int c = 0; c < nc; ++c) {
    coff[c][cn[c]] = cm[c];
    int b = cover_bound(cn[c], coff[c], cad[c]);
    cub[c] = b < cn[c] / 2 ? b : cn[c] / 2;
    if (cn[c] == 1) cub[c] = 1;
    sumub += cub[c];
  }
  int result;
  char *in = (char *)calloc(D.n + 1, 1);
  if (gained + sumub <= lo) result = gained + sumub;
  else {
    // components smallest first; each must reach lo - gained - (done) - (upper bounds of the rest)
    int *ord = (int *)malloc(sizeof(int) * (nc + 1));
    for (int c = 0; c < nc; ++c) ord[c] = c;
    for (int i = 1; i < nc; ++i) { int t = ord[i], j = i; while (j > 0 && cn[ord[j - 1]] > cn[t]) { ord[j] = ord[j - 1]; --j; } ord[j] = t; }
    int done = 0, rest = sumub, ok = 1;
    int *tmp = (int *)malloc(sizeof(int) * (D.n + 1));
    for (int i = 0; i < nc && ok; ++i) {
      int c = ord[i];
      rest -= cub[c];
      int need = lo - gained - done - rest;         // the component must exceed need
      int r = branch(cn[c], coff[c], cad[c], need, tmp);
      if (mis_abort || r <= need) { ok = 0; result = gained + done + r + rest; break; }
      done += r;
      for (int j = 0; j < r; ++j) in[cmap[c][tmp[j]]] = 1;
    }
    free(tmp); free(ord);
    if (ok) {
      result = gained + done;
      dyn_lift(&D, in);
      int k = 0;
      for (int v = 0; v < n; ++v) if (in[v]) out[k++] = v;
      if (k != result) die("mis: lifted size mismatch");
    }
    if (result > lo && !ok) result = lo;            // (cannot happen: a failed component bounds the total)
  }
  for (int c = 0; c < nc; ++c) { free(coff[c]); free(cad[c]); free(cmap[c]); }
  free(coff); free(cad); free(cmap); free(cn); free(cub); free(loc); free(cm); free(comp); free(q); free(in);
  dyn_free(&D);
  return result;
}

// maximum independent set of the CSR graph (n, off, ad) if larger than lo: size returned, vertices in
// out; returns a value <= lo if none is larger, -1 if the deadline (0: none) stopped the search
int mis_solve(int n, const int *off, const int *ad, int lo, double deadline, int *out)
{
  mis_abort = 0; mis_deadline = deadline;
  int r = bnr(n, off, ad, lo, out);
  return mis_abort ? -1 : r;
}
