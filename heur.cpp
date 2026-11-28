// heur.cpp -- initial lower bound on the working graph.
//  1. static greedy from every vertex: repeatedly add the lowest-indexed candidate (the
//     working order puts the deepest core first), cheap: O(omega * W) per start;
//  2. dynamic greedy (add the candidate with most neighbours among the candidates) from
//     vertices in decreasing degree order, until the time budget opt_htime is spent.
#include "cl2.h"

static int *tmpC;

static void take(int sz)
{
  if (sz <= best) return;
  for (int i = 0; i < sz; ++i) C[i] = GMAP[tmpC[i]];
  record(sz);
}

int heuristic(void)
{
  tmpC = (int *)malloc(sizeof(int) * (GN + 1));
  int *deg = (int *)malloc(sizeof(int) * (GN + 1));
  int *byd = (int *)malloc(sizeof(int) * (GN + 1));
  word *P = (word *)malloc(sizeof(word) * GW);
  double hstart = now();

  for (int v = 0; v < GN; ++v) deg[v] = bs_count(G + (size_t)v * GW, GW);

  for (int s = 0; s < GN && !stopflag; ++s) {
    if (deg[s] + 1 <= best) continue;
    int sz = 0;
    tmpC[sz++] = s;
    bs_copy(P, G + (size_t)s * GW, GW);
    int v;
    while ((v = bs_first(P, GW)) >= 0) {
      tmpC[sz++] = v;
      const word *r = G + (size_t)v * GW;
      for (int w = 0; w < GW; ++w) P[w] &= r[w];
    }
    take(sz);
  }

  // vertices by decreasing degree (counting sort)
  {
    int *cntd = (int *)calloc(GN + 1, sizeof(int));
    for (int v = 0; v < GN; ++v) ++cntd[deg[v]];
    int pos = 0;
    for (int d = GN; d >= 0; --d) { int c = cntd[d]; cntd[d] = pos; pos += c; }
    for (int v = 0; v < GN; ++v) byd[cntd[deg[v]]++] = v;
    free(cntd);
  }
  for (int i = 0; i < GN && !stopflag; ++i) {
    if ((i & 7) == 0 && now() - hstart > opt_htime) break;
    int s = byd[i];
    if (deg[s] + 1 <= best) continue;
    int sz = 0;
    tmpC[sz++] = s;
    bs_copy(P, G + (size_t)s * GW, GW);
    while (!bs_empty(P, GW)) {
      int bv = -1, bc = -1;
      for (int w = 0; w < GW; ++w)
        for (word x = P[w]; x; x &= x - 1) {
          int u = (w << 6) + ctz64(x);
          int c = bs_and_count(G + (size_t)u * GW, P, GW);
          if (c > bc) { bc = c; bv = u; }
        }
      if (sz + 1 + bc <= best) break;           // cannot beat the incumbent any more
      tmpC[sz++] = bv;
      const word *r = G + (size_t)bv * GW;
      for (int w = 0; w < GW; ++w) P[w] &= r[w];
    }
    take(sz);
  }
  free(tmpC); free(deg); free(byd); free(P);
  return best;
}

// ---------------------------------------------------------------------------------------
// k-fixed tabu search.  S is a k-subset; f = number of edges inside S; a k-clique has
// f = k(k-1)/2.  Move: swap u in S (fewest neighbours in S) with v outside (most neighbours
// in S), preferring non-adjacent pairs; u may not re-enter for Tu iterations, v may not leave
// for Tv = 0.6 Tu, with Tu = 7 + random(missing edges).  Restart from a random greedy clique
// after L iterations without improvement.  One attempt for a given k gives up after
// max(100000, 1000 n) moves (or at the time limit).  (Idea from the k-fixed penalty / AMTS literature;
// implementation is this program's own.)

static unsigned long long rs = 0x2545F4914F6CDD1DULL;
static inline unsigned rnd() { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)(rs >> 16); }

static char *inS;
static int *dS, *Sl, *Spos, *candA, *candB;
static long long *tabu;

static void ls_add(int v)
{
  inS[v] = 1; Spos[v] = 0;
  const word *r = G + (size_t)v * GW;
  for (int w = 0; w < GW; ++w)
    for (word x = r[w]; x; x &= x - 1) ++dS[(w << 6) + ctz64(x)];
}

static void ls_remove(int v)
{
  inS[v] = 0;
  const word *r = G + (size_t)v * GW;
  for (int w = 0; w < GW; ++w)
    for (word x = r[w]; x; x &= x - 1) --dS[(w << 6) + ctz64(x)];
}

