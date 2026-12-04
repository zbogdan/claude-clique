// search.cpp -- branch and bound on the working graph.
#include "cl2.h"
#include <math.h>
#include <signal.h>
#include <unistd.h>

int GN, GW;
word *G;
int *GMAP;

int best;
int *bestC, *C;
long long nodes;
long long st_absorbed, st_recoloured, st_compact;
long long st_satcalls, st_rcalls, st_branched, st_filtered, st_zdel, st_zcalls, st_fltests, st_flabs;
static int *zcl;
int st_maxdepth;
double tsearch0, tdeadline, last_share, soft_rival, tglobal, race_scale = 1, soft_budget;
// --race-fork: this process is a racing probe; at a slice deadline it reports to the controller
// (pipe rf_wfd), stops itself and, resumed, reads its next deadline (pipe rf_rfd; 0 = none)
int rf_mode, rf_wfd = -1, rf_rfd = -1;
int soft_deadline, soft_continued;
long long nodes0;

// Progress estimate.  Default: the learned estimate below.  Alternative (--eta-beta, and with
// --root-seq): for the active node at depth d: ptot[d] branches, pdone[d] finished.
// Child j gets weight beta^gap_j, gap_j = colour bound of the child - (best - |C|) at the time
// the node was expanded (larger gap, larger subtree; beta = 1: all children equal).  With
// share_d = (weight of finished children) / (total weight) and the weight of the running child
// as its fraction, the explored part of the tree is  sum_d share_d * prod_{e<d} frac_e.
static int *ptot, *pdone, *pbase, **pcol;

// Learned estimate.  A stack of the topmost ESTK branching nodes with at least two children on
// the current path (normal and partite nodes alike; one-child nodes carry no information and are
// skipped).  Per entry and child j, in processing order: ex = size of the candidate set child j
// gets, eb = its bound (cut off when eb <= best), esz = node count once finished (-1: deleted by
// symmetry or dominance, not used).  ln(1+size) is fitted linearly in x over the finished
// siblings and predicts the unfinished ones (entries below EFEAT: x = 0, the mean of the finished
// siblings); the running child is estimated recursively.
#define EDEPTH 3                                     // dominance depth for --dom 2
#define ESTK 64
#define EFEAT 4                                     // entries with the regression feature x
struct EstLevel { int n, k, *x, *b; long long *sz, node0; };
static EstLevel estk[ESTK];
static int nest;                                    // entries in use
static int est_push(int n)
{
  if (nest >= ESTK || n < 2) return 0;
  EstLevel &e = estk[nest++];
  e.n = n; e.k = 0;
  e.x = (int *)malloc(sizeof(int) * 2 * (size_t)n); e.b = e.x + n;
  e.sz = (long long *)malloc(sizeof(long long) * (size_t)n);
  e.node0 = nodes;
  return 1;
}
static void est_pop(void) { --nest; free(estk[nest].x); free(estk[nest].sz); }
static inline void est_start(int on) { if (on) estk[nest - 1].node0 = nodes; }
static inline void est_done(int on) { if (on) { EstLevel &e = estk[nest - 1]; e.sz[e.k++] = nodes - e.node0; } }
static inline void est_skip(int on) { if (on) { EstLevel &e = estk[nest - 1]; e.sz[e.k++] = -1; } }
static double nextrep;

static void fmt_dur(char *buf, double s)
{
  if (s < 0 || s != s) sprintf(buf, "?");
  else if (s < 120) sprintf(buf, "%.0f s", s);
  else if (s < 7200) sprintf(buf, "%.1f min", s / 60);
  else if (s < 172800) sprintf(buf, "%.1f h", s / 3600);
  else if (s < 3.15e9) sprintf(buf, "%.1f days", s / 86400);
  else sprintf(buf, "> 100 years");
}

// explored share of the tree under child weights beta^gap
static double explored(int depth, double beta)
{
  double f = 0, w = 1;
  for (int d = 0; d < depth; ++d) {
    int n = ptot[d], k = pdone[d];
    if (n <= 0 || k >= n) break;
    double tot = 0, done = 0, cur = 1;
    if (pcol[d] && beta != 1.0) {
      // children are taken from index n-1 downwards; the finished ones are n-1 .. n-k
      for (int j = 0; j < n; ++j) {
        int g = pcol[d][j] - pbase[d];
        double wj = pow(beta, g < 0 ? 0 : (g > 60 ? 60 : g));
        tot += wj;
        if (j >= n - k) done += wj;
        if (j == n - k - 1) cur = wj;
      }
    } else { tot = n; done = k; cur = 1; }
    f += w * done / tot;
    w *= cur / tot;
  }
  return f;
}

static double est_tree(void)
{
  if (nest == 0) return (double)(nodes - nodes0);
  double R = (double)(nodes - estk[nest - 1].node0);  // running child of the deepest entry so far
  for (int d = nest - 1; d >= 0; --d) {
    const EstLevel &e = estk[d];
    double sx = 0, sy = 0, sxx = 0, sxy = 0, done = 0; int m = 0;
    for (int j = 0; j < e.k; ++j) {
      if (e.sz[j] < 0) continue;
      double y = log(1.0 + (double)e.sz[j]);
      sx += e.x[j]; sy += y; sxx += (double)e.x[j] * e.x[j]; sxy += e.x[j] * y; ++m;
      done += (double)e.sz[j];
    }
    double a = 0, b = 0; int fit = 0;
    if (m >= 3 && m * sxx - sx * sx > 1e-9) {
      b = (m * sxy - sx * sy) / (m * sxx - sx * sx);
      if (b < 0) b = 0;
      a = (sy - b * sx) / m; fit = 1;
    }
    double rem = 0;
    for (int j = e.k + 1; j < e.n; ++j) {            // children not yet started
      if (e.b[j] <= best) continue;                  // will be cut off by the bound
      if (fit) rem += exp(a + b * e.x[j]) - 1;
      else rem += m > 0 ? done / m : R;
    }
    R = done + R + rem;                              // estimate of this entry's subtree
  }
  return R;
}

static void report(int depth, double t)
{
  // learned estimate (finished siblings predict the rest); uniform weights as fallback
  double f = opt_rootseq == 2 || opt_beta != 1.0 ? explored(depth, opt_beta) : (double)(nodes - nodes0) / est_tree();
  if (opt_etaeval) {                         // calibration output: share for several betas
    static const double betas[] = { 1, 1.25, 1.5, 1.75, 2, 2.5, 3, 4 };
    printf("c etaeval %.3f %.6g", t - tsearch0, (double)(nodes - nodes0) / est_tree());
    for (int i = 0; i < 8; ++i) printf(" %.6g", explored(depth, betas[i]));
    printf("\n");
  }
  double el = t - tsearch0;
  char eta[64], els[64];
  fmt_dur(els, el);
  if (f > 0) fmt_dur(eta, el * (1 - f) / f); else sprintf(eta, "?");
  if (getenv("MCP_ESTDBG")) for (int d = 0; d < nest; ++d) {
    int m = 0, live = 0; for (int j = 0; j < estk[d].k; ++j) m += estk[d].sz[j] >= 0;
    for (int j = estk[d].k + 1; j < estk[d].n; ++j) live += estk[d].b[j] > best;
    printf("c   est %d: n %d done %d (fit %d) live-rest %d running %lld\n", d, estk[d].n, estk[d].k, m, live, nodes - estk[d].node0);
  }
  printf("c progress %s  nodes %lld (%.0f/s)  best %d  depth %d  root %d/%d  done ~%.4g%%  ETA ~%s\n",
         els, nodes - nodes0, el > 0 ? (nodes - nodes0) / el : 0.0, best, depth, pdone[0], ptot[0], 100 * f, eta);
  fflush(stdout);
}
int stopflag;
double tbest;

word *warena; size_t wtop, wcap;
int *iarena;  size_t itop, icap;

// --root-doll: Russian dolls over blocks of the vertex order (see search_root).  doll_c[b] is the
// clique number of the prefix up to block b; doll_ob maps an original vertex id to its block.
static int doll_on, doll_target, *doll_c, *doll_ob;
int opt_dollrev;                                    // --doll-rev: blocks from the last one backwards
long long st_dollprune;

void record(int sz)
{
  best = sz;
  memcpy(bestC, C, sizeof(int) * sz);
  tbest = now();
  if (opt_verbose) { printf("c   new incumbent %d  (%.3f s, %lld nodes)\n", sz, tbest - t0, nodes); fflush(stdout); }
  if (kmode && best >= K) stopflag = 2;
  if (doll_on && sz >= doll_target) stopflag = 4;   // a doll step needs one clique of its target
}

static void expand(word *P, int csize);
static void tick(int depth);

// Subtree-size predictor for gating heavy reasoning.  Per depth d, an online least-squares fit
// of y = ln(1 + subtree size) against x = |P| over the finished nodes of that depth that reached
// branch().  Depths with fewer than 20 samples: depth <= 2 counts as large, deeper as small.
long long st_heavy;
static double *gsx, *gsy, *gsxx, *gsxy, *gcnt;
static double predict_size(int d, int pc)
{
  double n = gcnt[d];
  if (n < 20) return d <= 2 ? 1e30 : 0;
  double den = n * gsxx[d] - gsx[d] * gsx[d];
  double b = den > 1e-9 ? (n * gsxy[d] - gsx[d] * gsy[d]) / den : 0;
  double a = (gsy[d] - b * gsx[d]) / n;
  double y = a + b * pc;
  return y > 69 ? 1e30 : exp(y);
}
// Colouring candidates for --heavy-select: 0 standard, 1 sorted, 2 IG passes, 3 IG + sorted.
// Each is followed by the SAT absorption; the cost of the result is the predicted total size
// of the children it would create (depth d+1 model, feature = child's candidate-set size).
long long st_sel[4];
static int run_candidate(int v, word *P, int pc, int kmin, int *ord, int *col)
{
  int cnt;
  if (v == 0) cnt = colour_sort(P, pc, kmin, ord, col);
  else {
    int sv = opt_hsort; opt_hsort = (v == 1 || v == 3);
    cnt = colour_heavy(P, pc, kmin, ord, col, v >= 2 ? (opt_hig > 0 ? opt_hig : 2) : 0);
    opt_hsort = sv;
  }
  if (opt_sat && cnt > 0 && kmin > 1) {
    int fl_save = opt_fl;
    if (opt_hfl >= 0) opt_fl = opt_hfl;
    cnt = sat_filter(kmin, ord, col, cnt);
    opt_fl = fl_save;
  }
  return cnt;
}
static double predicted_work(const word *P, const int *ord, const int *col, int cnt, int csize)
{
  word *T = cZ;                                   // free scratch here (SAT is finished)
  bs_copy(T, P, GW);
  double w = 0;
  for (int j = cnt - 1; j >= 0; --j) {
    if (csize + col[j] <= best) break;
    w += predict_size(csize + 1, bs_and_count(T, G + (size_t)ord[j] * GW, GW));
    BCLR(T, ord[j]);
  }
  return w;
}

// Orbits of Aut(G[P]) for this node, or NULL (symmetry off, nauty missing, or trivial group).
// Allocated in the node's arena frame (released by branch_loop).
static int fruitless;                             // consecutive computations with trivial group
int opt_symre = 0;
long long st_symre, st_symdel2;
static int sym_guard(void)                          // nauty's time cap and the deadline (nauty cannot be interrupted)
{
  if (opt_symcap && st_symtime > 5 && st_symtime > 0.1 * (now() - t0)) return 0;
  return !(tdeadline > 0 && now() > tdeadline);
}
static int *node_orbits(const word *P, int pc, int csize, int heavy)
{
  if (!opt_sym || !(csize == 0 || (opt_sym >= 2 && heavy)) || pc < 2) return 0;
  if (fruitless >= 50) return 0;                   // the graph shows no symmetry: stop asking
  // nauty's share of the search time capped at 10 % (rand-2-40-180-84-090-80: 143 of 600 s)
  if (opt_symcap && st_symtime > 5 && st_symtime > 0.1 * (now() - t0)) return 0;
  if (tdeadline > 0 && now() > tdeadline) return 0;  // nauty cannot be interrupted
  int *orb = ialloc(GN);
  int no = sym_orbits(P, pc, orb);
  if (no < 0 || no == pc) { ++fruitless; return 0; }
  fruitless = 0;
  return orb;
}

static void learn_size(int d, int pc, long long size)
{
  double y = log(1.0 + (double)size);
  gsx[d] += pc; gsy[d] += y; gsxx[d] += (double)pc * pc; gsxy[d] += pc * y; gcnt[d] += 1;
}

// Class-coverage filter.  P is covered by ncls colour classes (low ones in cls, high ones given
// by ord/col) and a clique beating the incumbent needs kmin more vertices from P, one per class.
// u can be in it only if at least kmin-1 classes other than its own contain a neighbour of u,
// so u is deleted when z(u) = #other classes without a neighbour of u exceeds ncls - kmin.
// Deleted vertices are taken out of their class at once (they are in no solution), which
// makes later tests stronger.  Returns the number of deleted vertices.
static int zfilter(word *P, int kmin, const int *ord, const int *col, int cnt)
{
  int m = ncls, g = m - kmin, nl = nlow, del = 0;
  ++st_zcalls;
  for (int c = nl; c < m; ++c) bs_zero(cls + (size_t)c * GW, GW);
  for (int i = 0; i < cnt; ++i) BSET(cls + (size_t)(col[i] - 1) * GW, ord[i]);
  for (int c = 0; c < m; ++c) {
    const word *cc = cls + (size_t)c * GW;
    for (int w = 0; w < GW; ++w)
      for (word x = cc[w]; x; x &= x - 1) zcl[(w << 6) + ctz64(x)] = c;
  }
  for (int w = 0; w < GW; ++w)
    for (word x = P[w]; x; x &= x - 1) {
      int u = (w << 6) + ctz64(x), cu = zcl[u], z = 0;
      const word *r = G + (size_t)u * GW;
      for (int c = 0; c < m; ++c) {
        if (c == cu) continue;
        if (bs_and_empty(cls + (size_t)c * GW, r, GW) && ++z > g) break;
      }
      if (z > g) { BCLR(P, u); BCLR(cls + (size_t)cu * GW, u); ++del; }
    }
  return del;
}

// Colour P, then branch on the vertices whose colour bound can beat the incumbent,
// highest colour first.  P is consumed (branched vertices are removed from it).
// Branch on the vertices of ord[0..cnt-1] (highest colour first); releases the node's arena
// space (wmark, imark) at the end.
// Dominance (McCreesh & Prosser, SoCS 2016, "lazy global domination"; our implementation): after
// v's subtree is finished without improvement, a remaining candidate w with N(w) & P subset of N(v)
// is removed -- any improving clique with w would give one with v (swap w for v), which v's subtree
// excluded.  Each removal rests on an earlier completed subtree, so it composes soundly with orbit
// pruning (no circular justification).
long long st_domdel;
static void dominance(word *P, int v)
{
  const word *rv = G + (size_t)v * GW;
  for (int w = 0; w < GW; ++w)
    for (word x = P[w]; x; x &= x - 1) {
      int u = (w << 6) + ctz64(x);
      const word *ru = G + (size_t)u * GW;
      int dom = 1;
      for (int i = 0; i < GW; ++i)
        if (ru[i] & P[i] & ~rv[i]) { dom = 0; break; }
      if (dom) { BCLR(P, u); ++st_domdel; }
    }
}

// Must-hit sets (--mhit, own idea N1).  A vertex x whose subtree is finished at a node with clique C
// lies, together with C, in no clique larger than best.  Below that node, as long as x stays adjacent
// to every vertex added to C, an improving clique Q in the candidate set P must contain a non-neighbour
// of x (otherwise Q + x is larger and was covered by x's subtree): Q meets D_x = P \ N(x).  The sets
// D_x of finished siblings and those inherited from ancestors are passed down (intersected with the
// child's P; dropped once the branching vertex hits them or is not adjacent to x); an empty set closes
// the child.  --mhit 1 only counts, 2 prunes.  The sets live in the working graph's index space and are
// compressed with P at a compaction.
int opt_mhit = 0, opt_mhcap = 32;
long long st_mhprune, st_mhsing, st_mhchild, st_mhsets, st_mhlive, st_mhpiv, st_mhpivwin;
static word *mh_inH; static int mh_inm;            // sets for the next expand() call
static word *mh_H; static int mh_m;                // sets of the node being branched

