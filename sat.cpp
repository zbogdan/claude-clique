// sat.cpp -- MaxSAT-style reduction of the branching set.
//
// After colour_sort, the candidate set P is covered by soft clauses:
//   * the low classes L_1..L_nl (nl = kmin-1), each an independent set,
//   * the branching vertices, grouped by their colour class (>= kmin).
// A clique picks at most one vertex per clause, so for a set of clauses containing t
// pairwise disjoint inconsistent subsets (no clique meets every clause of the subset),
// omega <= #clauses - t.
//
// For each branching vertex v (in increasing colour order) we treat {v} as a unit clause
// and run unit propagation over the still unused low classes: setting u true falsifies all
// non-neighbours of u.  A clause losing all literals is a conflict; tracing back which
// clauses forced the falsifying literals yields an inconsistent subset S.  If propagation
// alone finds no conflict, failed-literal detection is tried: for a small unsatisfied class c,
// every live literal u of c is assumed in turn; if each assumption leads to a conflict, then
// c, the reasons of all those conflicts and the reasons why c's other literals are already
// false form an inconsistent subset.  The clauses of S are marked used (so subsets stay
// disjoint) and v is "absorbed": it stays in P but is not branched on.
// Soundness: the clauses {L_i} + {{a} : a absorbed} contain one disjoint inconsistent subset
// per absorbed vertex, so U+A (low vertices plus absorbed ones) has clique number
// <= nl = best-|C|.  When branching on a remaining vertex x = ord[i], the remaining set is
// U + A + ord[0..i], hence its bound is nl + (number of distinct colours among ord[0..i]);
// this is what col[] is rewritten to.
#include "cl2.h"

#define SATISFIED (1 << 29)   // wsz value of a clause that has a true literal

static int *clof;          // vertex -> low class index
static int *csz;           // size of each low class
static int *wsz;           // live literals per clause during propagation
static char *used;         // low class already in an inconsistent subset
// propagation trail: literal and its origin: clause index (unit propagation), -1 (the tested
// branching vertex), -2-c (failed-literal assumption taken from clause c)
static int *lit, *src;
static int *khead, *knext, *kstep, *klast;   // per clause: list of steps that falsified a literal
static int nsteps, nk;
// Relaxation (--satrelax; Li, Jiang, Xu, LION 2015, incremental MaxSAT reasoning): instead of marking
// the clauses of a conflict used, each gets a new literal z (one "z-pair" per clause and conflict).
// The z's of one conflict are pairwise non-adjacent and non-adjacent to their own class, adjacent to
// everything else; so they interact only with the z's of the same conflict, and the clauses stay
// available for later conflicts.  z literals appear on the trail as ZOFF + pair id.
#define ZOFF (1 << 28)
static int npair, capp, ngroup, capg;
static int *pcl, *pgrp, *pnext;                     // pair: clause, group, next pair of the clause
static int *ghead, *gcnt, *gpairs;                  // group: first index into gpairs, size
static int *zhead, *zc;                             // clause: first pair, number of pairs
static char *zlive, *zlivesave;
// saved state after base propagation (failed-literal detection restarts from it)
static word *Zsave;
static int *wszsave, *kheadsave, *klastsave;
// conflict analysis
static unsigned *inS, *cvis, *vis;
static unsigned ist, vst;
static int *Slist, *WL, ns;

static int capt;                                    // capacity of the trail arrays (lit, src, kstep, knext, vis)

static void ensure_trail(int need)
{
  if (need <= capt) return;
  int nc = 2 * need;
  lit = (int *)realloc(lit, sizeof(int) * nc); src = (int *)realloc(src, sizeof(int) * nc);
  kstep = (int *)realloc(kstep, sizeof(int) * nc); knext = (int *)realloc(knext, sizeof(int) * nc);
  vis = (unsigned *)realloc(vis, sizeof(unsigned) * nc);
  memset(vis + capt, 0, sizeof(unsigned) * (nc - capt));
  capt = nc;
}