// random greedy clique, padded to k vertices; fills Sl, returns f
static long long ls_init(int k, word *P)
{
  for (int v = 0; v < GN; ++v) { inS[v] = 0; dS[v] = 0; }
  int s = rnd() % GN, m = 0;
  Sl[m++] = s; ls_add(s);
  bs_copy(P, G + (size_t)s * GW, GW);
  while (m < k) {                            // random greedy inside the common neighbourhood
    int c = bs_count(P, GW);
    if (c == 0) break;
    int t = rnd() % c, v = -1;
    for (int w = 0; w < GW && v < 0; ++w)
      for (word x = P[w]; x; x &= x - 1) if (t-- == 0) { v = (w << 6) + ctz64(x); break; }
    Sl[m++] = v; ls_add(v);
    const word *r = G + (size_t)v * GW;
    for (int w = 0; w < GW; ++w) P[w] &= r[w];
  }
  while (m < k) {                            // pad with vertices of most neighbours in S
    int bd = -1, nb = 0;
    for (int v = 0; v < GN; ++v)
      if (!inS[v]) {
        if (dS[v] > bd) { bd = dS[v]; nb = 0; }
        if (dS[v] == bd) candB[nb++] = v;
      }
    int v = candB[rnd() % nb];
    Sl[m++] = v; ls_add(v);
  }
  long long f = 0;
  for (int i = 0; i < k; ++i) { f += dS[Sl[i]]; Spos[Sl[i]] = i; }
  return f / 2;
}

static int kfixed(int k, double tend, word *P)
{
  long long target = (long long)k * (k - 1) / 2;
  long long f = ls_init(k, P), bestf = f, it = 0, noimp = 0, L = 4000 + 10LL * GN;
  long long maxit = 1000LL * GN > 100000 ? 1000LL * GN : 100000;
  for (int v = 0; v < GN; ++v) tabu[v] = 0;
  for (;;) {
    if (f == target) return 1;
    if ((it & 255) == 0 && (now() > tend || it > maxit)) return 0;
    int mind = 0x7fffffff, maxd = -1, na = 0, nb = 0;
    for (int i = 0; i < k; ++i) {
      int u = Sl[i];
      if (tabu[u] > it) continue;
      if (dS[u] < mind) { mind = dS[u]; na = 0; }
      if (dS[u] == mind) candA[na++] = u;
    }
    for (int v = 0; v < GN; ++v) {
      if (inS[v] || tabu[v] > it) continue;
      if (dS[v] > maxd) { maxd = dS[v]; nb = 0; }
      if (dS[v] == maxd) candB[nb++] = v;
    }
    if (na == 0 || nb == 0) { f = ls_init(k, P); bestf = f; noimp = 0; ++it; continue; }
    int u = candA[rnd() % na], v = candB[rnd() % nb];
    for (int t = 0; t < 8 && BTST(G + (size_t)u * GW, v); ++t) {   // prefer a non-adjacent pair
      u = candA[rnd() % na]; v = candB[rnd() % nb];
    }
    int adj = (int)BTST(G + (size_t)u * GW, v);
    f += dS[v] - dS[u] - adj;
    int p = Spos[u];
    ls_remove(u); ls_add(v);
    Sl[p] = v; Spos[v] = p;
    long long miss = target - f;
    long long Tu = 7 + rnd() % (miss > 2 ? miss : 2);
    tabu[u] = it + Tu;
    tabu[v] = it + (long long)(0.6 * Tu);
    if (f > bestf) { bestf = f; noimp = 0; }
    else if (++noimp > L) { f = ls_init(k, P); bestf = f; noimp = 0; for (int x = 0; x < GN; ++x) tabu[x] = 0; }
    ++it;
  }
}

// Improve the incumbent by k-fixed tabu search for k = best+1, best+2, ... (k-mode: k = K),
// never beyond the upper bound ub (a colouring).
void localsearch(double budget, int ub)
{
  if (GN < 2 || budget <= 0) return;
  double tend = now() + budget;
  inS = (char *)malloc(GN); dS = (int *)malloc(sizeof(int) * GN);
  Sl = (int *)malloc(sizeof(int) * (GN + 1)); Spos = (int *)malloc(sizeof(int) * GN);
  candA = (int *)malloc(sizeof(int) * GN); candB = (int *)malloc(sizeof(int) * GN);
  tabu = (long long *)malloc(sizeof(long long) * GN);
  tmpC = (int *)malloc(sizeof(int) * (GN + 1));
  word *P = (word *)malloc(sizeof(word) * GW);
  int k = kmode && best < K ? K : best + 1;
  while (k <= GN && k <= ub && now() < tend && !stopflag) {
    if (!kfixed(k, tend, P)) break;
    for (int i = 0; i < k; ++i) tmpC[i] = Sl[i];
    take(k);
    if (kmode) break;
    ++k;
  }
  free(inS); free(dS); free(Sl); free(Spos); free(candA); free(candB); free(tabu); free(tmpC); free(P);
}