static void branch_loop(word *P, int *ord, int *col, int cnt, int csize, size_t wmark, size_t imark, int *orb, int dom)
{
  const word *H = mh_H; int m = mh_m;
  mh_H = 0; mh_m = 0;
  int *fin = opt_mhit ? ialloc(cnt) : 0, nf = 0;  // finished branching vertices of this node
  ptot[csize] = cnt; pdone[csize] = 0; pcol[csize] = col; pbase[csize] = best - csize;
  int live = 0;                                     // children that pass the bound now
  for (int i = cnt - 1; i >= 0 && csize + col[i] > best; --i) ++live;
  int est = est_push(live);
  if (est) {                                        // features for the learned estimate
    EstLevel &e = estk[nest - 1];
    for (int j = cnt - 1, p = 0; j >= cnt - live; --j, ++p) { e.x[p] = 0; e.b[p] = csize + col[j]; }
  }
  if (est && nest <= EFEAT) {
    EstLevel &e = estk[nest - 1];
    word *T = walloc(GW);
    bs_copy(T, P, GW);
    for (int j = cnt - 1, p = 0; j >= cnt - live; --j, ++p) {
      e.x[p] = bs_and_count(T, G + (size_t)ord[j] * GW, GW);
      e.b[p] = csize + col[j];
      BCLR(T, ord[j]);
    }
  }
  if (cnt > 0 && csize + col[cnt - 1] > best) ++st_branched;
  if (opt_mhit && live > 0) {                       // statistics: smallest pivot set {u} + P \ N(u)
    st_mhlive += live;
    int pc = bs_count(P, GW), piv = pc;
    for (int w = 0; w < GW; ++w)
      for (word x = P[w]; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        int s = 1 + pc - bs_and_count(P, G + (size_t)u * GW, GW);
        if (s < piv) piv = s;
      }
    st_mhpiv += piv;
    if (piv < live) ++st_mhpivwin;
  }
  word *NP = walloc(GW);
  int nre = 0;                                      // orbit recomputations at this node (--sym-re)
  for (int i = cnt - 1; i >= 0; --i) {
    if (csize + col[i] <= best) break;
    int v = ord[i];
    if (!BTST(P, v)) {                              // deleted by orbit pruning or dominance
      est_skip(est);
      ++pdone[csize];
      continue;
    }
    C[csize] = GMAP[v];
    bs_and(NP, P, G + (size_t)v * GW, GW);
    size_t wchild = wtop;
    if (opt_mhit) {
      const word *rv = G + (size_t)v * GW;
      int cap = m + nf < opt_mhcap ? m + nf : opt_mhcap;
      word *CH = walloc((size_t)(cap + 1) * GW);   // slot cap: scratch once cap sets are kept
      int cm = 0, dead = 0;
      for (int j = 0; j < m && !dead; ++j) {
        const word *Hj = H + (size_t)j * GW;
        if (BTST(Hj, v)) continue;                  // v hits it: satisfied below
        word *T = CH + (size_t)cm * GW;
        bs_and(T, Hj, NP, GW);
        if (bs_empty(T, GW)) dead = 1;
        else if (cm < cap) ++cm;
      }
      for (int j = nf - 1; j >= 0 && !dead; --j) {  // most recent first
        int x = fin[j];
        if (!BTST(rv, x)) continue;                 // x not adjacent to v: no constraint
        word *T = CH + (size_t)cm * GW;
        const word *rx = G + (size_t)x * GW;
        word any = 0;
        for (int w = 0; w < GW; ++w) { T[w] = NP[w] & ~rx[w]; any |= T[w]; }
        if (!any) dead = 1;
        else if (cm < cap) ++cm;
      }
      ++st_mhchild;
      if (dead) {
        ++st_mhprune;
        if (opt_mhit >= 2) {
          wtop = wchild;
          est_start(est); est_done(est);
          ++pdone[csize];
          BCLR(P, v);
          fin[nf++] = v;
          continue;
        }
      }
      for (int j = 0; j < cm; ++j)
        if (bs_count(CH + (size_t)j * GW, GW) == 1) { ++st_mhsing; break; }
      st_mhsets += cm;
      mh_inH = CH; mh_inm = dead ? 0 : cm;
    }
    est_start(est);
    expand(NP, csize + 1);
    wtop = wchild;
    if (stopflag) break;
    est_done(est);
    ++pdone[csize];
    BCLR(P, v);
    if (opt_mhit) fin[nf++] = v;
    if (orb)                                        // symmetry: v's orbit-mates are done too
      for (int w = 0; w < GW; ++w)
        for (word x = P[w]; x; x &= x - 1) {
          int u = (w << 6) + ctz64(x);
          if (orb[u] == orb[v]) { BCLR(P, u); ++st_symdel; if (nre) ++st_symdel2; }
        }
    // --sym-re R: recompute the orbits on what is left (Aut(G[P']) for the current P'); valid because a clique
    // meeting the removed vertices is already excluded, and one inside P' through sigma(v') maps to one
    // through the finished v' (report, Section sec:sym).  At most R times per node; stops at a trivial group.
    if (orb && nre < opt_symre && i > 0 && csize + col[i - 1] > best && sym_guard()) {
      int pcn = bs_count(P, GW);
      if (pcn < 2) nre = opt_symre;
      else {
        int no = sym_orbits(P, pcn, orb);
        ++nre; ++st_symre;
        if (no == pcn) nre = opt_symre;
      }
    }
    if (dom) dominance(P, v);
  }
  if (est) est_pop();
  wtop = wmark; itop = imark;
}

// Partite subtrees.  Idea from CliSAT's filtering at (kappa+1)-partite nodes (San Segundo,
// Furini, Alvarez, Pardalos, EJOR 2023) and from treating such nodes as a binary CSP with
// branching on one class (San Segundo, Furini, Leon 2022); this implementation is our own.
// At a node whose colouring has exactly kmin = best-|C|+1 classes, an improving clique takes
// exactly one vertex from every class, and the same holds for every improving clique in the
// whole subtree.  The classes become the domains of a CSP (one vertex per class, all chosen
// vertices pairwise adjacent) and the subtree is searched without recolouring:
//   * u is deleted when some other class has no neighbour of u (arc consistency);
//   * a class reduced to one vertex forces that vertex into the clique;
//   * an empty class, or best >= |C| + #classes, closes the node;
//   * optional failed-vertex test (--pfl N): for the vertices of the N smallest classes, restrict
//     the other classes to N(u) and force the resulting singletons; a conflict deletes u;
//   * branching on the smallest class.
// Deleted vertices stay deleted in the whole subtree (the classes are passed down).
long long st_partite, st_pnodes, st_pdel, st_pforced, st_pfail, st_pfltests, st_pfldel, st_punused;

// Adjacency used inside partite subtrees: the working graph G, or (with --pedge) a private copy
// of the rows of the subtree's vertices from which edges in no improving clique are deleted.
static const word *PA;
static int pedge_pending, proot_pending;
long long st_pedges, st_pepasses;

// Edge consistency for the one-vertex-per-class model (Szabo, Zavalnij, Mathematics 10:697,
// 2022, Props. 3 and 4; the k-partite edge colour index): edge uv (u in class a, v in class b)
// lies in no solution if N(u) & N(v) misses some third class (Prop. 3), or, with prop4, if two
// classes inside N(u) & N(v) have no edge between them (Prop. 4).  Such edges are deleted from
// the private adjacency A.  Returns the number of deleted edges.
static int edge_pass(const word *K, int k, word *A, int prop4)
{
  ++st_pepasses;
  int del = 0;
  word *cm = (word *)malloc(sizeof(word) * 3 * (size_t)GW), *X = cm + GW, *U = X + GW;
  for (int a = 0; a < k; ++a) {
    const word *ka = K + (size_t)a * GW;
    for (int w = 0; w < GW; ++w)
      for (word x = ka[w]; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        word *ru = A + (size_t)u * GW;
        for (int b = a + 1; b < k; ++b) {
          const word *kb = K + (size_t)b * GW;
          for (int w2 = 0; w2 < GW; ++w2)
            for (word y = ru[w2] & kb[w2]; y; y &= y - 1) {
              int v = (w2 << 6) + ctz64(y);
              word *rv = A + (size_t)v * GW;
              bs_and(cm, ru, rv, GW);
              int bad = 0;
              for (int c = 0; c < k && !bad; ++c)
                if (c != a && c != b && bs_and_empty(cm, K + (size_t)c * GW, GW)) bad = 1;
              for (int c = 0; c < k && !bad && prop4; ++c) {
                if (c == a || c == b) continue;
                bs_and(X, cm, K + (size_t)c * GW, GW);   // U = neighbours of X inside cm
                bs_zero(U, GW);
                for (int w3 = 0; w3 < GW; ++w3)
                  for (word z = X[w3]; z; z &= z - 1) {
                    const word *rz = A + (size_t)((w3 << 6) + ctz64(z)) * GW;
                    for (int i = 0; i < GW; ++i) U[i] |= rz[i] & cm[i];
                  }
                for (int d = c + 1; d < k && !bad; ++d)
                  if (d != a && d != b && bs_and_empty(U, K + (size_t)d * GW, GW)) bad = 1;
              }
              if (bad) { BCLR(ru, v); BCLR(rv, u); ++del; }
            }
        }
      }
  }
  free(cm);
  st_pedges += del;
  return del;
}

// Failed-vertex test for u (class cu) on the k classes K: 1 if no clique takes one vertex of
// every class and contains u.  Uses scratch space T (k*GW words).
static int pfail_test(int u, int cu, const word *K, int k, word *T)
{
  ++st_pfltests;
  const word *r = PA + (size_t)u * GW;
  int m = 0;
  for (int d = 0; d < k; ++d) {
    if (d == cu) continue;
    bs_and(T + (size_t)m * GW, K + (size_t)d * GW, r, GW);
    if (bs_empty(T + (size_t)m * GW, GW)) return 1;
    ++m;
  }
  for (int changed = 1; changed && m > 0; ) {      // force singletons until none is left
    changed = 0;
    for (int c = 0; c < m; ++c) {
      word *tc = T + (size_t)c * GW;
      int sz = bs_count(tc, GW);
      if (sz == 0) return 1;
      if (sz > 1) continue;
      int v = bs_first(tc, GW);
      const word *rv = PA + (size_t)v * GW;
      if (c != m - 1) bs_copy(tc, T + (size_t)(m - 1) * GW, GW);
      --m;
      for (int d = 0; d < m; ++d) {
        word *td = T + (size_t)d * GW;
        bs_and(td, td, rv, GW);
        if (bs_empty(td, GW)) return 1;
      }
      changed = 1;
      break;
    }
  }
  return 0;
}

// Class weights for --pwdeg (dom/wdeg branching, Boussemart, Hemery, Lecoutre, Sais, ECAI 2004):
// pw[id] counts the wipeouts of the class with identity id in the current partite subtree; id[c]
// follows class c through the compactions.
static int *pw;
// Restarts (root CSP finder): p_cutoff > 0 ends a run after that many partite nodes (stopflag 3);
// p_rand > 0 breaks ties in the class choice at random and perturbs the value order.
static long long p_cutoff;
static int p_rand;
static unsigned long long p_rs = 0x853C49E6748FEA9BULL;
// Luby sequence 1 1 2 1 1 2 4 1 1 2 ... (i >= 1)
static long long luby(long long i)
{
  int k = 1;
  while ((1LL << k) - 1 < i) ++k;
  return i == (1LL << k) - 1 ? 1LL << (k - 1) : luby(i - (1LL << (k - 1)) + 1);
}
static inline unsigned p_rnd() { p_rs ^= p_rs << 13; p_rs ^= p_rs >> 7; p_rs ^= p_rs << 17; return (unsigned)(p_rs >> 16); }