// the remaining literal of a unit clause c: a live vertex, else a live z
static int unit_lit(int c, const word *Z)
{
  int x = bs_and_first(Z, cls + (size_t)c * GW, GW);
  if (x >= 0) return x;
  for (int p = zhead[c]; p >= 0; p = pnext[p]) if (zlive[p]) return ZOFF + p;
  return -1;
}

// a new conflict: one z per clause of Slist, all in a new group
static void add_group(void)
{
  if (npair + ns > capp) {
    capp = 2 * (npair + ns) + 64;
    pcl = (int *)realloc(pcl, sizeof(int) * capp); pgrp = (int *)realloc(pgrp, sizeof(int) * capp);
    pnext = (int *)realloc(pnext, sizeof(int) * capp); gpairs = (int *)realloc(gpairs, sizeof(int) * capp);
    zlive = (char *)realloc(zlive, capp); zlivesave = (char *)realloc(zlivesave, capp);
  }
  if (ngroup + 1 > capg) {
    capg = 2 * (ngroup + 1) + 16;
    ghead = (int *)realloc(ghead, sizeof(int) * capg); gcnt = (int *)realloc(gcnt, sizeof(int) * capg);
  }
  int g = ngroup++;
  ghead[g] = npair; gcnt[g] = ns;
  for (int i = 0; i < ns; ++i) {
    int c = Slist[i], p = npair++;
    pcl[p] = c; pgrp[p] = g; pnext[p] = zhead[c]; zhead[c] = p; ++zc[c];
    gpairs[p] = p;
  }
}

void sat_init(int n)
{
  int m = n + 2;
  clof = (int *)malloc(sizeof(int) * m);
  csz = (int *)malloc(sizeof(int) * m);
  wsz = (int *)malloc(sizeof(int) * m);
  used = (char *)malloc(m);
  capt = m + 2;
  lit = (int *)malloc(sizeof(int) * capt);
  src = (int *)malloc(sizeof(int) * capt);
  khead = (int *)malloc(sizeof(int) * m);
  klast = (int *)malloc(sizeof(int) * m);
  knext = (int *)malloc(sizeof(int) * capt);
  kstep = (int *)malloc(sizeof(int) * capt);
  zhead = (int *)malloc(sizeof(int) * m);
  zc = (int *)calloc(m, sizeof(int));
  wszsave = (int *)malloc(sizeof(int) * m);
  kheadsave = (int *)malloc(sizeof(int) * m);
  klastsave = (int *)malloc(sizeof(int) * m);
  Zsave = (word *)malloc(sizeof(word) * (WORDS(n) + 1));
  inS = (unsigned *)calloc(m, sizeof(unsigned));
  cvis = (unsigned *)calloc(m, sizeof(unsigned));
  vis = (unsigned *)calloc(capt, sizeof(unsigned));
  Slist = (int *)malloc(sizeof(int) * m);
  WL = (int *)malloc(sizeof(int) * m);
  ist = vst = 0;
}

static void next_ist()
{
  if (++ist == 0) { memset(inS, 0, sizeof(unsigned) * (N0 + 2)); ist = 1; }
  ns = 0;
}

static void next_vst()
{
  if (++vst == 0) {
    memset(cvis, 0, sizeof(unsigned) * (N0 + 2));
    memset(vis, 0, sizeof(unsigned) * (N0 + 4));
    vst = 1;
  }
}