// Iterated local search for a maximum independent set of the complement graph (ils_complement;
// idea: Andrade, Resende, Werneck, "Fast local search for the maximum independent set problem",
// J. Heuristics 18, 2012 -- (1,2)-swaps plus random forced insertions; own implementation).  Used
// when the complement is sparse (vc-exact: density 0.999, complement degree about 3), where the
// k-fixed tabu search on the dense rows is slow.  S is a clique of G = an independent set of the
// complement; tight[v] counts the complement neighbours of v in S.
static int *cdeg, *cbeg, *cadj, *tight, *sl, *spos, ssz;
static char *inC;
static void c_add(int v)
{
  inC[v] = 1; spos[v] = ssz; sl[ssz++] = v;
  for (int i = cbeg[v]; i < cbeg[v] + cdeg[v]; ++i) ++tight[cadj[i]];
}
static void c_remove(int v)
{
  inC[v] = 0; int p = spos[v]; sl[p] = sl[--ssz]; spos[sl[p]] = p;
  for (int i = cbeg[v]; i < cbeg[v] + cdeg[v]; ++i) --tight[cadj[i]];
}
static inline int g_adj(int u, int w) { return (int)((G[(size_t)u * GW + (w >> 6)] >> (w & 63)) & 1); }
// local search to a local optimum: free vertices in, then (1,2)-swaps
static void c_local(int *q, int *cand)
{
  for (int again = 1; again; ) {
    again = 0;
    for (int v = 0; v < GN; ++v) if (!inC[v] && tight[v] == 0) c_add(v);
    for (int s = 0; s < ssz; ++s) {
      int x = sl[s], nc = 0;
      for (int i = cbeg[x]; i < cbeg[x] + cdeg[x]; ++i) { int u = cadj[i]; if (tight[u] == 1) cand[nc++] = u; }
      if (nc < 2) continue;
      for (int a = 0; a < nc && !again; ++a)
        for (int b = a + 1; b < nc; ++b)
          if (g_adj(cand[a], cand[b])) {          // non-adjacent in the complement
            c_remove(x); c_add(cand[a]); c_add(cand[b]);
            again = 1; break;
          }
      if (again) break;
    }
  }
  (void)q;
}
int opt_ils_dmax = 32;                                 // complement average degree limit
int opt_ils_slack = 2, opt_ils_near = 0;                                 // drift below the best before reverting
void ils_complement(double budget, int ub)
{
  if (GN < 2 || budget <= 0) return;
  long long tot = 0;
  for (int v = 0; v < GN; ++v) tot += GN - 1 - bs_count(G + (size_t)v * GW, GW);
  if (tot > (long long)opt_ils_dmax * GN) return;    // complement not sparse
  double t0l = now(), tend = t0l + budget;
  cdeg = (int *)malloc(sizeof(int) * GN); cbeg = (int *)malloc(sizeof(int) * (GN + 1));
  cadj = (int *)malloc(sizeof(int) * (size_t)(tot + 1));
  tight = (int *)calloc(GN, sizeof(int)); sl = (int *)malloc(sizeof(int) * GN); spos = (int *)malloc(sizeof(int) * GN);
  inC = (char *)calloc(GN, 1);
  int *cand = (int *)malloc(sizeof(int) * GN), *bs = (int *)malloc(sizeof(int) * GN), bsz = 0;
  tmpC = (int *)malloc(sizeof(int) * (GN + 1));
  int e = 0;
  for (int v = 0; v < GN; ++v) {
    cbeg[v] = e;
    const word *r = G + (size_t)v * GW;
    for (int w = 0; w < GW; ++w) {
      word x = ~r[w];
      if (w == GW - 1 && (GN & 63)) x &= (1ULL << (GN & 63)) - 1;
      for (; x; x &= x - 1) { int u = (w << 6) + ctz64(x); if (u != v) cadj[e++] = u; }
    }
    cdeg[v] = e - cbeg[v];
  }
  cbeg[GN] = e; ssz = 0;
  for (int i = 0; i < best; ++i) {                    // start from the incumbent (original ids)
    for (int v = 0; v < GN; ++v) if (GMAP[v] == bestC[i]) { if (!inC[v] && tight[v] == 0) c_add(v); break; }
  }
  c_local(0, cand);
  bsz = ssz; memcpy(bs, sl, sizeof(int) * ssz);
  long long it = 0;
  while (bsz < ub && now() < tend && !stopflag) {
    // perturb: force one (sometimes more) random outside vertex in, removing its S-neighbours
    int nf = (rnd() % 8 == 0) ? 2 + rnd() % 3 : 1;
    for (int f = 0; f < nf; ++f) {
      int v = rnd() % GN, tries = 0;
      if (opt_ils_near)                               // prefer outside vertices with few S-neighbours
        while ((inC[v] || tight[v] > opt_ils_near) && ++tries < 200) v = rnd() % GN;
      while (inC[v] && ++tries < 250) v = rnd() % GN;
      if (inC[v]) continue;
      for (int i = cbeg[v]; i < cbeg[v] + cdeg[v]; ++i) if (inC[cadj[i]]) c_remove(cadj[i]);
      c_add(v);
    }
    c_local(0, cand);
    if (ssz > bsz) {
      bsz = ssz; memcpy(bs, sl, sizeof(int) * ssz);
      for (int i = 0; i < bsz; ++i) tmpC[i] = bs[i];
      take(bsz);
    } else if (ssz < bsz - opt_ils_slack || (++it & 4095) == 0) { // drifted too far: back to the best
      while (ssz > 0) c_remove(sl[ssz - 1]);
      for (int i = 0; i < bsz; ++i) c_add(bs[i]);
    }
  }
  if (opt_verbose) printf("c   ils: %lld restarts, best %d (%.3f s)\n", it, bsz, now() - t0l);
  free(cdeg); free(cbeg); free(cadj); free(tight); free(sl); free(spos); free(inC); free(cand); free(bs); free(tmpC);
}