// Matching propagation (--ortho): further colourings (xp_n of them, labels xp_lab[p * N0 + original
// vertex id]: class families of the input graph, and in the root CSP its further colourings).  The vertices of a clique lie in distinct classes of the main partition (the
// k classes K) and in distinct classes of every further colouring p, so they form a matching of the
// bipartite multigraph main classes x classes of p (a vertex = an edge).  The clique sought has need
// more vertices (need = k without slack): a maximum matching below need fails the node (-1).  When
// the maximum is exactly need, a vertex in no maximum matching is deleted (Regin 1994: an unmatched
// edge must lie on an even alternating cycle, i.e. its ends in one strongly connected component of
// the matching-oriented graph, or on an even alternating path from a free vertex).  Returns the
// number deleted.
static int xp_n, *xp_lab;
long long st_mcalls, st_mfail, st_mdel;
static int *mt_adj, *mt_beg, *mt_idx, *mt_low, *mt_scc, *mt_stk, mt_sp, mt_cnt, mt_ncomp;
static void mt_tarjan(int v)
{
  mt_idx[v] = mt_low[v] = mt_cnt++; mt_stk[mt_sp++] = v; mt_scc[v] = -2;
  for (int i = mt_beg[v]; i < mt_beg[v + 1]; ++i) {
    int w = mt_adj[i];
    if (mt_idx[w] < 0) { mt_tarjan(w); if (mt_low[w] < mt_low[v]) mt_low[v] = mt_low[w]; }
    else if (mt_scc[w] == -2 && mt_idx[w] < mt_low[v]) mt_low[v] = mt_idx[w];
  }
  if (mt_low[v] == mt_idx[v]) {
    int w;
    do { w = mt_stk[--mt_sp]; mt_scc[w] = mt_ncomp; } while (w != v);
    ++mt_ncomp;
  }
}
static int *hk_eb, *hk_ed, *hk_vr, *hk_mL, *hk_mR, *hk_dist, *hk_it;
static int hk_dfs(int a)                            // Hopcroft-Karp augmenting path from a
{
  for (; hk_it[a] < hk_eb[a + 1]; ++hk_it[a]) {
    int e = hk_ed[hk_it[a]], b = hk_vr[e], a2 = hk_mR[b];
    if (a2 < 0 || (hk_dist[a2] == hk_dist[a] + 1 && hk_dfs(a2))) { hk_mL[a] = e; hk_mR[b] = a; return 1; }
  }
  hk_dist[a] = -1;
  return 0;
}
// match_core: the n vertices (original ids vo, main class vl in 0..k-1); deleted ones get dead[i] = 1
static int match_core(int n, const int *vo, const int *vl, int k, int need, char *dead)
{
  ++st_mcalls;
  int nv = n;
  int *vr = (int *)malloc(sizeof(int) * (size_t)(2 * nv + 6 * k + 8)), *mR = vr + nv;  // mR: right side has at most nv nodes
  int *mL = mR + nv, *dist = mL + k, *q = dist + k, *eb = q + k, *it = eb + k + 1;
  int *ed = (int *)malloc(sizeof(int) * (size_t)(nv + 1));
  int *rm = (int *)malloc(sizeof(int) * (size_t)(N0 + 1));
  int del = 0;
  for (int p = 0; p < xp_n && del >= 0; ++p) {
    const int *lab = xp_lab + (size_t)p * N0;
    int R = 0;
    for (int i = 0; i < n; ++i) rm[lab[vo[i]]] = -1;
    for (int i = 0; i < n; ++i) if (!dead[i]) { int &r = rm[lab[vo[i]]]; if (r < 0) r = R++; }
    if (R < need) { del = -1; break; }
    for (int c = 0; c <= k; ++c) eb[c] = 0;          // edges grouped by left class (CSR)
    for (int i = 0; i < n; ++i) if (!dead[i]) { vr[i] = rm[lab[vo[i]]]; ++eb[vl[i] + 1]; } else vr[i] = -1;
    for (int c = 0; c < k; ++c) eb[c + 1] += eb[c];
    for (int c = 0; c < k; ++c) it[c] = eb[c];
    for (int i = 0; i < n; ++i) if (vr[i] >= 0) ed[it[vl[i]]++] = i;
    for (int c = 0; c < k; ++c) mL[c] = -1;          // Hopcroft-Karp
    for (int b = 0; b < R; ++b) mR[b] = -1;
    int msz = 0;
    for (;;) {
      int qh = 0, qt = 0, found = 0;
      for (int c = 0; c < k; ++c) if (mL[c] < 0) { dist[c] = 0; q[qt++] = c; } else dist[c] = -1;
      while (qh < qt) {
        int a = q[qh++];
        for (int e = eb[a]; e < eb[a + 1]; ++e) {
          int b = vr[ed[e]], a2 = mR[b];
          if (a2 < 0) found = 1;
          else if (dist[a2] < 0) { dist[a2] = dist[a] + 1; q[qt++] = a2; }
        }
      }
      if (!found) break;
      for (int c = 0; c < k; ++c) it[c] = eb[c];
      hk_eb = eb; hk_ed = ed; hk_vr = vr; hk_mL = mL; hk_mR = mR; hk_dist = dist; hk_it = it;
      int aug = 0;
      for (int a0 = 0; a0 < k; ++a0) if (mL[a0] < 0 && hk_dfs(a0)) ++aug;
      if (!aug) break;
      msz += aug;
    }
    if (msz < need) { del = -1; break; }
    if (msz > need) continue;                        // one more than needed: every edge usable
    // oriented graph: matched a -> k+b, unmatched k+b -> a (nodes: k left, R right)
    int NN = k + R;
    int *beg = (int *)calloc((size_t)(NN + 1), sizeof(int)), *adj = (int *)malloc(sizeof(int) * (size_t)(eb[k] + 1));
    for (int a = 0; a < k; ++a)
      for (int e = eb[a]; e < eb[a + 1]; ++e) { int i = ed[e]; if (mL[a] == i) ++beg[a + 1]; else ++beg[k + vr[i] + 1]; }
    for (int x = 0; x < NN; ++x) beg[x + 1] += beg[x];
    int *pos = (int *)malloc(sizeof(int) * (size_t)(NN + 1));
    for (int x = 0; x < NN; ++x) pos[x] = beg[x];
    for (int a = 0; a < k; ++a)
      for (int e = eb[a]; e < eb[a + 1]; ++e) { int i = ed[e]; if (mL[a] == i) adj[pos[a]++] = k + vr[i]; else adj[pos[k + vr[i]]++] = a; }
    mt_beg = beg; mt_adj = adj;
    mt_idx = (int *)malloc(sizeof(int) * (size_t)(6 * NN + 4));
    mt_low = mt_idx + NN; mt_scc = mt_low + NN; mt_stk = mt_scc + NN;
    int *fwd = mt_stk + NN, *bwd = fwd + NN;         // reachable from a free right node / reaching a free left node
    for (int x = 0; x < NN; ++x) { mt_idx[x] = -1; fwd[x] = bwd[x] = 0; }
    mt_sp = mt_cnt = mt_ncomp = 0;
    for (int x = 0; x < NN; ++x) if (mt_idx[x] < 0) mt_tarjan(x);
    int *st = pos, sp = 0;                           // (pos reused as a stack)
    for (int b = 0; b < R; ++b) if (mR[b] < 0) { fwd[k + b] = 1; st[sp++] = k + b; }
    while (sp > 0) { int x = st[--sp]; for (int j = beg[x]; j < beg[x + 1]; ++j) if (!fwd[adj[j]]) { fwd[adj[j]] = 1; st[sp++] = adj[j]; } }
    // reaching a free left node: backward search over the reversed arcs
    int *rb = (int *)calloc((size_t)(NN + 1), sizeof(int)), *ra = (int *)malloc(sizeof(int) * (size_t)(eb[k] + 1));
    for (int x = 0; x < NN; ++x) for (int j = beg[x]; j < beg[x + 1]; ++j) ++rb[adj[j] + 1];
    for (int x = 0; x < NN; ++x) rb[x + 1] += rb[x];
    int *rp = (int *)malloc(sizeof(int) * (size_t)(NN + 1));
    for (int x = 0; x < NN; ++x) rp[x] = rb[x];
    for (int x = 0; x < NN; ++x) for (int j = beg[x]; j < beg[x + 1]; ++j) ra[rp[adj[j]]++] = x;
    for (int a = 0; a < k; ++a) if (mL[a] < 0) { bwd[a] = 1; st[sp++] = a; }
    while (sp > 0) { int x = st[--sp]; for (int j = rb[x]; j < rb[x + 1]; ++j) if (!bwd[ra[j]]) { bwd[ra[j]] = 1; st[sp++] = ra[j]; } }
    for (int a = 0; a < k; ++a)
      for (int e = eb[a]; e < eb[a + 1]; ++e) {
        int i = ed[e], b = k + vr[i];
        if (mL[a] == i || mt_scc[a] == mt_scc[b] || fwd[b] || bwd[a]) continue;
        dead[i] = 1; ++del;
      }
    free(mt_idx); free(pos); free(beg); free(adj); free(rb); free(ra); free(rp);
  }
  free(vr); free(ed); free(rm);
  if (del < 0) ++st_mfail; else st_mdel += del;
  return del;
}
static int match_prop(word *K, int k, int need)
{
  int nv = 0;
  for (int c = 0; c < k; ++c) nv += bs_count(K + (size_t)c * GW, GW);
  int *vu = (int *)malloc(sizeof(int) * (size_t)(3 * nv + 1)), *vl = vu + nv, *vo = vl + nv;
  char *dead = (char *)calloc((size_t)nv + 1, 1);
  int n = 0;
  for (int c = 0; c < k; ++c)
    for (int w = 0; w < GW; ++w)
      for (word x = K[(size_t)c * GW + w]; x; x &= x - 1) { vu[n] = (w << 6) + ctz64(x); vo[n] = GMAP[vu[n]]; vl[n++] = c; }
  int del = match_core(n, vo, vl, k, need, dead);
  if (del > 0) for (int i = 0; i < n; ++i) if (dead[i]) BCLR(K + (size_t)vl[i] * GW, vu[i]);
  free(vu); free(dead);
  return del;
}

static void partite(word *K, int *id, int k, int csize, int rdepth)
{
  tick(rdepth);
  ++st_pnodes;
  if (p_cutoff > 0 && st_pnodes > p_cutoff && !stopflag) stopflag = 3;
  if (stopflag) return;
  size_t wmark = wtop, imark = itop;
  int epend = pedge_pending;                        // edge pass only at the subtree root itself:
  pedge_pending = 0;                                // its deletions hold for the whole subtree
  int isroot = proot_pending; proot_pending = 0;
  // failed-vertex tests: --pflmode 0 to a fixpoint (each success retests every vertex), 1 one pass
  // per node, 2 one pass at the subtree root only
  int fl_left = opt_pflmode == 0 ? 1 << 30 : (opt_pflmode == 1 || isroot) ? 1 : 0;
  int s;                                            // slack: classes that may stay unused
  for (;;) {
    if (csize + k <= best) { wtop = wmark; itop = imark; return; }
    // a clique beating the incumbent: record it, but go on -- with slack, classes may remain that
    // extend it further (returning here lost the 27-clique of brock400_1 under --pslack 1)
    if (csize > best) { record(csize); if (stopflag) { wtop = wmark; itop = imark; return; } continue; }
    s = csize + k - best - 1;
    int again = 0;
    for (int c = 0; c < k; ++c) {
      word *kc = K + (size_t)c * GW;
      int sz = bs_count(kc, GW);
      if (sz == 0) {                                // empty class: fails without slack,
        if (s == 0) { ++st_pfail; ++pw[id[c]]; wtop = wmark; itop = imark; return; }
        if (c != k - 1) { bs_copy(kc, K + (size_t)(k - 1) * GW, GW); id[c] = id[k - 1]; }
        --k; again = 1; break;                      // otherwise it uses up one unit of slack
      }
      if (sz > 1 || s > 0) continue;
      int v = bs_first(kc, GW);                     // forced vertex (no slack)
      C[csize++] = GMAP[v]; ++st_pforced;
      if (csize > st_maxdepth) st_maxdepth = csize;
      if (c != k - 1) { bs_copy(kc, K + (size_t)(k - 1) * GW, GW); id[c] = id[k - 1]; }
      --k;
      const word *rv = PA + (size_t)v * GW;
      for (int d = 0; d < k; ++d) bs_and(K + (size_t)d * GW, K + (size_t)d * GW, rv, GW);
      again = 1;
      break;
    }
    if (again) continue;
    int changed = 0;                                // u needs a neighbour in all but s other classes
    for (int c = 0; c < k; ++c) {
      word *kc = K + (size_t)c * GW;
      for (int w = 0; w < GW; ++w)
        for (word x = kc[w]; x; x &= x - 1) {
          int u = (w << 6) + ctz64(x), z = 0;
          const word *r = PA + (size_t)u * GW;
          for (int d = 0; d < k; ++d)
            if (d != c && bs_and_empty(K + (size_t)d * GW, r, GW) && ++z > s) {
              kc[w] &= ~(1ULL << (u & 63)); ++st_pdel; changed = 1; break;
            }
        }
    }
    if (changed) continue;
    if (xp_n > 0 && k > 1) {                         // matching with the further colourings
      int md = match_prop(K, k, k - s);
      if (md < 0) { wtop = wmark; itop = imark; return; }
      if (md > 0) continue;
    }
    if (s > 0) { epend = 0; break; }                // the tests below assume every class is used
    if (epend && k > 2) {                           // once per partite subtree, at its root (a root
      epend = 0;                                    // with slack skips it: deletions made deeper would
      if (edge_pass(K, k, (word *)PA, opt_pedge >= 2)) continue;   // wrongly hold for siblings)
    }
    if (opt_pfl != 0 && k > 1 && fl_left > 0) {     // failed-vertex test on the smallest classes
      --fl_left;
      word *T = (word *)malloc(sizeof(word) * (size_t)k * GW);
      int *sz = (int *)malloc(sizeof(int) * 2 * (size_t)k), *idx = sz + k;
      for (int c = 0; c < k; ++c) { sz[c] = bs_count(K + (size_t)c * GW, GW); idx[c] = c; }
      for (int i = 1; i < k; ++i) {                 // insertion sort of class indices by size
        int t = idx[i], j = i;
        while (j > 0 && sz[idx[j - 1]] > sz[t]) { idx[j] = idx[j - 1]; --j; }
        idx[j] = t;
      }
      int lim = opt_pfl < 0 || opt_pfl > k ? k : opt_pfl;
      for (int i = 0; i < lim; ++i) {
        int c = idx[i];
        word *kc = K + (size_t)c * GW;
        for (int w = 0; w < GW; ++w)
          for (word x = kc[w]; x; x &= x - 1) {
            int u = (w << 6) + ctz64(x);
            if (pfail_test(u, c, K, k, T)) { kc[w] &= ~(1ULL << (u & 63)); ++st_pfldel; changed = 1; }
          }
      }
      free(T); free(sz);
      if (changed) continue;
    }
    break;
  }
  int bc = 0, bsz = 1 << 30, nties = 0;            // branch on the smallest class
  double bscore = 1e300;                            // --pwdeg: least size / (1 + wipeouts)
  for (int c = 0; c < k; ++c) {
    int sz = bs_count(K + (size_t)c * GW, GW);
    if (opt_pwdeg) {
      double sc = (double)sz / (1 + pw[id[c]]);
      if (sc < bscore) { bscore = sc; bsz = sz; bc = c; }
    } else if (sz < bsz) { bsz = sz; bc = c; nties = 1; }
    else if (p_rand && sz == bsz && p_rnd() % ++nties == 0) bc = c;   // restarts: random tie
  }
  // class rows are malloc'd: a partite subtree needs about k*k/2 rows along a path, far more
  // than the arena (sized for one row per level) holds when k is in the hundreds
  word *child = (word *)malloc(sizeof(word) * ((size_t)k * GW + 1));
  int *cid = (int *)malloc(sizeof(int) * (k + 1));
  word *kb = child + (size_t)(k - 1) * GW;
  bs_copy(kb, K + (size_t)bc * GW, GW);
  // the branching class's vertices; support = sum over the other classes of |K_d & N(v)| (the
  // estimate's feature; with --pval also the value order: most support first)
  int est = est_push(bsz + (s > 0));
  int feat = opt_pval || (est && nest <= EFEAT);
  int *vl = (int *)malloc(sizeof(int) * 2 * (size_t)(bsz + 1)), *vs = vl + bsz + 1, nv = 0;
  for (int w = 0; w < GW; ++w)
    for (word x = kb[w]; x; x &= x - 1) {
      int v = (w << 6) + ctz64(x), t = 0;
      if (feat) {
        const word *rv = PA + (size_t)v * GW;
        for (int d = 0; d < k; ++d) if (d != bc) t += bs_and_count(K + (size_t)d * GW, rv, GW);
      }
      vl[nv] = v; vs[nv++] = t;
    }
  if (p_rand && opt_pval)                           // restarts: support perturbed by up to 25 %
    for (int i = 0; i < nv; ++i) vs[i] += (int)((long long)vs[i] * (p_rnd() % 256) / 1024);
  if (opt_pval)
    for (int i = 1; i < nv; ++i) {                  // insertion sort, decreasing support
      int v = vl[i], t = vs[i], j = i;
      while (j > 0 && vs[j - 1] < t) { vl[j] = vl[j - 1]; vs[j] = vs[j - 1]; --j; }
      vl[j] = v; vs[j] = t;
    }
  if (est) {                                        // features for the learned estimate
    EstLevel &e = estk[nest - 1];
    int p = 0;
    for (int i = 0; i < nv; ++i) { e.x[p] = vs[i]; e.b[p++] = csize + k; }
    if (s > 0) {
      int t = 0;
      if (nest <= EFEAT) for (int d = 0; d < k; ++d) if (d != bc) t += bs_count(K + (size_t)d * GW, GW);
      e.x[p] = t; e.b[p] = csize + k - 1;
    }
  }
  for (int i = 0; i < nv && !stopflag && csize + k > best; ++i) {
    int v = vl[i];
    const word *rv = PA + (size_t)v * GW;
    int j = 0;
    for (int d = 0; d < k; ++d)
      if (d != bc) { bs_and(child + (size_t)j * GW, K + (size_t)d * GW, rv, GW); cid[j++] = id[d]; }
    C[csize] = GMAP[v];
    est_start(est);
    partite(child, cid, k - 1, csize + 1, rdepth);
    if (stopflag) break;
    est_done(est);
  }
  free(vl);
  if (s > 0 && !stopflag && csize + k - 1 > best) {  // with slack: the class may stay unused
    int j = 0;
    for (int d = 0; d < k; ++d)
      if (d != bc) { bs_copy(child + (size_t)j * GW, K + (size_t)d * GW, GW); cid[j++] = id[d]; }
    ++st_punused;
    partite(child, cid, k - 1, csize, rdepth);
  }
  if (est) est_pop();
  free(child); free(cid);
  wtop = wmark; itop = imark;
}

// ---------------- partite subtrees on a local layout (v27) ----------------
// The subtree's vertices are renumbered so that every class is a contiguous range of local
// indices; LA is their adjacency (lp_LW words per row).  A node is the domain D (the remaining
// vertices of the open classes, lp_LW words) and the list of the open classes, so a support test
// or a class size is a range operation of one or two words instead of a pass over full rows of
// the working graph (rand-2-40-16: 9.6 M failed-vertex tests of 10-word rows per class; vc-exact_033
// with 1685 classes: 0.1 s per node).  Same reasoning and branching as partite() (--pold).
int opt_pold = 0, opt_psparse_off = 0, opt_pstatic = 0, opt_ptry = 1000, opt_ppre = 2;   // v30: --ppre 2
long long st_ptry, st_ptryfail, st_ppre;
long long st_psparse;
static int lp_n, lp_LW;
static int *lp_cb, *lp_wb, *lp_we, *lp_l2g;        // class c: local lp_cb[c] .. lp_cb[c+1]-1
static word *lp_mb, *lp_me, *lp_LA;                 // masks of the range's first and last word
static char *lp_ol, *lp_nl;                         // classes that lost vertices (last, this sweep)
// Sparse-complement mode (lp_sparse; chosen per subtree when (LW + mean non-degree) * 2 < k): with
// thousands of classes and few non-neighbours per vertex (vc-exact, density 0.999) a support test of
// u against every class costs k range operations; instead u's non-neighbours in D are counted per
// class (lp_h): class d lacks a neighbour of u iff all its lp_dcnt[d] vertices are non-neighbours.
static int lp_sparse, lp_k0, *lp_cls, *lp_dcnt, *lp_h, *lp_tl, *lp_q;
static char *lp_done;