// Propagate trail steps from..nsteps-1 over Z = cZ; returns a conflict clause or -1.
static int propagate(int from)
{
  word *Z = cZ;
  for (int s = from; s < nsteps; ++s) {
    int u = lit[s], o = src[s];
    if (u >= ZOFF) {                                // a z literal set true: its group-mates become false
      int p = u - ZOFF, g = pgrp[p];
      zlive[p] = 0;
      if (o >= 0) wsz[o] = SATISFIED; else if (o <= -2) wsz[-2 - o] = SATISFIED;
      for (int i = ghead[g]; i < ghead[g] + gcnt[g]; ++i) {
        int q = gpairs[i];
        if (q == p || !zlive[q]) continue;
        zlive[q] = 0;
        int c = pcl[q];
        if (klast[c] != s) { klast[c] = s; kstep[nk] = s; knext[nk] = khead[c]; khead[c] = nk; ++nk; }
        if (--wsz[c] == 0) return c;
        if (wsz[c] == 1) { lit[nsteps] = unit_lit(c, Z); src[nsteps] = c; ++nsteps; }
      }
      continue;
    }
    if (o >= 0) { BCLR(Z, u); wsz[o] = SATISFIED; }
    else if (o <= -2) { BCLR(Z, u); wsz[-2 - o] = SATISFIED; }
    const word *r = G + (size_t)u * GW;
    for (int w = 0; w < GW; ++w) {
      word x = Z[w] & ~r[w];
      if (!x) continue;
      Z[w] &= r[w];
      for (; x; x &= x - 1) {
        int y = (w << 6) + ctz64(x), c = clof[y];
        if (klast[c] != s) { klast[c] = s; kstep[nk] = s; knext[nk] = khead[c]; khead[c] = nk; ++nk; }
        if (--wsz[c] == 0) return c;
        if (wsz[c] == 1) {
          lit[nsteps] = unit_lit(c, Z);
          src[nsteps] = c; ++nsteps;
        }
      }
    }
  }
  return -1;
}

// Add to Slist every clause involved in making all literals of c0 false.
static void analyze(int c0)
{
  next_vst();
  int nw = 0;
  WL[nw++] = c0; cvis[c0] = vst;
  for (int i = 0; i < nw; ++i) {
    int c = WL[i];
    if (inS[c] != ist) { inS[c] = ist; Slist[ns++] = c; }
    for (int e = khead[c]; e >= 0; e = knext[e]) {
      int s = kstep[e];
      if (vis[s] == vst) continue;
      vis[s] = vst;
      int o = src[s];                        // -1: the tested vertex; <= -2: assumption (its
      if (o >= 0 && cvis[o] != vst) {        // clause is added by the caller)
        cvis[o] = vst; WL[nw++] = o;
      }
    }
  }
}

#ifdef CL2_CHECK
// Certificate check (test builds): no clique may contain v and meet every clause of Slist.
// Exhaustive: pick one vertex per clause, each adjacent to v and to all earlier picks.
static long long chk_count;
static int chk_rec(int i, const word *Q)
{
  if (i == ns) return 1;                     // a clique meeting every clause: subset is NOT inconsistent
  const word *cc = cls + (size_t)Slist[i] * GW;
  word *nQ = (word *)malloc(sizeof(word) * GW);
  int found = 0;
  for (int w = 0; w < GW && !found; ++w)
    for (word x = cc[w] & Q[w]; x && !found; x &= x - 1) {
      int u = (w << 6) + ctz64(x);
      bs_and(nQ, Q, G + (size_t)u * GW, GW);
      found = chk_rec(i + 1, nQ);
    }
  free(nQ);
  return found;
}
static void check_subset(int v)
{
  ++chk_count;
  word *Q = (word *)malloc(sizeof(word) * GW);
  bs_copy(Q, G + (size_t)v * GW, GW);       // candidates adjacent to v
  if (chk_rec(0, Q)) { fprintf(stderr, "CL2_CHECK: inconsistent subset claim is false (v=%d, %d clauses)\n", v, ns); abort(); }
  free(Q);
}
#endif

static void mark_used(word *Zbase)
{
  for (int i = 0; i < ns; ++i) {
    int c = Slist[i];
    used[c] = 1;
    const word *cc = cls + (size_t)c * GW;
    for (int w = 0; w < GW; ++w) Zbase[w] &= ~cc[w];
  }
}

static void restore(int nl, int nsb, int nkb)
{
  bs_copy(cZ, Zsave, GW);
  memcpy(wsz, wszsave, sizeof(int) * nl);
  memcpy(khead, kheadsave, sizeof(int) * nl);
  memcpy(klast, klastsave, sizeof(int) * nl);
  if (opt_satrelax) memcpy(zlive, zlivesave, npair);
  nsteps = nsb; nk = nkb;
}

// a conflict was analysed: relaxation adds a z-group, otherwise the clauses are marked used
static void record_conflict(word *Zbase)
{
  if (opt_satrelax) add_group(); else mark_used(Zbase);
}