// NuMVC on the complement (--ils-mode 1; idea: Cai, Su, Luo, Sattar, "NuMVC: an efficient local search
// algorithm for minimum vertex cover", JAIR 46, 2013 -- edge weighting with forgetting, configuration
// checking, two-stage exchange; own implementation).  A vertex cover of the complement is the
// complement of a clique of G.  dscore(v): for v in the cover minus the weight it alone covers, for v
// outside the weight of its uncovered edges.
static int *ne_u, *ne_v, *ewt, *unc, *upos, nunc, *vedge, *vbeg;
static long long *dsc, *stamp;
static char *inV, *conf;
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
void numvc_complement(double budget, int ub)
{
  int n = GN;
  long long tot = 0;
  for (int v = 0; v < n; ++v) tot += n - 1 - bs_count(G + (size_t)v * GW, GW);
  if (n < 2 || budget <= 0 || tot > (long long)opt_ils_dmax * n) return;
  int m = (int)(tot / 2);
  double t0l = now(), tend = t0l + budget;
  ne_u = (int *)malloc(sizeof(int) * (m + 1)); ne_v = (int *)malloc(sizeof(int) * (m + 1));
  ewt = (int *)malloc(sizeof(int) * (m + 1)); unc = (int *)malloc(sizeof(int) * (m + 1)); upos = (int *)malloc(sizeof(int) * (m + 1));
  vbeg = (int *)calloc(n + 2, sizeof(int)); vedge = (int *)malloc(sizeof(int) * (2 * (size_t)m + 1));
  dsc = (long long *)calloc(n, sizeof(long long)); stamp = (long long *)calloc(n, sizeof(long long));
  inV = (char *)calloc(n, 1); conf = (char *)malloc(n);
  tmpC = (int *)malloc(sizeof(int) * (n + 1));
  int e = 0;
  for (int v = 0; v < n; ++v) {
    const word *r = G + (size_t)v * GW;
    for (int w = (v >> 6); w < GW; ++w) {
      word x = ~r[w];
      if (w == (v >> 6)) x &= (v & 63) == 63 ? 0 : (~0ULL << ((v & 63) + 1));   // only u > v
      if (w == GW - 1 && (n & 63)) x &= (1ULL << (n & 63)) - 1;
      for (; x; x &= x - 1) { int u = (w << 6) + ctz64(x); ne_u[e] = v; ne_v[e] = u; ewt[e] = 1; ++vbeg[v + 1]; ++vbeg[u + 1]; ++e; }
    }
  }
  m = e;
  for (int v = 0; v < n; ++v) vbeg[v + 1] += vbeg[v];
  int *fill = (int *)malloc(sizeof(int) * (n + 1));
  memcpy(fill, vbeg, sizeof(int) * n);
  for (int i = 0; i < m; ++i) { vedge[fill[ne_u[i]]++] = i; vedge[fill[ne_v[i]]++] = i; }
  free(fill);
  // start: the cover = all vertices outside the incumbent clique (original ids -> working)
  char *inK = (char *)calloc(n, 1);
  int *o2w = (int *)malloc(sizeof(int) * (N0 + 1));
  for (int v = 0; v < N0 + 1; ++v) o2w[v] = -1;
  for (int v = 0; v < n; ++v) o2w[GMAP[v]] = v;
  for (int i = 0; i < best; ++i) if (bestC[i] >= 0 && bestC[i] <= N0 && o2w[bestC[i]] >= 0) inK[o2w[bestC[i]]] = 1;
  nunc = 0;
  for (int i = 0; i < m; ++i) upos[i] = -1;
  for (int v = 0; v < n; ++v) { inV[v] = !inK[v]; conf[v] = 1; }
  for (int i = 0; i < m; ++i) {                       // dscores from scratch
    int a = ne_u[i], b = ne_v[i];
    if (!inV[a] && !inV[b]) { nv_uncover(i); dsc[a] += 1; dsc[b] += 1; }
    else if (inV[a] && !inV[b]) dsc[a] -= 1;
    else if (!inV[a] && inV[b]) dsc[b] -= 1;
  }
  while (nunc > 0) {                                  // the incumbent may not be maximal: repair
    int ed = unc[0], a = ne_u[ed]; nv_add(a, 0);
  }
  int csz = 0; for (int v = 0; v < n; ++v) csz += inV[v];
  int bestk = n - csz;
  long long step = 0, wsum = m; double gamma = 0.5 * n, rho = 0.3;
  while (bestk < ub && now() < tend && !stopflag) {
    if (nunc == 0) {                                 // a cover: record the clique, then shrink
      if (n - csz > bestk || (n - csz > best)) {
        bestk = n - csz; int k = 0;
        for (int v = 0; v < n; ++v) if (!inV[v]) tmpC[k++] = v;
        take(k);
        if (bestk >= ub) break;
      }
      int u = -1;
      for (int v = 0; v < n; ++v) if (inV[v] && (u < 0 || dsc[v] > dsc[u])) u = v;
      nv_remove(u, step); --csz;
      continue;
    }
    ++step;
    int u = -1;                                       // stage 1: remove the best cover vertex
    for (int v = 0; v < n; ++v)
      if (inV[v] && (u < 0 || dsc[v] > dsc[u] || (dsc[v] == dsc[u] && stamp[v] < stamp[u]))) u = v;
    nv_remove(u, step);
    int ed = unc[rnd() % nunc], a = ne_u[ed], b = ne_v[ed], v;   // stage 2: add an endpoint
    if (!conf[a]) v = b; else if (!conf[b]) v = a;
    else v = (dsc[a] > dsc[b] || (dsc[a] == dsc[b] && stamp[a] < stamp[b])) ? a : b;
    nv_add(v, step);
    for (int i = 0; i < nunc; ++i) { int f = unc[i]; ++ewt[f]; ++dsc[ne_u[f]]; ++dsc[ne_v[f]]; }
    wsum += nunc;
    if (wsum > gamma * m) {                          // forgetting
      wsum = 0;
      for (int i = 0; i < m; ++i) { ewt[i] = (int)(rho * ewt[i]); if (ewt[i] < 1) ewt[i] = 1; wsum += ewt[i]; }
      for (int x = 0; x < n; ++x) dsc[x] = 0;
      for (int i = 0; i < m; ++i) {
        int p = ne_u[i], q = ne_v[i];
        if (!inV[p] && !inV[q]) { dsc[p] += ewt[i]; dsc[q] += ewt[i]; }
        else if (inV[p] && !inV[q]) dsc[p] -= ewt[i];
        else if (!inV[p] && inV[q]) dsc[q] -= ewt[i];
      }
    }
  }
  if (opt_verbose) printf("c   numvc: %lld steps, best %d (%.3f s)\n", step, bestk, now() - t0l);
  free(ne_u); free(ne_v); free(ewt); free(unc); free(upos); free(vbeg); free(vedge); free(dsc); free(stamp);
  free(inV); free(conf); free(tmpC); free(inK); free(o2w);
}