static inline int rg_count(const word *X, int c)
{
  int wb = lp_wb[c], we = lp_we[c];
  if (wb == we) return popc(X[wb] & lp_mb[c]);
  int r = popc(X[wb] & lp_mb[c]) + popc(X[we] & lp_me[c]);
  for (int w = wb + 1; w < we; ++w) r += popc(X[w]);
  return r;
}
static inline int rg_any2(const word *X, const word *Y, int c)   // X & Y meets class c
{
  int wb = lp_wb[c], we = lp_we[c];
  if (X[wb] & Y[wb] & lp_mb[c]) return 1;
  if (wb == we) return 0;
  for (int w = wb + 1; w < we; ++w) if (X[w] & Y[w]) return 1;
  return (X[we] & Y[we] & lp_me[c]) != 0;
}
static inline int rg_first(const word *X, int c)
{
  int wb = lp_wb[c], we = lp_we[c];
  word x = X[wb] & lp_mb[c];
  if (x) return (wb << 6) + ctz64(x);
  for (int w = wb + 1; w < we; ++w) if (X[w]) return (w << 6) + ctz64(X[w]);
  x = we > wb ? X[we] & lp_me[c] : 0;
  return x ? (we << 6) + ctz64(x) : -1;
}
static inline void rg_clear(word *X, int c)
{
  int wb = lp_wb[c], we = lp_we[c];
  X[wb] &= ~lp_mb[c];
  if (wb == we) return;
  for (int w = wb + 1; w < we; ++w) X[w] = 0;
  X[we] &= ~lp_me[c];
}
// the elements of X in class c: for (RG_FOR(X, c, w, x)) { int u = (w << 6) + ctz64(x); ... }
static inline word rg_word(const word *X, int c, int w)
{
  word x = X[w];
  if (w == lp_wb[c]) x &= lp_mb[c];
  if (w == lp_we[c] && w > lp_wb[c]) x &= lp_me[c];
  return x;
}
#define RG_FOR(X, c, w, x) int w = lp_wb[c]; w <= lp_we[c]; ++w) for (word x = rg_word(X, c, w); x; x &= x - 1

// failed-vertex test of u (class cu): restrict the open classes to N(u), force singletons
static int lp_fail(int u, int cu, const word *D, const int *act, int k, word *T, int *lst)
{
  ++st_pfltests;
  int LW = lp_LW, m = 0;
  bs_and(T, D, lp_LA + (size_t)u * LW, LW);
  for (int j = 0; j < k; ++j) if (act[j] != cu) lst[m++] = act[j];
  for (;;) {
    int f = -1;
    for (int j = 0; j < m; ++j) {
      int n = rg_count(T, lst[j]);
      if (n == 0) return 1;
      if (n == 1 && f < 0) f = j;
    }
    if (f < 0) return 0;
    int v = rg_first(T, lst[f]);
    lst[f] = lst[--m];
    bs_and(T, T, lp_LA + (size_t)v * LW, LW);
  }
}

// number of classes other than cu without a neighbour of u in D (sparse mode)
static int sp_unsupported(int u, int cu, const word *D)
{
  const word *r = lp_LA + (size_t)u * lp_LW;
  int nt = 0, z = 0;
  for (int w = 0; w < lp_LW; ++w)
    for (word x = D[w] & ~r[w]; x; x &= x - 1) {
      int d = lp_cls[(w << 6) + ctz64(x)];
      if (d != cu && lp_h[d]++ == 0) lp_tl[nt++] = d;
    }
  for (int i = 0; i < nt; ++i) { int d = lp_tl[i]; if (lp_h[d] == lp_dcnt[d]) ++z; lp_h[d] = 0; }
  return z;
}
// failed-vertex test of u in sparse mode: as lp_fail, with class sizes kept as counts
static int sp_fail(int u, int cu, const word *D, word *T)
{
  ++st_pfltests;
  const int LW = lp_LW;
  int nt = 0, nd = 0, fail = 0;
  const word *r = lp_LA + (size_t)u * LW;
  lp_done[cu] = 1; lp_q[nd++] = cu;                 // lp_q[0..nd-1]: done classes; queue from the end
  int qh = lp_k0 + 1, qt = qh;                      // queue in lp_q[qh..qt-1] (each class at most once
                                                    // per remaining-count transition to 1)
  for (int w = 0; w < LW; ++w) {
    word x = D[w] & ~r[w];
    T[w] = D[w] & r[w];
    for (; x; x &= x - 1) {
      int d = lp_cls[(w << 6) + ctz64(x)];
      if (d == cu) continue;
      if (lp_h[d]++ == 0) lp_tl[nt++] = d;
      int rem = lp_dcnt[d] - lp_h[d];
      if (rem == 0) { fail = 1; goto out; }
      if (rem == 1) lp_q[qt++] = d;
    }
  }
  while (qh < qt) {
    int d = lp_q[qh++];
    if (lp_done[d]) continue;
    int v = rg_first(T, d);
    if (v < 0) { fail = 1; goto out; }
    lp_done[d] = 1; lp_q[nd++] = d;
    const word *rv = lp_LA + (size_t)v * LW;
    for (int w = 0; w < LW; ++w) {
      word x = T[w] & ~rv[w];
      T[w] &= rv[w];
      for (; x; x &= x - 1) {
        int e = lp_cls[(w << 6) + ctz64(x)];
        if (lp_done[e]) continue;
        if (lp_h[e]++ == 0) lp_tl[nt++] = e;
        int rem = lp_dcnt[e] - lp_h[e];
        if (rem == 0) { fail = 1; goto out; }
        if (rem == 1) lp_q[qt++] = e;
      }
    }
  }
out:
  for (int i = 0; i < nt; ++i) lp_h[lp_tl[i]] = 0;
  for (int i = 0; i < nd; ++i) lp_done[lp_q[i]] = 0;
  return fail;
}

static int lp_match(word *D, const int *act, int k, int need)
{
  int nv = 0;
  for (int i = 0; i < k; ++i) nv += rg_count(D, act[i]);
  int *vh = (int *)malloc(sizeof(int) * (size_t)(3 * nv + 1)), *vl = vh + nv, *vo = vl + nv;
  char *dead = (char *)calloc((size_t)nv + 1, 1);
  int n = 0;
  for (int i = 0; i < k; ++i)
    for (RG_FOR(D, act[i], w, x)) { vh[n] = (w << 6) + ctz64(x); vo[n] = GMAP[lp_l2g[vh[n]]]; vl[n++] = i; }
  int del = match_core(n, vo, vl, k, need, dead);
  if (del > 0) for (int i = 0; i < n; ++i) if (dead[i]) BCLR(D, vh[i]);
  free(vh); free(dead);
  return del;
}

// Nogoods from restarts (--pnogood, N4; the CP technique of nogood recording from restarts, here
// unary only): in a restart run of the root CSP finder, a value whose subtree at the run's root is
// finished lies in no improving clique; later runs start without it.
// --pnogood 2 also records binary nogoods: a value refuted below exactly one positive decision v0 of
// the run deletes the edge v0-value from a private copy of the adjacency used by the later runs (an
// edge in no improving clique; fewer edges make the arc consistency of later runs stronger).
double opt_pgeom = 0;                              // --pgeom g: geometric restarts (0: Luby)
int opt_pcol = 0;                                   // --pcol P: new colouring every P restart runs
long long st_pcol;
int opt_pnogood = 1;                               // v33: on (unary)
long long st_pngood, st_pnedge;
static int pn_on, pn_n, *pn_dead, pn_pos, pn_neg, pn_v0;
static word *pn_A;

static void lpart(word *D, int *act, int k, int csize, int rdepth)
{
  tick(rdepth);
  ++st_pnodes;
  if (p_cutoff > 0 && st_pnodes > p_cutoff && !stopflag) stopflag = 3;
  if (stopflag) return;
  const int LW = lp_LW;
  int isroot = proot_pending; proot_pending = 0;
  int fl_left = opt_pflmode == 0 ? 1 << 30 : (opt_pflmode == 1 || isroot) ? 1 : 0;
  int s, acdone = 0;                                // acdone: D is arc consistent
  for (;;) {
    if (csize + k <= best) return;
    if (csize > best) { record(csize); if (stopflag) return; acdone = 0; continue; }
    s = csize + k - best - 1;
    int again = 0;
    for (int i = 0; i < k; ++i) {
      int c = act[i], sz = rg_count(D, c);
      lp_dcnt[c] = sz;
      if (sz == 0) {                                // empty class: fails without slack,
        if (s == 0) { ++st_pfail; ++pw[c]; return; }
        act[i] = act[--k]; again = 1; break;        // otherwise it uses up one unit of slack
      }
      if (sz > 1 || s > 0) continue;
      int v = rg_first(D, c);                       // forced vertex (no slack)
      C[csize++] = GMAP[lp_l2g[v]]; ++st_pforced;
      if (csize > st_maxdepth) st_maxdepth = csize;
      act[i] = act[--k];
      bs_and(D, D, lp_LA + (size_t)v * LW, LW);     // (removes v: classes are independent sets)
      again = 1;
      break;
    }
    if (again) { acdone = 0; continue; }
    int changed = 0;                                // u needs a neighbour in all but s other classes
    if (lp_sparse && !acdone) {                     // sparse mode: full sweeps of cheap tests
      for (int del = 1; del; ) {
        del = 0;
        for (int i = 0; i < k; ++i) {
          int c = act[i];
          for (RG_FOR(D, c, w, x)) {
            int u = (w << 6) + ctz64(x);
            if (sp_unsupported(u, c, D) > s) {
              D[w] &= ~(1ULL << (u & 63)); ++st_pdel; --lp_dcnt[c]; del = changed = 1;
            }
          }
          if (lp_dcnt[c] <= (s == 0)) { del = 0; break; }   // emptied or forced: class checks first
        }
      }
      if (!changed) acdone = 1;
    }
    for (int full = 1; !acdone && !lp_sparse; full = 0) {   // without slack, sweeps after the first test
      int del = 0;                                  // only the classes that lost vertices (lp_ol)
      for (int i = 0; i < k; ++i) lp_nl[act[i]] = 0;
      for (int i = 0; i < k; ++i) {
        int c = act[i];
        for (RG_FOR(D, c, w, x)) {
          int u = (w << 6) + ctz64(x), z = 0;
          const word *r = lp_LA + (size_t)u * LW;
          for (int j = 0; j < k; ++j) {
            if (j == i || (!full && !lp_ol[act[j]])) continue;
            if (!rg_any2(D, r, act[j]) && ++z > s) {
              D[w] &= ~(1ULL << (u & 63)); ++st_pdel; lp_nl[c] = 1; del = changed = 1; break;
            }
          }
        }
      }
      if (!del) { acdone = 1; break; }
      if (s > 0) break;
      int emp = 0;                                  // an emptied class: back to the class checks
      for (int i = 0; i < k && !emp; ++i) if (lp_nl[act[i]] && rg_count(D, act[i]) <= 1) emp = 1;
      if (emp) break;
      char *t = lp_ol; lp_ol = lp_nl; lp_nl = t;
    }
    if (changed) { if (!acdone || lp_sparse) { acdone = 0; continue; } changed = 0; }
    if (xp_n > 0 && k > 1) {                         // matching with the further colourings
      int md = lp_match(D, act, k, k - s);
      if (md < 0) return;
      if (md > 0) { acdone = 0; continue; }
    }
    if (s > 0) break;                               // the tests below assume every class is used
    if (opt_pfl != 0 && k > 1 && fl_left > 0) {     // failed-vertex test on the smallest classes
      --fl_left;
      word *T = (word *)malloc(sizeof(word) * (size_t)LW);
      int *sz = (int *)malloc(sizeof(int) * 3 * (size_t)k), *idx = sz + k, *lst = idx + k;
      for (int i = 0; i < k; ++i) { sz[i] = rg_count(D, act[i]); idx[i] = i; }
      for (int i = 1; i < k; ++i) {                 // insertion sort of class indices by size
        int t = idx[i], j = i;
        while (j > 0 && sz[idx[j - 1]] > sz[t]) { idx[j] = idx[j - 1]; --j; }
        idx[j] = t;
      }
      int lim = opt_pfl < 0 || opt_pfl > k ? k : opt_pfl;
      for (int i = 0; i < lim; ++i) {
        int c = act[idx[i]];
        for (RG_FOR(D, c, w, x)) {
          int u = (w << 6) + ctz64(x);
          if (lp_sparse ? sp_fail(u, c, D, T) : lp_fail(u, c, D, act, k, T, lst)) {
            D[w] &= ~(1ULL << (u & 63)); ++st_pfldel; --lp_dcnt[c]; changed = 1;
            if (lp_dcnt[c] <= 1) goto fvend;          // emptied or forced: class checks first
          }
        }
      }
    fvend:
      free(T); free(sz);
      if (changed) { acdone = 0; continue; }
    }
    break;
  }
  int bi = 0, bsz = 1 << 30, nties = 0;            // branch on the smallest class
  double bscore = 1e300;                            // --pwdeg: least size / (1 + wipeouts)
  for (int i = 0; i < k; ++i) {
    int sz = rg_count(D, act[i]);
    if (opt_pwdeg) {
      double sc = (double)sz / (1 + pw[act[i]]);
      if (sc < bscore) { bscore = sc; bsz = sz; bi = i; }
    } else if (sz < bsz) { bsz = sz; bi = i; nties = 1; }
    else if (p_rand && sz == bsz && p_rnd() % ++nties == 0) bi = i;   // restarts: random tie
    else if (opt_pstatic == 2 && !p_rand && sz == bsz && act[i] > act[bi]) bi = i;   // tie: highest index
  }
  if (opt_pstatic == 1) {                                // --pstatic: static order, highest class index first
    bi = 0;
    for (int i = 1; i < k; ++i) if (act[i] > act[bi]) bi = i;
    bsz = rg_count(D, act[bi]);
  }
  int bc = act[bi];
  word *ND = (word *)malloc(sizeof(word) * (size_t)LW);
  int *cact = (int *)malloc(sizeof(int) * 2 * (size_t)(k + 1)), *cbuf = cact + k + 1;
  for (int i = 0, j = 0; i < k; ++i) if (i != bi) cact[j++] = act[i];
  int est = est_push(bsz + (s > 0));
  int feat = opt_pval || (est && nest <= EFEAT);
  int *vl = (int *)malloc(sizeof(int) * 2 * (size_t)(bsz + 1)), *vs = vl + bsz + 1, nv = 0;
  for (RG_FOR(D, bc, w, x)) {
    int v = (w << 6) + ctz64(x);
    vl[nv] = v; vs[nv++] = feat ? bs_and_count(D, lp_LA + (size_t)v * LW, LW) : 0;
  }
  if (p_rand && opt_pval)                           // restarts: support perturbed by up to 25 %
    for (int i = 0; i < nv; ++i) vs[i] += (int)((long long)vs[i] * (p_rnd() % 256) / 1024);
  if (opt_pval)
    for (int i = 1; i < nv; ++i) {                  // insertion sort, decreasing support
      int v = vl[i], t = vs[i], j = i;
      while (j > 0 && vs[j - 1] < t) { vl[j] = vl[j - 1]; vs[j] = vs[j - 1]; --j; }
      vl[j] = v; vs[j] = t;
    }
  if (est) {                                        // features for the learned estimate
    EstLevel &e = estk[nest - 1];
    int p = 0;
    for (int i = 0; i < nv; ++i) { e.x[p] = vs[i]; e.b[p++] = csize + k; }
    if (s > 0) {
      int t = 0;
      if (nest <= EFEAT) for (int i = 0; i < k; ++i) if (i != bi) t += rg_count(D, act[i]);
      e.x[p] = t; e.b[p] = csize + k - 1;
    }
  }
  for (int i = 0; i < nv && !stopflag && csize + k > best; ++i) {
    int v = vl[i];
    bs_and(ND, D, lp_LA + (size_t)v * LW, LW);
    memcpy(cbuf, cact, sizeof(int) * (size_t)(k - 1));
    C[csize] = GMAP[lp_l2g[v]];
    est_start(est);
    int pv0 = pn_v0;
    if (pn_pos++ == 0) pn_v0 = lp_l2g[v];
    lpart(ND, cbuf, k - 1, csize + 1, rdepth);
    --pn_pos; pn_v0 = pv0;
    if (stopflag) break;
    est_done(est);
    if (pn_on && pn_neg == 0) {                     // --pnogood: refuted below positive decisions only
      if (pn_pos == 0) pn_dead[pn_n++] = lp_l2g[v]; // run root: v lies in no improving clique
      else if (pn_pos == 1 && pn_A) {               // one decision v0 above: no improving clique has both
        int a = pn_v0, b = lp_l2g[v];
        if (BTST(pn_A + (size_t)a * GW, b)) { BCLR(pn_A + (size_t)a * GW, b); BCLR(pn_A + (size_t)b * GW, a); ++st_pnedge; }
      }
    }
  }
  free(vl);
  if (s > 0 && !stopflag && csize + k - 1 > best) {  // with slack: the class may stay unused
    bs_copy(ND, D, LW);
    rg_clear(ND, bc);
    memcpy(cbuf, cact, sizeof(int) * (size_t)(k - 1));
    ++st_punused;
    ++pn_neg;                                       // below an unused class: refutations are conditional
    lpart(ND, cbuf, k - 1, csize, rdepth);
    --pn_neg;
  }
  if (est) est_pop();
  free(ND); free(cact);
}