// Returns 1 if v is absorbed (an inconsistent subset was found and marked used).
static int try_absorb(int v, int nl, word *Zbase)
{
  bs_copy(cZ, Zbase, GW);
  if (opt_satrelax) {
    ensure_trail(GN + npair + nl + 4);
    memset(zlive, 1, npair);
    for (int c = 0; c < nl; ++c) { wsz[c] = csz[c] + zc[c]; khead[c] = -1; klast[c] = -1; }
  } else
    for (int c = 0; c < nl; ++c) { wsz[c] = used[c] ? SATISFIED : csz[c]; khead[c] = -1; klast[c] = -1; }
  nsteps = 0; nk = 0;
  lit[nsteps] = v; src[nsteps] = -1; ++nsteps;
  for (int c = 0; c < nl; ++c)              // classes that are already unit
    if (wsz[c] == 1) {
      lit[nsteps] = unit_lit(c, cZ);
      src[nsteps] = c; ++nsteps;
    }
  next_ist();
  int cf = propagate(0);
  if (cf >= 0) {
    analyze(cf);
#ifdef CL2_CHECK
    if (!opt_satrelax) check_subset(v);      // with relaxation the conflict may rest on z literals
#endif
    record_conflict(Zbase);
    return 1;
  }
  if (opt_fl <= 0) return 0;

  // failed-literal detection on small unsatisfied classes
  bs_copy(Zsave, cZ, GW);
  memcpy(wszsave, wsz, sizeof(int) * nl);
  memcpy(kheadsave, khead, sizeof(int) * nl);
  memcpy(klastsave, klast, sizeof(int) * nl);
  if (opt_satrelax) memcpy(zlivesave, zlive, npair);
  int nsb = nsteps, nkb = nk, tries = 0;
  for (int size = 2; size <= opt_flsize; ++size)
    for (int c = 0; c < nl; ++c) {
      if (wszsave[c] != size) continue;
      if (opt_satrelax && zc[c] > 0) continue;   // only classes without z literals (conservative)
      if (tries++ >= opt_fl) return 0;
      ++st_fltests;
      next_ist();
      int allfail = 1;
      const word *cc = cls + (size_t)c * GW;
      for (int w = 0; w < GW && allfail; ++w)
        for (word x = Zsave[w] & cc[w]; x; x &= x - 1) {
          restore(nl, nsb, nkb);
          lit[nsteps] = (w << 6) + ctz64(x); src[nsteps] = -2 - c; ++nsteps;
          int f = propagate(nsb);
          if (f < 0) { allfail = 0; break; }
          analyze(f);
        }
      if (allfail) {
        restore(nl, nsb, nkb);               // base killers: why c's other literals are false
        analyze(c);
#ifdef CL2_CHECK
        if (!opt_satrelax) check_subset(v);
#endif
        record_conflict(Zbase);
        ++st_flabs;
        return 1;
      }
    }
  return 0;
}

int sat_filter(int kmin, int *ord, int *col, int cnt)
{
  int nl = nlow;
  if (nl < kmin - 1 || nl <= 0) return cnt;
  word *Zbase = walloc(GW);
  bs_zero(Zbase, GW);
  for (int c = 0; c < nl; ++c) {
    const word *cc = cls + (size_t)c * GW;
    int s = 0;
    for (int w = 0; w < GW; ++w) {
      Zbase[w] |= cc[w];
      for (word x = cc[w]; x; x &= x - 1) { clof[(w << 6) + ctz64(x)] = c; ++s; }
    }
    csz[c] = s; used[c] = 0;
    zhead[c] = -1; zc[c] = 0;
  }
  npair = 0; ngroup = 0;
  int out = 0;
  for (int i = 0; i < cnt; ++i) {
    ++st_satcalls;
    if (try_absorb(ord[i], nl, Zbase)) { ++st_absorbed; continue; }
    ord[out] = ord[i]; col[out] = col[i]; ++out;
  }
  int d = 0, last = -1;
  for (int i = 0; i < out; ++i) {
    if (col[i] != last) { ++d; last = col[i]; }
    col[i] = nl + d;
  }
  wtop -= GW;
  return out;
}