// A partite subtree on the k classes K (rows over the working graph, adjacency PA): the old
// engine with --pold or --pedge (edge consistency works on the rows), else the local layout.
static void partite_run(word *K, int *id, int k, int csize, int rdepth)
{
  if (opt_pold || opt_pedge > 0) { partite(K, id, k, csize, rdepth); return; }
  if (opt_ppre && csize > 0) {
    // (not at the root: the root CSP / finder pays a sweep over the whole graph per call for nothing;
    // qcp-25-264-11 94 -> 120 s)
    // one arc-consistency sweep on the working-graph rows before the layout is built: most subtrees
    // of some instances fail right here (rand-2-40-180: 192 427 of 192 430 by an emptied class), and
    // building the local matrix cost 92 % of the time (gdb samples); the survivors are fewer vertices
    // (to the fixpoint, opt_ppre == 2: the local matrix is then built only for the consistent rest)
    int s = csize + k - best - 1;
    if (s < 0) return;
    for (int changed = 1; changed; ) {
      changed = 0;
      int nempty = 0;
      for (int c = 0; c < k; ++c) {
        word *kc = K + (size_t)c * GW;
        for (int w = 0; w < GW; ++w)
          for (word x = kc[w]; x; x &= x - 1) {
            int u = (w << 6) + ctz64(x), z = 0;
            const word *r = PA + (size_t)u * GW;
            for (int d = 0; d < k; ++d)
              if (d != c && bs_and_empty(K + (size_t)d * GW, r, GW) && ++z > s) {
                kc[w] &= ~(1ULL << (u & 63)); ++st_pdel; changed = opt_ppre == 2; break;
              }
          }
        if (bs_empty(kc, GW) && ++nempty > s) {
          ++st_pnodes; ++st_pfail; ++pw[id[c]]; ++st_ppre; proot_pending = 0; return;
        }
      }
    }
  }
  int n = 0;
  for (int c = 0; c < k; ++c) n += bs_count(K + (size_t)c * GW, GW);
  int LW = WORDS(n) > 0 ? WORDS(n) : 1;
  lp_n = n; lp_LW = LW;
  lp_cb = (int *)malloc(sizeof(int) * (3 * (size_t)k + 1 + (size_t)n + 1));
  lp_wb = lp_cb + k + 1; lp_we = lp_wb + k; lp_l2g = lp_we + k;
  lp_mb = (word *)malloc(sizeof(word) * 2 * (size_t)(k + 1)); lp_me = lp_mb + k + 1;
  lp_LA = (word *)calloc((size_t)n * LW + 1, sizeof(word));
  int *g2l = (int *)malloc(sizeof(int) * (size_t)GN);
  lp_cls = (int *)malloc(sizeof(int) * (size_t)(n + 1));
  lp_dcnt = (int *)malloc(sizeof(int) * 4 * (size_t)(k + 1)); lp_h = lp_dcnt + k + 1; lp_tl = lp_h + k + 1;
  lp_q = (int *)malloc(sizeof(int) * (size_t)(2 * k + 4)); lp_k0 = k;
  lp_done = (char *)calloc((size_t)k + 1, 1);
  for (int c = 0; c <= k; ++c) lp_h[c] = 0;
  word *U = (word *)calloc((size_t)GW, sizeof(word));
  int i = 0;
  for (int c = 0; c < k; ++c) {
    lp_cb[c] = i;
    for (int w = 0; w < GW; ++w)
      for (word x = K[(size_t)c * GW + w]; x; x &= x - 1) {
        int g = (w << 6) + ctz64(x);
        lp_l2g[i] = g; lp_cls[i] = c; g2l[g] = i++; U[w] |= x & (0 - x);
      }
    int b = lp_cb[c], e = i;
    if (e == b) { lp_wb[c] = lp_we[c] = 0; lp_mb[c] = lp_me[c] = 0; continue; }
    lp_wb[c] = b >> 6; lp_we[c] = (e - 1) >> 6;
    lp_mb[c] = ~0ULL << (b & 63); lp_me[c] = ~0ULL >> (63 - ((e - 1) & 63));
    if (lp_wb[c] == lp_we[c]) lp_mb[c] &= lp_me[c];
  }
  lp_cb[k] = i;
  for (int u = 0; u < n; ++u) {
    const word *r = PA + (size_t)lp_l2g[u] * GW;
    word *ru = lp_LA + (size_t)u * LW;
    for (int w = 0; w < GW; ++w)
      for (word x = r[w] & U[w]; x; x &= x - 1) { int v = g2l[(w << 6) + ctz64(x)]; BSET(ru, v); }
  }
  free(g2l); free(U);
  long long nond = 0;                               // non-neighbours in other classes, summed
  for (int u = 0; u < n; ++u) {
    int c = lp_cls[u];
    nond += (n - (lp_cb[c + 1] - lp_cb[c])) - bs_count(lp_LA + (size_t)u * LW, LW);
  }
  lp_sparse = n > 0 && 2 * (LW + (double)nond / n) < k && !opt_psparse_off;
  if (lp_sparse) ++st_psparse;
  lp_ol = (char *)malloc(2 * (size_t)(k + 1)); lp_nl = lp_ol + k + 1;
  char *lpbuf = lp_ol;
  word *D = (word *)calloc((size_t)LW, sizeof(word));
  for (int u = 0; u < n; ++u) BSET(D, u);
  int *act = (int *)malloc(sizeof(int) * (size_t)(k + 1));
  for (int c = 0; c < k; ++c) act[c] = id[c];       // callers pass id[c] = c (class identity)
  if (opt_ptry > 0 && csize == 0 && !opt_pstatic && p_cutoff == 0 && !stopflag) {
    // subtree at the root: first the static class order (highest index first) for opt_ptry nodes
    // (aim-100-1-6-unsat-4: 322 nodes static, smallest-class-first not within 600 s), then the
    // standard order from the saved root state (the trial may have forced vertices in place)
    word *D0 = (word *)malloc(sizeof(word) * (size_t)LW);
    int *act0 = (int *)malloc(sizeof(int) * (size_t)(k + 1));
    bs_copy(D0, D, LW); memcpy(act0, act, sizeof(int) * (size_t)k);
    int pr = proot_pending;
    opt_pstatic = 1; p_cutoff = st_pnodes + opt_ptry;
    lpart(D, act, k, csize, rdepth);
    opt_pstatic = 0; p_cutoff = 0;
    ++st_ptry;
    if (stopflag == 3) {
      stopflag = 0; ++st_ptryfail;
      bs_copy(D, D0, LW); memcpy(act, act0, sizeof(int) * (size_t)k);
      proot_pending = pr;
      lpart(D, act, k, csize, rdepth);
    }
    free(D0); free(act0);
  } else
    lpart(D, act, k, csize, rdepth);
  free(act); free(D); free(lpbuf);
  free(lp_cls); free(lp_dcnt); free(lp_q); free(lp_done);
  free(lp_LA); free(lp_mb); free(lp_cb);
}

// Start a partite subtree: classes = the nl low colour classes (cls) and the branching vertices
// ord[0..cnt-1] grouped by colour into nbcl classes.
static void enter_partite(int nl, const int *ord, const int *col, int cnt, int nbcl, int csize)
{
  ++st_partite;
  int kk = nl + nbcl;
  word *K = (word *)malloc(sizeof(word) * (size_t)kk * GW);
  for (int c = 0; c < nl; ++c) bs_copy(K + (size_t)c * GW, cls + (size_t)c * GW, GW);
  for (int c = nl; c < kk; ++c) bs_zero(K + (size_t)c * GW, GW);
  for (int i = 0, c = nl - 1; i < cnt; ++i) {
    if (i == 0 || col[i] != col[i - 1]) ++c;
    BSET(K + (size_t)c * GW, ord[i]);
  }
  word *Acopy = 0;
  PA = G; pedge_pending = 0; proot_pending = 1;
  if (opt_pedge > 0) {                              // private adjacency of the subtree's vertices
    Acopy = (word *)malloc(sizeof(word) * (size_t)GN * GW);
    word *Ku = (word *)malloc(sizeof(word) * GW);
    bs_zero(Ku, GW);
    for (int c = 0; c < kk; ++c)
      for (int w = 0; w < GW; ++w) Ku[w] |= K[(size_t)c * GW + w];
    for (int w = 0; w < GW; ++w)
      for (word x = Ku[w]; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        bs_and(Acopy + (size_t)u * GW, G + (size_t)u * GW, Ku, GW);
      }
    free(Ku);
    PA = Acopy; pedge_pending = 1;
  }
  int *id = (int *)malloc(sizeof(int) * (kk + 1));
  for (int c = 0; c < kk; ++c) { id[c] = c; pw[c] = 0; }
  if (opt_pmatch && fam_n > 0) { xp_n = fam_n; xp_lab = fam_lab; }   // --pmatch: families inside the tree
  partite_run(K, id, kk, csize, csize);
  xp_n = 0; xp_lab = 0;
  free(id);
  free(Acopy); PA = G;
  free(K);
}

FILE *dump_fp; long long dump_ctr; int opt_dumpevery = 1000;
int opt_altcol = 0, altcol_on = 1;
long long st_alttry, st_altok;
// Greedy colouring of P in descending order of the degree within P; returns the number of classes, or
// limit as soon as limit classes do not suffice.
static int altcol_count(const word *P, int pc, int limit)
{
  size_t wm = wtop, im = itop;
  int *vs = ialloc(pc), *dg = ialloc(pc), *cntd = ialloc(pc + 1), *ord = ialloc(pc);
  int n = 0;
  for (int w = 0; w < GW; ++w)
    for (word x = P[w]; x; x &= x - 1) { int v = (w << 6) + ctz64(x); vs[n] = v; dg[n++] = bs_and_count(P, G + (size_t)v * GW, GW); }
  for (int d = 0; d <= pc; ++d) cntd[d] = 0;
  for (int i = 0; i < n; ++i) ++cntd[dg[i]];
  for (int d = pc - 1, acc = 0; d >= 0; --d) { int c = cntd[d]; cntd[d] = acc; acc += c; }   // descending
  for (int i = 0; i < n; ++i) ord[cntd[dg[i]]++] = vs[i];
  word *cl = walloc((size_t)limit * GW);
  int k = 0;
  for (int i = 0; i < n; ++i) {
    const word *r = G + (size_t)ord[i] * GW;
    int c = 0;
    while (c < k && !bs_and_empty(cl + (size_t)c * GW, r, GW)) ++c;
    if (c == k) { if (k == limit) break; bs_zero(cl + (size_t)k * GW, GW); ++k; }
    BSET(cl + (size_t)c * GW, ord[i]);
    if (i == n - 1) { wtop = wm; itop = im; return k; }
  }
  wtop = wm; itop = im;
  return n == 0 ? 0 : limit;
}
// Analysis (N5, --iso-stat LO HI): canonical-form hashes of G[P] at nodes of depth LO..HI, counted in
// an open-addressing table; a repeated hash = an isomorphic subproblem seen before (potential memo hit).
int opt_isolo = -1, opt_isohi = -1;
long long st_isocalls, st_isorep;
double st_isotime;
static unsigned long long *iso_tab; static int iso_cap = 1 << 22;
static void iso_stat(const word *P, int pc)
{
  if (!iso_tab) iso_tab = (unsigned long long *)calloc(iso_cap, sizeof *iso_tab);
  double t = now(), ss = st_symtime;              // not counted as orbit time (--sym-cap)
  unsigned long long h = sym_canon_hash(P, pc) | 1;
  st_symtime = ss;
  st_isotime += now() - t;
  ++st_isocalls;
  for (unsigned i = (unsigned)(h >> 40) & (iso_cap - 1);; i = (i + 1) & (iso_cap - 1)) {
    if (iso_tab[i] == h) { ++st_isorep; return; }
    if (!iso_tab[i]) { iso_tab[i] = h; return; }
  }
}

static void branch(word *P, int pc, int csize)
{
  if (csize >= opt_isolo && csize <= opt_isohi && st_isocalls < (iso_cap >> 1)) iso_stat(P, pc);
  int heavy = opt_gate >= 0 && predict_size(csize, pc) >= opt_gate;
  if (heavy) ++st_heavy;
  if ((csize >= 1 && csize <= opt_fdepth) || (heavy && opt_hfilter && csize >= 1)) {
    // node filtering: u needs best-csize further clique vertices inside N(u) & P
    int need = best - csize, changed = 1;
    word *S = cZ;
    while (changed && need >= 1) {
      changed = 0;
      for (int w = 0; w < GW; ++w)
        for (word x = P[w]; x; x &= x - 1) {
          int u = (w << 6) + ctz64(x);
          bs_and(S, P, G + (size_t)u * GW, GW);
          if (bs_count(S, GW) < need || colour_count(S, need) < need) {
            BCLR(P, u); --pc; changed = 1; ++st_filtered;
          }
        }
      if (csize + pc <= best) return;
    }
  }
  size_t wmark = wtop, imark = itop;
  int *ord = ialloc(pc), *col = ialloc(pc);
  int kmin = best - csize + 1;
  if (kmin < 1) kmin = 1;
  int hig = heavy && !opt_hsel ? opt_hig : -1;     // with --heavy-select: standard unless selected
  if (heavy && opt_hsel && gcnt[csize + 1] >= 20) {
    // choose the colouring with the least predicted work, then recompute it for real
    double bc = 1e300; int bv = 0;
    for (int v = 0; v < 4; ++v) {
      int c = run_candidate(v, P, pc, kmin, ord, col);
      double w = predicted_work(P, ord, col, c, csize);
      if (w < bc) { bc = w; bv = v; }
    }
    ++st_sel[bv];
    int cnt = run_candidate(bv, P, pc, kmin, ord, col);
    branch_loop(P, ord, col, cnt, csize, wmark, imark, node_orbits(P, pc, csize, heavy), opt_dom == 1 || (opt_dom == 2 && (csize <= EDEPTH || heavy)));
    return;
  }
  int zg = heavy && opt_hzgap >= 0 ? opt_hzgap : opt_zgap;
  int cnt = hig >= 0 ? colour_heavy(P, pc, kmin, ord, col, hig) : colour_sort(P, pc, kmin, ord, col);
  for (int it = 0; zg >= 0 && cnt > 0 && ncls - kmin <= zg && it < 16; ++it) {
    int d = zfilter(P, kmin, ord, col, cnt);
    if (!d) break;
    st_zdel += d;
    pc -= d;
    if (csize + pc <= best) { wtop = wmark; itop = imark; return; }
    cnt = hig >= 0 ? colour_heavy(P, pc, kmin, ord, col, hig) : colour_sort(P, pc, kmin, ord, col);
  }
  int nbcl = 0;                                     // number of distinct branching classes
  for (int i = 0; i < cnt; ++i) if (i == 0 || col[i] != col[i - 1]) ++nbcl;
  if (opt_partite == 1 && cnt > 0 && kmin >= 2 && nlow == kmin - 1 && nbcl <= 1 + opt_pslack) {
    // the low classes and nbcl (independent) branching classes, at most kmin + slack classes in
    // all -> partite subtree (one vertex from every class; with slack some classes stay unused)
    enter_partite(kmin - 1, ord, col, cnt, nbcl, csize);
    wtop = wmark; itop = imark;
    return;
  }
  if (opt_sat && cnt > 0 && kmin > 1) {
    int fl_save = opt_fl;
    if (heavy && opt_hfl >= 0) opt_fl = opt_hfl;
    cnt = sat_filter(kmin, ord, col, cnt);
    opt_fl = fl_save;
  }
  if (opt_partite == 2 && cnt > 0 && kmin >= 2 && nlow == kmin - 1 && nbcl == 1) {
    // MaxSAT step first: absorbed vertices lie in no improving clique without a non-absorbed
    // branching vertex; the branching vertices form one class, so an improving clique takes exactly
    // one of them and it is non-absorbed: the class keeps only the remaining (non-absorbed) ones
    enter_partite(kmin - 1, ord, col, cnt, 1, csize);
    wtop = wmark; itop = imark;
    return;
  }
  if (opt_altcol && cnt > 0 && kmin >= 2 && altcol_on) {
    // --altcol: a second colouring, greedy in descending degree order within P; fewer than kmin colours
    // close the node (the branching itself is unchanged).  With --altcol 1 it is switched off for the
    // run when it closes fewer than 5 % of the first 2000 tried nodes.
    ++st_alttry;
    if (altcol_count(P, pc, kmin) < kmin) { ++st_altok; wtop = wmark; itop = imark; return; }
    if (opt_altcol == 1 && st_alttry == 2000 && st_altok < 100) altcol_on = 0;
  }
  long long dump_id = -1, dump_n0 = nodes;
  if (dump_fp && cnt > 0 && ++dump_ctr % opt_dumpevery == 0) {
    // analysis (--dump-nodes): a branching node = one that colouring + MaxSAT did not close;
    // a line "S id subtree-size" follows when its subtree is finished
    dump_id = dump_ctr;
    fprintf(dump_fp, "N %d %d %d %d %lld C", kmin, ncls, cnt, pc, dump_id);
    for (int i = 0; i < csize; ++i) fprintf(dump_fp, " %d", C[i]);
    fprintf(dump_fp, " P");
    for (int w = 0; w < GW; ++w)
      for (word x = P[w]; x; x &= x - 1) fprintf(dump_fp, " %d", GMAP[(w << 6) + ctz64(x)]);
    fprintf(dump_fp, "\n");
  }
  branch_loop(P, ord, col, cnt, csize, wmark, imark, node_orbits(P, pc, csize, heavy), opt_dom == 1 || (opt_dom == 2 && (csize <= EDEPTH || heavy)));
  if (dump_id >= 0 && !stopflag) fprintf(dump_fp, "S %lld %lld\n", dump_id, nodes - dump_n0);
}

// Count a node and check the clock every chkmask+1 nodes; the interval adapts so that checks
// are 1-10 ms apart (slow nodes on huge graphs: up to every node; fast nodes: every 256).
// depth is the depth the progress estimate may use (its levels < depth must be valid).
static void tick(int depth)
{
  ++nodes;
  // starts at every node and grows by doubling: with slow nodes (partite nodes over thousands of
  // classes take seconds) a start at 255 checked the clock only minutes after the deadline
  static long long chkmask = 0;
  static double lastchk = 0;
  if ((nodes & chkmask) == 0) {
    double t = now();
    if (t - lastchk > 0.01) chkmask = 0;
    else if (t - lastchk < 0.001 && chkmask < 255) chkmask = 2 * chkmask + 1;
    lastchk = t;
    if (rf_mode && tdeadline > 0 && t > tdeadline && !(tglobal > 0 && t >= tglobal)) {
      last_share = opt_rootseq == 2 ? explored(depth, 1.0) : (double)(nodes - nodes0) / est_tree();
      RaceMsg m;
      m.type = 0; m.used = t - tsearch0; m.share = last_share; m.nodes = nodes - nodes0;
      m.pred = last_share > 1e-12 ? race_scale * m.used / last_share : 1e30;
      // a running probe cannot have explored everything: such an estimate (slow nodes, short slice;
      // vc-exact_033: '100 %' after one node) carries no information
      if (last_share >= 0.999) m.pred = 1e30;
      fflush(stdout);
      if (write(rf_wfd, &m, sizeof m) != (ssize_t)sizeof m) _exit(3);
      raise(SIGSTOP);
      double nd;
      if (read(rf_rfd, &nd, sizeof nd) != (ssize_t)sizeof nd) _exit(3);
      double tr = now();                            // the pause does not count as this probe's time
      tsearch0 += tr - t; nextrep += tr - t; lastchk = tr;
      tdeadline = nd;
    } else if (tdeadline > 0 && t > tdeadline) {
      last_share = opt_rootseq == 2 ? explored(depth, 1.0) : (double)(nodes - nodes0) / est_tree();
      double pred = last_share > 1e-12 ? race_scale * (t - tsearch0) / last_share : 1e30;
      // racing: the running probe wins -> go on.  Any probe whose predicted remaining time is
      // within soft_budget (what the probes still to come would cost) continues at once; the last
      // probe (soft_deadline) continues whenever it is predicted best.
      double rem = last_share > 1e-12 ? race_scale * (t - tsearch0) * (1 - last_share) / last_share : 1e30;
      if ((soft_deadline || rem <= soft_budget) && pred < soft_rival) {
        soft_deadline = 0; soft_continued = 1;
        tdeadline = tglobal;
      } else stopflag = 1;
    }
    if (opt_prog > 0 && t >= nextrep) { report(depth, t); nextrep = t + opt_prog; }
  }
}

// --nodekern D: a clique of G[P] is an independent set of the complement H[P].  Where H[P] is sparse
// (at most D * |P| / 2 edges) the reductions of mis.cpp often leave a tiny kernel even when the input
// graph had none (vc-exact_172: |P| ~2500 -> ~4 vertices at sampled branching nodes): the gained
// vertices + the kernel size bound the node, and a kernel of at most opt_nkmax vertices is solved
// exactly (mis_solve): the node is then closed with its exact clique number.  Turned off when it closes
// fewer than 10 % of its first 2000 attempts (the default mode 1; 2: never off; 3: only at nodes predicted
// heavy by the subtree-size predictor (--gate), never off).
int opt_nodekern = 0, opt_nkmax = 64, opt_nkmode = 1, nk_on = 1;
long long st_nktry, st_nkskip, st_nkprune, st_nkexact;
static int *nk_loc;
static int node_kernel(const word *P, int pc, int csize)
{
  if (!nk_loc) { nk_loc = (int *)malloc(sizeof(int) * (N0 + 2)); for (int i = 0; i <= N0; ++i) nk_loc[i] = -1; }
  int *pv = ialloc(pc), k = 0;
  for (int w = 0; w < GW; ++w) for (word x = P[w]; x; x &= x - 1) { int v = (w << 6) + ctz64(x); nk_loc[v] = k; pv[k++] = v; }
  long long arcs = 0, lim = (long long)opt_nodekern * pc;
  for (int i = 0; i < pc && arcs <= lim; ++i) {
    const word *r = G + (size_t)pv[i] * GW;
    for (int w = 0; w < GW; ++w) arcs += popc(P[w] & ~r[w]);
    --arcs;                                         // (v itself)
  }
  ++st_nktry;
  int closed = 0;
  if (arcs > lim) ++st_nkskip;
  else {
    Dyn D;
    dyn_init(&D, pc);
    for (int i = 0; i < pc; ++i) {
      const word *r = G + (size_t)pv[i] * GW;
      for (int w = 0; w < GW; ++w)
        for (word x = P[w] & ~r[w]; x; x &= x - 1) { int u = (w << 6) + ctz64(x); if (u != pv[i]) dyn_arc(&D, i, nk_loc[u]); }
    }
    dyn_reduce(&D);
    int gained = D.ntaken + D.nfold, nk = 0, need = best - csize;   // a better clique needs > need
    for (int v = 0; v < D.n; ++v) if (D.alive[v]) ++nk;
    if (gained + nk <= need) { ++st_nkprune; closed = 1; }
    else if (nk <= opt_nkmax) {
      int *kv = (int *)malloc(sizeof(int) * (nk + 1)), *kl = (int *)malloc(sizeof(int) * (D.n + 1));
      int *off = (int *)malloc(sizeof(int) * (nk + 1)), *ad, m = 0, j = 0;
      for (int v = 0; v < D.n; ++v) if (D.alive[v]) { kl[v] = j; kv[j++] = v; m += D.deg[v]; }
      ad = (int *)malloc(sizeof(int) * (m + 1)); m = 0;
      for (int i = 0; i < nk; ++i) { off[i] = m; for (int a = 0; a < D.deg[kv[i]]; ++a) ad[m++] = kl[D.adj[kv[i]][a]]; }
      off[nk] = m;
      int *out = (int *)malloc(sizeof(int) * (nk + 1));
      int r = mis_solve(nk, off, ad, need - gained, 0, out);
      if (r > need - gained) {                      // a larger clique: lift it into P
        char *in = (char *)calloc(D.n + 1, 1);
        for (int i = 0; i < r; ++i) in[kv[out[i]]] = 1;
        dyn_lift(&D, in);
        int sz = csize;
        for (int i = 0; i < pc; ++i) if (in[i]) C[sz++] = GMAP[pv[i]];
        if (sz != csize + gained + r) die("node kernel: lifted size mismatch");
        free(in);
        record(sz);
      }
      ++st_nkexact; closed = 1;
      free(kv); free(kl); free(off); free(ad); free(out);
    }
    dyn_free(&D);
  }
  for (int i = 0; i < pc; ++i) nk_loc[pv[i]] = -1;
  itop -= pc;
  if (opt_nodekern > 0 && opt_nkmode == 1 && st_nktry == 2000 && st_nkprune + st_nkexact < 200) nk_on = 0;
  return closed;
}

static void expand(word *P, int csize)
{
  word *H = mh_inH; int m = mh_inm;                 // must-hit sets from the parent (--mhit)
  mh_inm = 0;
  tick(csize);
  if (csize > st_maxdepth) st_maxdepth = csize;
  if (stopflag) return;
  int pc = bs_count(P, GW);
  if (pc == 0) { if (csize > best) record(csize); return; }
  if (csize + pc <= best) return;
  if (doll_on) {                                    // P lies in the prefix up to the block of its
    int m = opt_dollrev ? bs_first(P, GW) : bs_last(P, GW);   // last vertex: its clique number bounds P
    if (csize + doll_c[doll_ob[GMAP[m]]] <= best) { ++st_dollprune; return; }
  }
  if (opt_nodekern > 0 && nk_on && pc >= 8 && (opt_nkmode != 3 || (opt_gate >= 0 && predict_size(csize, pc) >= opt_gate))
      && node_kernel(P, pc, csize)) return;           // --nk-mode 3: only at predicted-heavy nodes
  if (opt_compact && pc < GN && pc <= opt_cratio * GN) {
    // relabel the candidate set into a dense local graph with shorter rows
    size_t wmark = wtop, imark = itop;
    ++st_compact;
    word *sG = G; int sN = GN, sW = GW; int *sMap = GMAP;
    int nW = WORDS(pc);
    word *nG = walloc((size_t)pc * nW);
    int *nMap = ialloc(pc);
    induce(sG, sW, P, nG, nW, pc);
    int j = 0;
    for (int w = 0; w < sW; ++w)
      for (word x = P[w]; x; x &= x - 1) nMap[j++] = sMap[(w << 6) + ctz64(x)];
    word *nP = walloc(nW);
    for (int w = 0; w < nW; ++w) nP[w] = ~0ULL;
    if (pc & 63) nP[nW - 1] = (1ULL << (pc & 63)) - 1;
    word *nH = 0;
    if (m) {                                        // must-hit sets: compress with P
      nH = walloc((size_t)m * nW);
      for (int i = 0; i < m; ++i) {
        const word *h = H + (size_t)i * sW;
        word *d = nH + (size_t)i * nW;
        bs_zero(d, nW);
        int pos = 0;
        for (int w = 0; w < sW; ++w) {
          if (!P[w]) continue;
          word x = pext64(h[w], P[w]);
          int c = popc(P[w]);
          d[pos >> 6] |= x << (pos & 63);
          if ((pos & 63) + c > 64) d[(pos >> 6) + 1] |= x >> (64 - (pos & 63));
          pos += c;
        }
      }
    }
    set_working(nG, pc, nMap);
    long long n0 = nodes;
    mh_H = nH; mh_m = m;
    branch(nP, pc, csize);
    if (!stopflag && opt_gate >= 0) learn_size(csize, pc, nodes - n0 + 1);
    G = sG; GN = sN; GW = sW; GMAP = sMap;
    wtop = wmark; itop = imark;
    return;
  }
  long long n0 = nodes;
  mh_H = H; mh_m = m;
  branch(P, pc, csize);
  if (!stopflag && opt_gate >= 0) learn_size(csize, pc, nodes - n0 + 1);
}

// Arena sizes: along one root-to-leaf path each level holds ord/col (2*pc ints) and one
// row; nested compactions shrink by at least opt_cratio, so their matrices form a
// geometric series.
void search_init(void)
{
  if (warena) { search_reset(); return; }
  double r = opt_cratio < 0.999 ? opt_cratio : 0.999;
  double geo = 1.0 / (1.0 - r * r) + 1.0;
  size_t n = (size_t)N0 + 2, w = (size_t)W0 + 1;     // every working graph is a subgraph
  wcap = (size_t)((double)n * w * geo) + n * (w + 2) * 2 + 4096;
  ptot = (int *)calloc(n + 1, sizeof(int));
  pbase = (int *)calloc(n + 1, sizeof(int));
  pcol = (int **)calloc(n + 1, sizeof(int *));
  zcl = (int *)malloc(sizeof(int) * n);
  gsx = (double *)calloc(n + 1, sizeof(double)); gsy = (double *)calloc(n + 1, sizeof(double));
  gsxx = (double *)calloc(n + 1, sizeof(double)); gsxy = (double *)calloc(n + 1, sizeof(double));
  gcnt = (double *)calloc(n + 1, sizeof(double));
  pdone = (int *)calloc(n + 1, sizeof(int));
  pw = (int *)calloc(n + 1, sizeof(int));
  icap = n * n * 3 + 4096;
  warena = (word *)malloc(sizeof(word) * wcap);
  iarena = (int *)malloc(sizeof(int) * icap);
  if (!warena || !iarena) die("out of memory for arenas");
  wtop = itop = 0;
}

// Fresh state for another search on (possibly) another working graph: arenas, the subtree-size
// statistics, the symmetry auto-off counter and the progress bookkeeping.  Incumbent, node
// counter and statistics counters are kept (cumulative over probes).
void search_reset(void)
{
  size_t n = (size_t)N0 + 2;
  wtop = itop = 0;
  for (size_t d = 0; d <= n; ++d) { gsx[d] = gsy[d] = gsxx[d] = gsxy[d] = gcnt[d] = 0; ptot[d] = pdone[d] = 0; }
  while (nest > 0) est_pop();
  fruitless = 0;
  if (stopflag == 1) stopflag = 0;
  last_share = 0;
}

// Root CSP (--rootcsp R).  Every k-colouring of the working graph with k = best+1 classes forces an
// improving clique to take exactly one vertex from each of its classes.  With R such colourings
// (distinct ones, from iterated greedy restarted at random orders) the question becomes one CSP:
// a class of any colouring that holds no chosen vertex must keep a candidate, and a candidate u must
// keep a neighbour in every such class except its own.  Singletons are forced, the smallest open
// class is branched on.  A clique found has size k = an upper bound: optimal; none found: omega = best.
// For one colouring this is the partite subtree at the root; more colourings add the constraints
// of the other partitions (e.g. sudoku: cells, row-digit, column-digit, box-digit pairs).
static int TR, TK;                                  // colourings, classes per colouring
static int *tcp_chosen;                             // chosen vertices (working indices)
static int *tcl;                                    // tcl[p * GN + v]: class of v in colouring p
static word *trow;                                  // trow[(p * TK + c) * GW]: class bitsets
long long st_tnodes, st_tdel, st_tforced, st_tfail;

static void tcsp(word *D, int depth)
{
  tick(0);
  ++st_tnodes;
  if (stopflag) return;
  int RK = TR * TK;
  char *sat = (char *)malloc((size_t)RK);
  word *S = (word *)malloc(sizeof(word) * GW);
  int bp = -1, bsz = 1 << 30;
  for (;;) {
    if (depth >= TK) { record(depth); goto out; }
    memset(sat, 0, (size_t)RK);
    for (int i = 0; i < depth; ++i) {
      int v = tcp_chosen[i];
      for (int p = 0; p < TR; ++p) sat[p * TK + tcl[p * GN + v]] = 1;
    }
    int forced = -1; bp = -1; bsz = 1 << 30;
    for (int q = 0; q < RK && forced < 0; ++q) {
      if (sat[q]) continue;
      int n = bs_and_count(D, trow + (size_t)q * GW, GW);
      if (n == 0) { ++st_tfail; goto out; }
      if (n == 1) { bs_and(S, D, trow + (size_t)q * GW, GW); forced = bs_first(S, GW); }
      else if (n < bsz) { bsz = n; bp = q; }
    }
    if (forced >= 0) {
      tcp_chosen[depth] = forced; C[depth++] = GMAP[forced]; ++st_tforced;
      bs_and(D, D, G + (size_t)forced * GW, GW);
      continue;
    }
    int changed = 0;                                // arc consistency over all open classes
    for (int w = 0; w < GW; ++w)
      for (word x = D[w]; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        const word *ru = G + (size_t)u * GW;
        for (int q = 0; q < RK; ++q) {
          if (sat[q] || tcl[(q / TK) * GN + u] == q % TK) continue;
          const word *rq = trow + (size_t)q * GW;
          int ok = 0;
          for (int i = 0; i < GW; ++i) if (D[i] & ru[i] & rq[i]) { ok = 1; break; }
          if (!ok) { D[w] &= ~(1ULL << (u & 63)); ++st_tdel; changed = 1; break; }
        }
      }
    if (!changed) break;
  }
  {
    word *B = (word *)malloc(sizeof(word) * GW), *ND = (word *)malloc(sizeof(word) * GW);
    bs_and(B, D, trow + (size_t)bp * GW, GW);
    int est = est_push(bs_count(B, GW));
    if (est) {
      EstLevel &e = estk[nest - 1];
      for (int j = 0; j < e.n; ++j) { e.x[j] = 0; e.b[j] = TK; }   // b > best: none cut off
    }
    for (int w = 0; w < GW && !stopflag && best < TK; ++w)
      for (word x = B[w]; x; x &= x - 1) {
        int v = (w << 6) + ctz64(x);
        bs_and(ND, D, G + (size_t)v * GW, GW);
        tcp_chosen[depth] = v; C[depth] = GMAP[v];
        est_start(est);
        tcsp(ND, depth + 1);
        if (stopflag || best >= TK) break;
        est_done(est);
        D[w] &= ~(1ULL << (v & 63));
      }
    if (est) est_pop();
    free(B); free(ND);
  }
out:
  free(sat); free(S);
}

// Colouring classes of seq (greedy, sequential) into lab; returns the number of classes.
static int greedy_labels(const int *seq, int *lab, word *cb, int cap)
{
  int k = 0;
  for (int i = 0; i < GN; ++i) {
    int v = seq[i], c = 0;
    const word *r = G + (size_t)v * GW;
    while (c < k && !bs_and_empty(cb + (size_t)c * GW, r, GW)) ++c;
    if (c == k) { if (k == cap) return cap + 1; bs_zero(cb + (size_t)k++ * GW, GW); }
    BSET(cb + (size_t)c * GW, v); lab[v] = c;
  }
  return k;
}

// Class families (--ortho): when the non-neighbourhood of every vertex is a disjoint union of
// cliques of the complement (CSP microstructure, e.g. quasigroups: same cell / same row and value /
// same column and value), every maximal independent set is such a clique plus the vertex, and the
// sets fall into families (cells, row-values, column-values) that each partition V.  The families
// are found by giving the sets of each vertex distinct family numbers (propagated from set to set);
// a vertex lacking a set of some family gets a singleton.  Writes up to maxf partitions with k
// classes into lab (one label array of GN per family); returns their number (0: no structure).
static int class_families(int k, int *lab, int maxf);
int fam_n, *fam_lab;                                // families of the input graph (original ids)
void find_families(void)
{
  word *sG = G; int sN = GN, sW = GW; int *sM = GMAP;
  int *id = (int *)malloc(sizeof(int) * (N0 + 1));
  for (int v = 0; v < N0; ++v) id[v] = v;
  G = A0; GN = N0; GW = W0; GMAP = id;
  double ts = now();
  fam_lab = (int *)malloc(sizeof(int) * (size_t)4 * (N0 + 1));
  fam_n = class_families(-1, fam_lab, 4);
  if (!fam_n) { free(fam_lab); fam_lab = 0; }
  printf("c class families of the input graph: %d (%.3f s)\n", fam_n, now() - ts);
  G = sG; GN = sN; GW = sW; GMAP = sM;
  free(id);
}
static int class_families(int k, int *lab, int maxf)
{
  word *S = (word *)malloc(sizeof(word) * GW), *T = (word *)malloc(sizeof(word) * GW);
  int cap = 4 * GN + 16, ns = 0, ok = 1, tmax = 0;
  word *set = (word *)malloc(sizeof(word) * (size_t)cap * GW);
  int *vs = (int *)malloc(sizeof(int) * (size_t)GN * 8), *nvs = (int *)calloc(GN, sizeof(int));
  int *first = (int *)malloc(sizeof(int) * cap);     // smallest vertex of each set (dedupe key)
  for (int u = 0; u < GN && ok; ++u) {
    for (int w = 0; w < GW; ++w) S[w] = ~G[(size_t)u * GW + w];
    for (int x = GN; x < GW * 64; ++x) BCLR(S, x);
    BCLR(S, u);
    while (!bs_empty(S, GW) && ok) {
      int x = bs_first(S, GW);
      for (int w = 0; w < GW; ++w) T[w] = ~G[(size_t)x * GW + w] & S[w];   // x's set inside S
      BSET(T, x);
      for (int w = 0; w < GW && ok; ++w)              // a clique of the complement, closed in S
        for (word y = T[w]; y && ok; y &= y - 1) {
          int z = (w << 6) + ctz64(y);
          const word *rz = G + (size_t)z * GW;
          for (int i = 0; i < GW; ++i) {
            word m = S[i] & ~rz[i];
            if (z >> 6 == i) m |= 1ULL << (z & 63);
            if ((m & S[i]) != T[i]) { ok = 0; break; }
          }
        }
      if (!ok || nvs[u] == 8) { ok = 0; break; }
      for (int w = 0; w < GW; ++w) S[w] &= ~T[w];
      BSET(T, u);
      int f = bs_first(T, GW), id = -1;
      for (int j = 0; j < ns && id < 0; ++j)
        if (first[j] == f && !memcmp(set + (size_t)j * GW, T, sizeof(word) * GW)) id = j;
      if (id < 0) {
        if (ns == cap) { ok = 0; break; }
        id = ns++; first[id] = f; bs_copy(set + (size_t)id * GW, T, GW);
      }
      vs[(size_t)u * 8 + nvs[u]++] = id;
    }
    if (nvs[u] > tmax) tmax = nvs[u];
  }
  int nf = 0;
  if (ok && tmax >= 2) {
    int *fam = (int *)malloc(sizeof(int) * ns), *q = (int *)malloc(sizeof(int) * ns);
    for (int j = 0; j < ns; ++j) fam[j] = -1;
    // DSATUR colouring of the sets (sets meeting at a vertex conflict) with at most tmax families
    // (greedy; on a failure retried with random tie-breaking, up to 50 attempts)
    int *used = (int *)calloc(ns, sizeof(int));     // bitmask of families among coloured neighbours
    int *deg = (int *)calloc(ns, sizeof(int));
    for (int u = 0; u < GN; ++u) for (int i = 0; i < nvs[u]; ++i) deg[vs[(size_t)u * 8 + i]] += nvs[u] - 1;
    unsigned rs = 4242;
    for (int att = 0, done = 0; !done && ok; ++att) {
     if (att == 50) { ok = 0; break; }
     for (int j = 0; j < ns; ++j) { fam[j] = -1; used[j] = 0; }
     done = 1;
     for (int step = 0; step < ns; ++step) {
      int bj = -1, bs = -1, bd = -1, nt = 0;
      for (int j = 0; j < ns; ++j) {
        if (fam[j] >= 0) continue;
        int sat = __builtin_popcount(used[j]);
        if (sat > bs || (sat == bs && deg[j] > bd)) { bs = sat; bd = deg[j]; bj = j; nt = 1; }
        else if (att > 0 && sat == bs && deg[j] == bd) { rs = rs * 1103515245u + 12345u; if ((rs >> 8) % ++nt == 0) bj = j; }
      }
      int f = 0; while (used[bj] >> f & 1) ++f;
      if (f >= tmax) { done = 0; break; }
      fam[bj] = f;
      for (int w = 0; w < GW; ++w)                    // neighbours: the other sets of its vertices
        for (word y = set[(size_t)bj * GW + w]; y; y &= y - 1) {
          int u = (w << 6) + ctz64(y);
          for (int i = 0; i < nvs[u]; ++i) used[vs[(size_t)u * 8 + i]] |= 1 << f;
        }
     }
    }
    free(used); free(deg);
    for (int f = 0; f < tmax && ok && nf < maxf; ++f) {
      int *l = lab + (size_t)nf * GN, nc = 0;
      for (int u = 0; u < GN; ++u) l[u] = -1;
      int *cid = q;                                   // set -> class number in this family
      for (int j = 0; j < ns; ++j) cid[j] = fam[j] == f ? nc++ : -1;
      for (int u = 0; u < GN; ++u) {
        for (int i = 0; i < nvs[u]; ++i) { int j = vs[(size_t)u * 8 + i]; if (fam[j] == f) l[u] = cid[j]; }
        if (l[u] < 0) l[u] = nc++;                    // singleton
      }
      printf("c root csp: class family %d: %d classes\n", f + 1, nc);
      ++nf;                                           // any class count: matching needs no k
    }
    free(fam); free(q);
  }
  printf("c root csp: class families: %s (%d sets, up to %d per vertex)\n", ok && nf ? "found" : "none", ns, tmax);
  free(S); free(T); free(set); free(vs); free(nvs); free(first);
  return nf;
}

// Returns 0 when not applicable (the working order's greedy colouring has more than best+1
// classes), 1 when run (stopflag 1: interrupted).  nextra: further colourings sought (budget s).
int search_rootcsp(int nextra, double budget)
{
  int k = best + 1 + rootcsp_slack, maxr = 1 + nextra;   // slack: classes that may stay unused
  int *seq = (int *)malloc(sizeof(int) * (GN + 1)), *out = (int *)malloc(sizeof(int) * (GN + 1));
  word *cb = (word *)malloc(sizeof(word) * (size_t)(GN + 1) * GW);
  tcl = (int *)malloc(sizeof(int) * (size_t)(maxr + opt_ortho + 4) * GN);
  for (int v = 0; v < GN; ++v) seq[v] = v;
  int k0 = greedy_labels(seq, tcl, cb, k);
  if (k0 < best + 1) {                              // fewer classes than best+1: certificate
    printf("c root csp: %d classes < %d, optimal\n", k0, best + 1);
    free(seq); free(out); free(cb); free(tcl); return 1;
  }
  TK = k; TR = k0 == k;                             // k0 > k: restarts must supply every colouring
  unsigned rs = 777;
  double t0 = now();
  int tries = 0;
  while (TR < maxr && now() - t0 < budget && tries < 8 * maxr) {
    if (TR == 0 && tries >= 4 * maxr) break;
    ++tries;
    for (int i = GN - 1; i > 0; --i) {              // random start order
      rs = rs * 1103515245u + 12345u;
      int j = (rs >> 8) % (i + 1), t = seq[i]; seq[i] = seq[j]; seq[j] = t;
    }
    if (colour_order(G, GN, GW, seq, out, 1000, budget / maxr, 0) != k) continue;
    int *lab = tcl + (size_t)TR * GN;
    if (greedy_labels(out, lab, cb, k) != k) continue;
    int dup = 0;                                    // same partition as an earlier one?
    for (int p = 0; p < TR && !dup; ++p) {
      int *map = (int *)malloc(sizeof(int) * k), same = 1;
      for (int c = 0; c < k; ++c) map[c] = -1;
      for (int v = 0; v < GN && same; ++v) {
        int a = tcl[(size_t)p * GN + v], b = lab[v];
        if (map[a] < 0) map[a] = b; else if (map[a] != b) same = 0;
      }
      free(map);
      dup = same;
    }
    if (!dup) ++TR;
  }
  // orthogonal colourings (--ortho R): k-colourings in which no two vertices share a class that
  // shared one in an earlier colouring = k-colourings of G plus the earlier same-class pairs as
  // conflicts (latin squares: cells -> row-value and column-value classes, the dual model)
  int famadd = 0;                                   // class families added as colourings
  if (opt_ortho > 0 && TR >= 1) {                   // class families as further colourings
    int *fl = (int *)malloc(sizeof(int) * (size_t)4 * GN), nf;
    if (fam_n > 0) {                                // the input graph's families, restricted
      nf = fam_n;
      int *ren = (int *)malloc(sizeof(int) * (N0 + 1));   // labels renumbered 0.. on the working graph
      for (int f = 0; f < nf; ++f) {
        int nl = 0;
        for (int x = 0; x <= N0; ++x) ren[x] = -1;
        for (int v = 0; v < GN; ++v) {
          int &r = ren[fam_lab[(size_t)f * N0 + GMAP[v]]];
          if (r < 0) r = nl++;
          fl[(size_t)f * GN + v] = r;
        }
      }
      free(ren);
    } else nf = class_families(k, fl, 4);
    for (int f = 0; f < nf && TR < maxr + opt_ortho; ++f) {
      int dup = 0;
      for (int p = 0; p < TR && !dup; ++p) {
        int *map = (int *)malloc(sizeof(int) * GN), same = 1;
        for (int c = 0; c < GN; ++c) map[c] = -1;
        for (int v = 0; v < GN && same; ++v) {
          int a = tcl[(size_t)p * GN + v], b = fl[(size_t)f * GN + v];
          if (map[a] < 0) map[a] = b; else if (map[a] != b) same = 0;
        }
        free(map); dup = same;
      }
      if (!dup) { memcpy(tcl + (size_t)TR++ * GN, fl + (size_t)f * GN, sizeof(int) * GN); ++famadd; }
    }
    free(fl);
  }
  double to = now();
  // (only without class families: on the quasigroups they are the orthogonal colourings)
  for (int o = 0; o < opt_ortho && fam_n == 0 && TR >= 1 && now() - to < opt_orthot * opt_ortho; ++o) {
    word *H = (word *)malloc(sizeof(word) * (size_t)GN * GW);
    memcpy(H, G, sizeof(word) * (size_t)GN * GW);
    for (int p = 0; p < TR; ++p) {
      int nl = 0;                                   // (families may have more than k classes)
      for (int v = 0; v < GN; ++v) if (tcl[(size_t)p * GN + v] >= nl) nl = tcl[(size_t)p * GN + v] + 1;
      bs_zero(cb, (size_t)nl * GW);
      for (int v = 0; v < GN; ++v) BSET(cb + (size_t)tcl[(size_t)p * GN + v] * GW, v);
      for (int v = 0; v < GN; ++v) {
        word *h = H + (size_t)v * GW; const word *c = cb + (size_t)tcl[(size_t)p * GN + v] * GW;
        for (int w = 0; w < GW; ++w) h[w] |= c[w];
        BCLR(h, v);
      }
    }
    for (int i = GN - 1; i > 0; --i) {
      rs = rs * 1103515245u + 12345u;
      int j = (rs >> 8) % (i + 1), t = seq[i]; seq[i] = seq[j]; seq[j] = t;
    }
    int kh = colour_order(H, GN, GW, seq, out, 1000, opt_orthot, 0);
    int ok = kh <= k || colour_tabu(H, GN, GW, out, k, opt_orthot, 1LL << 40);
    int kl = -1;
    if (ok) {
      int *lab = tcl + (size_t)TR * GN;
      kl = 0;
      for (int i = 0; i < GN; ++i) {                // greedy on H over the class-by-class order
        int v = out[i], c = 0;
        const word *r = H + (size_t)v * GW;
        while (c < kl && !bs_and_empty(cb + (size_t)c * GW, r, GW)) ++c;
        if (c == kl) { if (kl == k) { kl = k + 1; break; } bs_zero(cb + (size_t)kl++ * GW, GW); }
        BSET(cb + (size_t)c * GW, v); lab[v] = c;
      }
      if (kl <= k) ++TR;
    }
    printf("c root csp: orthogonal colouring %d: %d colours (iterated greedy %d)%s (%.3f s)\n", o + 1, kl, kh, kl >= 0 && kl <= k ? ", added" : "", now() - to);
    free(H);
    if (kl < 0 || kl > k) break;
  }
  if (TR == 0) {
    printf("c root csp: no colouring with %d classes (%d tries, %.3f s)\n", k, tries, now() - t0);
    free(seq); free(out); free(cb); free(tcl); return 0;
  }
  trow = (word *)malloc(sizeof(word) * (size_t)TR * TK * GW);
  memset(trow, 0, sizeof(word) * (size_t)TR * TK * GW);
  for (int p = 0; p < TR; ++p)
    for (int v = 0; v < GN; ++v)                    // (families may have other class counts:
      if (tcl[(size_t)p * GN + v] < TK)             // they enter by matching only)
        BSET(trow + ((size_t)p * TK + tcl[(size_t)p * GN + v]) * GW, v);
  printf("c root csp: %d colourings with %d classes (%d tries, %.3f s)\n", TR, TK, tries, now() - t0);
  tsearch0 = now();
  nodes0 = nodes;
  nextrep = tsearch0 + opt_prog;
  if (TR == 1 || famadd > 0) {                     // one colouring: the partite subtree (with
    PA = G; pedge_pending = 0; proot_pending = 1;   // its failed-vertex tests) is stronger; with
    xp_n = TR - 1;                                  // families the others enter by matching
    xp_lab = (int *)malloc(sizeof(int) * (size_t)(TR > 1 ? TR - 1 : 1) * N0);
    for (int p = 1; p < TR; ++p) for (int v = 0; v < GN; ++v) xp_lab[(size_t)(p - 1) * N0 + GMAP[v]] = tcl[(size_t)p * GN + v];
    ++st_partite;
    int *id = (int *)malloc(sizeof(int) * (TK + 1));
    if (opt_prestart <= 0 || !rootcsp_restarts) {
      for (int c = 0; c < TK; ++c) { id[c] = c; pw[c] = 0; }
      partite_run(trow, id, TK, 0, 0);
    } else {                                        // restarts: runs of base * luby(i) nodes, the
      word *K0 = (word *)malloc(sizeof(word) * (size_t)TK * GW);   // first one deterministic; a
      memcpy(K0, trow, sizeof(word) * (size_t)TK * GW);             // run ending below its cutoff
      int run;                                                       // is complete (none exists)
      word *deadset = (word *)calloc((size_t)GW + 1, sizeof(word));   // all values dropped so far
      unsigned prs = 4242u;
      if (opt_pnogood) {
        pn_on = 1; pn_n = 0; pn_pos = pn_neg = 0; pn_dead = (int *)malloc(sizeof(int) * (size_t)(GN + 1));
        if (opt_pnogood >= 2) {                     // private adjacency for the edge deletions
          pn_A = (word *)malloc(sizeof(word) * (size_t)GN * GW);
          memcpy(pn_A, G, sizeof(word) * (size_t)GN * GW);
          PA = pn_A;
        }
      }
      for (run = 1; ; ++run) {
        long long l = luby(run);
        if (pn_on)                                  // values refuted at the root of earlier runs
          for (int i = 0; i < pn_n; ++i) {
            for (int c = 0; c < TK; ++c) BCLR(K0 + (size_t)c * GW, pn_dead[i]);
            BSET(deadset, pn_dead[i]);
          }
        st_pngood += pn_n; pn_n = 0;
        if (opt_pcol > 0 && run > 1 && (run - 1) % opt_pcol == 0) {
          // --pcol: a fresh colouring every opt_pcol runs (random start order, iterated greedy), the dead
          // vertices left out; with at most TK classes it replaces the classes of the next runs
          for (int i = GN - 1; i > 0; --i) {
            prs = prs * 1103515245u + 12345u;
            int j = (prs >> 8) % (i + 1), t = seq[i]; seq[i] = seq[j]; seq[j] = t;
          }
          colour_order(G, GN, GW, seq, out, 200, 0.5, 0);
          int kc = 0, ok = 1, *lab = tcl + (size_t)(maxr + opt_ortho + 3) * GN;   // last slot: scratch
          for (int i = 0; i < GN && ok; ++i) {
            int v = out[i], c = 0;
            if (BTST(deadset, v)) { lab[v] = -1; continue; }
            const word *r = G + (size_t)v * GW;
            while (c < kc && !bs_and_empty(cb + (size_t)c * GW, r, GW)) ++c;
            if (c == kc) { if (kc == TK) { ok = 0; break; } bs_zero(cb + (size_t)kc++ * GW, GW); }
            BSET(cb + (size_t)c * GW, v); lab[v] = c;
          }
          if (ok) {
            memset(K0, 0, sizeof(word) * (size_t)TK * GW);
            for (int v = 0; v < GN; ++v) if (lab[v] >= 0) BSET(K0 + (size_t)lab[v] * GW, v);
            ++st_pcol;
          }
        }
        if (pn_on) proot_pending = 1;               // the run's root node records nogoods
        memcpy(trow, K0, sizeof(word) * (size_t)TK * GW);
        for (int c = 0; c < TK; ++c) { id[c] = c; if (run == 1) pw[c] = 0; }   // weights persist
        if (opt_pgeom > 1.0) {                      // --pgeom g: geometric run lengths base * g^(run-1)
          double gl = (double)opt_prestart; for (int i = 1; i < run && gl < 1e15; ++i) gl *= opt_pgeom;
          l = 1; p_rand = run > 1; p_cutoff = st_pnodes + (long long)gl;
        } else
        p_rand = run > 1, p_cutoff = st_pnodes + (long long)opt_prestart * l;
        partite_run(trow, id, TK, 0, 0);
        if (stopflag != 3) break;
        stopflag = 0;
      }
      p_cutoff = 0; p_rand = 0;
      if (pn_on) { pn_on = 0; free(pn_dead); pn_dead = 0; if (pn_A) { PA = G; free(pn_A); pn_A = 0; } }
      free(deadset);
      if (opt_pcol > 0) printf("c root csp: %lld colouring switches\n", st_pcol);
      printf("c root csp: %d restart runs%s", run, opt_pnogood ? "" : "\n");
      if (opt_pnogood) printf(", %lld values and %lld edges deleted by nogoods\n", st_pngood, st_pnedge);
      free(K0);
    }
    free(id);
    xp_n = 0; free(xp_lab); xp_lab = 0;
    if (st_mcalls) printf("c root csp matching: %lld calls, %lld failed, %lld vertices deleted\n", st_mcalls, st_mfail, st_mdel);
  } else {
    tcp_chosen = (int *)malloc(sizeof(int) * (TK + 1));
    word *D = (word *)malloc(sizeof(word) * GW);
    for (int w = 0; w < GW; ++w) D[w] = 0;
    for (int v = 0; v < GN; ++v) BSET(D, v);
    tcsp(D, 0);
    free(D); free(tcp_chosen);
  }
  free(trow); free(tcl); free(seq); free(out); free(cb);
  return 1;
}

// Root: with opt_rootseq, vertex i is branched against the vertices 0..i-1 only, for
// i = GN-1 down to 0 (reverse degeneracy order).  Bound for i: min(number of colours a
// sequential greedy colouring uses on 0..i, back-degree of i + 1).
// Russian dolls over blocks (--root-doll; the idea of Osterg\aa rd's Russian-doll search, here per
// block as in the incremental searches of MoMC/IncMC2/CliSAT; own implementation).  The vertex order is
// cut into blocks: maximal runs of consecutive vertices that form an independent set (with the
// colour-sorted or independent-set order: its classes).  For block j in turn, omega of the prefix up
// to block j is either omega of the previous prefix c or c + 1, and c + 1 needs a vertex v of block j
// with a c-clique in N(v) among the earlier blocks: one search per v with incumbent c, which stops at
// the first such clique.  Inside, a candidate set whose last vertex lies in block b is bounded by
// doll_c[b] (expand).  The heuristic incumbent is kept aside and restored if larger.
static void search_doll(word *P)
{
  int *blk = ialloc(GN), nb = 0, b0 = 0;
  for (int v = 0; v < GN; ++v) {
    const word *r = G + (size_t)v * GW;
    int adj = 0;                                    // v adjacent to a vertex of the current block?
    for (int u = b0; u < v && !adj; ++u) if ((r[u >> 6] >> (u & 63)) & 1) adj = 1;
    if (v == 0 || adj) { ++nb; b0 = v; }
    blk[v] = nb - 1;
  }
  doll_c = (int *)calloc((size_t)nb + 1, sizeof(int));
  doll_ob = (int *)malloc(sizeof(int) * (size_t)(N0 + 1));
  for (int v = 0; v < GN; ++v) doll_ob[GMAP[v]] = blk[v];
  int hb = best, *hC = (int *)malloc(sizeof(int) * (size_t)(hb + 1));
  memcpy(hC, bestC, sizeof(int) * (size_t)hb);
  word *Q = walloc(GW), *NP = walloc(GW);
  bs_zero(Q, GW);                                   // Q: the vertices of the earlier blocks
  int c = 0;
  ptot[0] = nb; pdone[0] = 0; ++st_branched;
  doll_on = 1;
  for (int jj = 0; jj < nb && !stopflag; ++jj) {
    int j = opt_dollrev ? nb - 1 - jj : jj, v = 0;  // block j: vertices v .. e-1
    while (blk[v] != j) ++v;
    int e = v;
    while (e < GN && blk[e] == j) ++e;
    best = c; doll_target = c + 1;
    for (int i = 0; i < e - v && !stopflag; ++i) {   // within the block in the same direction
      int u = opt_dollrev ? e - 1 - i : v + i;
      C[0] = GMAP[u];
      bs_and(NP, Q, G + (size_t)u * GW, GW);
      expand(NP, 1);
    }
    if (stopflag == 4) stopflag = 0;
    if (stopflag) break;
    c = best; doll_c[j] = c;
    if (c > hb) { hb = c; free(hC); hC = (int *)malloc(sizeof(int) * (size_t)(hb + 1)); memcpy(hC, bestC, sizeof(int) * (size_t)hb); }
    if (opt_verbose) printf("c   doll block %d (%d vertices): omega %d (%.3f s)\n", j, e - v, c, now() - t0);
    for (int u = v; u < e; ++u) BSET(Q, u);
    ++pdone[0];
  }
  doll_on = 0;
  if (best < hb || stopflag) { best = hb; memcpy(bestC, hC, sizeof(int) * (size_t)hb); }
  free(hC); free(doll_c); free(doll_ob); doll_c = doll_ob = 0;
  wtop -= 2 * GW; itop -= GN;
}

void search_root(void)
{
  word *P = walloc(GW);
  bs_zero(P, GW);
  for (int v = 0; v < GN; ++v) BSET(P, v);
  tsearch0 = now();
  nodes0 = nodes;
  nextrep = tsearch0 + opt_prog;
  // --root-seq-deg (opt_rootseq 3): the sequential root only with the degeneracy order (its gain:
  // p_hat1500-2 1596 -> 960 s at 1800 s); the colour and independent-set orders keep the colouring root
  // --root-seq-auto (4): as 3 when the input's degree spread is large (p_hat: cv 0.10-0.29; random,
  // brock, CSP encodings, vc-exact <= 0.06), else the colouring root
  if (!opt_rootseq || (opt_rootseq == 2 && kmode) || ((opt_rootseq == 3 || opt_rootseq == 4) && opt_order != 0)
      || (opt_rootseq == 4 && deg_cv < opt_seqcv)) { expand(P, 0); wtop -= GW; return; }
  if (opt_rootseq == 2 && !kmode) { search_doll(P); wtop -= GW; return; }   // dolls: max mode only
  ++nodes;
  int *ub = ialloc(GN);
  int ncol = 0;
  for (int v = 0; v < GN; ++v) {             // sequential colouring; classes kept in cls
    const word *r = G + (size_t)v * GW;
    int c = 0;
    while (c < ncol && !bs_and_empty(cls + (size_t)c * GW, r, GW)) ++c;
    if (c == ncol) bs_zero(cls + (size_t)ncol++ * GW, GW);
    BSET(cls + (size_t)c * GW, v);
    int bd = 1;                                // back-degree + 1
    for (int w = 0; w < (v >> 6); ++w) bd += popc(r[w]);
    bd += popc(r[v >> 6] & ((1ULL << (v & 63)) - 1));
    ub[v] = ncol < bd ? ncol : bd;
  }
  word *NP = walloc(GW);
  ptot[0] = 0; pdone[0] = 0;
  int best0 = best;                            // root branches counted for the progress estimate
  for (int i = 0; i < GN; ++i) if (ub[i] > best0) ++ptot[0];
  if (ptot[0] > 0) ++st_branched;
  // v31: the learned estimate sees the root's children too (feature: the child's candidate-set size,
  // bound ub), so racing can compare this root with the others (the uniform share said 0 %)
  int est = est_push(ptot[0]);
  if (est) {
    EstLevel &e = estk[nest - 1];
    word *T = walloc(GW);
    bs_copy(T, P, GW);
    for (int i = GN - 1, p = 0; i >= 0; --i) {
      BCLR(T, i);
      if (ub[i] <= best0) continue;
      e.x[p] = nest <= EFEAT ? bs_and_count(T, G + (size_t)i * GW, GW) : 0; e.b[p] = ub[i]; ++p;
    }
    wtop -= GW;
  }
  for (int i = GN - 1; i >= 0 && !stopflag; --i) {
    BCLR(P, i);                                // P = {0..i-1}
    if (ub[i] <= best) { if (ub[i] > best0) { ++pdone[0]; est_skip(est); } continue; }
    C[0] = GMAP[i];
    bs_and(NP, P, G + (size_t)i * GW, GW);
    est_start(est);
    expand(NP, 1);
    if (stopflag) break;
    est_done(est);
    ++pdone[0];
  }
  if (est) est_pop();
  wtop -= 2 * GW; itop -= GN;
}
