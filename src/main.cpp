// main.cpp -- maximum clique / k-clique program.
//
//   cl2 [options] graph.clq
//     -k K            k-clique mode: find a clique of size >= K or prove there is none
//     -t SECS         time limit (the best clique found so far is reported)
//     -v              verbose (report every new incumbent)
//     -p SECS         progress line with estimated completion every SECS seconds
//                     during the search (default 30, 0 = off)
//     -o FILE         also write the clique (1-based ids, one line) to FILE
//     --no-sat        disable MaxSAT-style branching-set reduction
//     --no-recolour   disable re-colouring (Re-NUMBER)
//     --fl N          failed-literal detection: up to N classes tested per vertex (default 2, 0 = off)
//     --flsize S      ... on classes with at most S live vertices (default 3)
//     --rcmode M      re-colouring target classes: 1 only above (MCS, default), 0 any
//     --no-compact    disable subproblem compaction
//     --no-preproc    disable degree/colour preprocessing
//     --root-seq      root branches in reverse vertex order, each vertex against the vertices
//                     before it (MCS style); default --root-colour: root branches like any node
//     --heur-only     stop after the heuristic
//     --filter-depth D  at nodes of depth 1..D delete candidates u whose neighbourhood in P
//                     cannot supply the vertices still needed (colouring test)
//     --order deg|col|auto  initial vertex order: degeneracy, or colour-sorted (vertices numbered
//                     class by class of an iterated-greedy colouring).  auto (default): colour-
//                     sorted iff greedy colours in degeneracy order >= 1.35 x iterated-greedy colours
//     --corder N      class order for colour-sorted: 0 as found, 1 largest first (default), 2 smallest first
//     --partite B     at nodes whose colouring has exactly the needed number of classes, search the
//                     subtree as a one-vertex-per-class CSP (arc consistency, forced singletons, branching
//                     on the smallest class); 1 instead of the MaxSAT step, 2 after it (absorbed
//                     vertices dropped; default, v10), 0 off
//     --pfl N         in partite subtrees, failed-vertex tests on the N smallest classes (-1 all, default; 0 off)
//     --pslack S      partite subtrees also when the colouring has up to kmin+S classes: branch on
//                     the smallest class plus a "class unused" child (Debroni et al. 2011 style); default 0
//     --pbound B      1: root partition bound on very dense graphs (complement clustering, exact omega
//                     per part); proves optimality when it reaches the incumbent; 0 off; default 1 (v10)
//     --dom D         dominance after each branch (McCreesh-Prosser): 1 every node, 2 depth <= 3 and heavy nodes, 0 off
//     --mhit M        must-hit sets of finished vertices (N1): 1 count only, 2 prune (0 off)
//     --mhcap N       at most N must-hit sets per node (32)
//     --pnogood       root CSP finder: values refuted at the root of a restart run are dropped in later runs (N4;
//                     default since v33; --pnogood-off), --pnogood2 also edges (binary, off)
//     --pcol P        root CSP finder: a fresh random colouring every P restart runs, dropped values carried over (0 off)
//     --pgeom G       root CSP finder: geometric restart lengths (base * G^run) instead of Luby (0 = Luby)
//     --altcol M      second colouring (degree order) as a closing test at branching nodes: 1 gated, 2 always (0)
//     --iso-stat L H  analysis: count isomorphic repeats of G[P] at depths L..H (nauty canonical form)
//     --dump-nodes F K  analysis: write every K-th branching node (need, colours, branching count, C, P) to F
//     --no-heur       (testing) no greedy or tabu heuristic: the search starts from an empty incumbent
//     --pflmode M     failed-vertex tests: 0 to a fixpoint (default), 1 one pass per node, 2 one pass at
//                     the partite subtree root only
//     --pedge L       at partite-subtree roots, delete edges in no solution: 1 common neighbourhood
//                     misses a class, 2 also two classes there without an edge between them; 0 off
//     --zgap G        class-coverage filter when (#colours - needed) <= G: delete u if more than
//                     #colours-needed classes contain no neighbour of u (-1 = off)
//     --gate T        heavy nodes: predicted subtree size >= T nodes (per-depth online fit of
//                     ln(subtree size) against |P|; default 1000, -1 off).  At heavy nodes:
//     --heavy-ig N    N >= 0: heavy colouring with N iterated-greedy passes, largest classes kept
//                     low; -1 (default): standard colouring at heavy nodes
//     --heavy-fl N    failed-literal tests per vertex at heavy nodes (default: as --fl)
//     --heavy-zgap G  colour-index filter at heavy nodes when gap <= G (default off)
//     --heavy-filter  neighbourhood-colouring node filter at heavy nodes
//     --heavy-sort S  1: largest classes become the low classes (default); 0: keep class order
//     --heavy-select  (off by default) at heavy nodes try 4 colourings (standard; sorted; 2 IG passes; both) and
//                     keep the one with least predicted work of its branching vertices
//     --sym S         symmetry pruning with vertex orbits (nauty, if built in): 1 at the root,
//                     2 also at heavy nodes (default), 0 off
//     --race T        racing: probe each configuration (degeneracy / colour-sorted order) for T s,
//                     estimate its total time from the learned progress estimate, continue with
//                     the fastest (from scratch); default 3, 0 = off (fixed ratio rule)
//     --pbound-dens D partition bound only for density >= D (default 0.8 since v17; was 0.9)
//     --plsearch T    after a partition bound > incumbent with exact parts: tabu search for a clique
//                     of the bound's size, one maximum clique per part (T s, default 20; 0 off)
//     --rdom          dominance deletion in preprocessing (off: slower on vc-exact_038)
//     --rootcsp R     root transversal CSP when the iterated-greedy colouring has best+1 classes,
//                     with up to R further such colourings (default 4; -1 off); a racing probe
//     --pval          partite value order: most support first (default on since v14; --pval-off)
//     --pwdeg         partite class choice dom/wdeg (off)
//     --root-seq-auto sequential (MCS-type) root in the degeneracy-order probes iff the degree cv >= 0.08
//                     (--seq-cv; default since v32; --root-colour: colouring root everywhere)
//     --pold          partite subtrees on the old engine (class rows over the working graph; v26)
//     --ppre-off      no arc-consistency sweep on the working-graph rows before a partite subtree builds
//                     its local layout; --ppre 1: one sweep, 2: to the fixpoint (default since v30)
//     --psparse-off   partite subtrees: no sparse-complement mode (test option)
//     --pstatic       partite subtrees: static class order, highest class index first (test option)
//     --pstatic-try N partite subtree at the root: static order for N nodes first (default 1000, 0 off)
//     --input-seed    iterated greedy also from the input order when its greedy beats degeneracy (on;
//                     --input-seed-off)
//     --csp-gap-rel R root CSP finder gap up to max(--csp-gap, R x best) (default 0.1; v26: 0.05)
//     --csp-gap G     root CSP finder: colour count k with best+1 < k <= best + max(G, 0.05 best):
//                     probe for a k-clique (default 4; --csp-gap-off disables the finder)
//     --tabucol T     colouring improvement, at most T s (default 2; 0 = off) when best+1 < colours <=
//                     best + max(G, 0.1 best): iterated greedy from random orders, then TabuCol;
//                     aims at best+1 colours (root CSP)
//     --finder-share F root CSP finder probe: max(--race T, F x time limit) s (default 0.2; 60 s
//                     without a time limit)
//     --finder-extend-off  no extension of the finder's budget after a proof of "none" (v31: the
//                     next slack step gets at least the time the proof took)
//     --race-mis T    racing gets a third order: sequential maximum independent sets (as CliSAT's
//                     COLOR order; own code, T s budget, default 2; 0 = off). --order-mis T: that
//                     order replaces the colour order (test option); --map FILE: order from a file
//     --race-fork     racing probes run as forked processes, stopped/resumed (one at a time): round-
//                     robin slices, the winner continues without restart (default on; --race-fork-off)
//     --kernel D      complement average degree <= D (default 64; 0 or --kernel-off: off): independent-
//                     set reductions on the complement (degree <= 2 incl. folding, unconfined vertices,
//                     LP/Nemhauser-Trotter), the search runs on the kernel (if it removed >= 1 % of the
//                     vertices), the clique is lifted
//     --nodekern D    at search nodes whose candidate set's complement has average degree <= D: the same
//                     reductions; gained + kernel size bound the node, a kernel of <= --nk-max vertices
//                     (default 64) is solved exactly by branch and reduce (mis.cpp) and closes the node;
//                     --nk-mode 1 (default): off after 2000 tries with < 10 % closed, 2: never off,
//                     3: only at nodes predicted heavy (--gate), never off
//     --prestart B    root CSP finder with restarts: runs of B * luby(i) partite nodes, random ties
//                     and perturbed value order from the 2nd run (default 50; 0 = one run)
//     --ortho R       class families (v26, default 2; 0 = off): when every vertex's non-neighbourhood is a
//                     disjoint union of cliques of the complement (CSP microstructure: quasigroups,
//                     sudoku), the maximal independent sets fall into families that each partition V;
//                     the root CSP adds them as colourings, propagated by bipartite matching (Regin's
//                     all-different rule); R > 0 with --ortho-time T > 0 also seeks R orthogonal colourings
//     --pmatch        the families' matching also in every partite subtree (v26 default; --pmatch-off)
//     --csp-slack S   root CSP finder: after "no k-clique" retry k-1 with the same colourings, down to S
//                     unused classes (v26 default 2; 0 = off)
//     --sym-cap       stop computing automorphism groups once nauty took > 10 % of the time (and > 5 s)
//                     (v26 default; --sym-cap-off)
//     --sym-re R      after a branching vertex and its orbit are finished, recompute the orbits on the
//                     remaining candidate set (at most R times per node where a group was computed; 0 = off)
//     --heur-drop     test option: incumbent one below the heuristic's clique
//     --race-pscale F partite probes' predicted times are divided by F (default 2: the node-based
//                     estimate overrates partite runs by a median factor ~2.4, bench/run_estbias.sh)
//     --race-fl       also race failed literals 0 / 2 (4 probes)
//     --satrelax      MaxSAT step with relaxation: conflicting classes get a z literal and stay usable
//                     (Li, Jiang, Xu, LION 2015) instead of being marked used
//     --race-part     also race the preferred order without partite subtrees (one extra probe;
//                     default on since v11; --race-part-off disables it)
//     --cratio X      compact when |P| <= X * |V(working graph)|   (default 0.5)
//     --htime X       time budget of the dynamic greedy heuristic (default 0.5 s)
//     --eta-beta B    progress estimate: child weight B^(bound gap) (1 = uniform)
//     --lstime X      time budget of the k-fixed tabu search (default 1 s, 0 = off)
//
// Output: comment lines "c ...", a status line "s ...", the clique "v ...", and one
// machine-readable line "r <status> <size> <seconds> <nodes>".
#include "cl2.h"
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/prctl.h>
#include <time.h>
#include <algorithm>
#include <math.h>

double t0;
int kmode, K;
double tlimit;
int opt_etaeval = 0;
double opt_tabucol = 2, opt_gate = 1000, opt_race = 3, opt_pscale = 2, opt_pbdens = 0.8, opt_plsearch = 20;   // v17: partition bound from density 0.8
int opt_racefl = 0;
int opt_hig = -1, opt_hfl = -1, opt_hzgap = -1, opt_hfilter = 0, opt_hsort = 1, opt_hsel = 0, opt_sym = 2;
int opt_prestart = 50, rootcsp_restarts = 0;   // v22: finder restarts (base nodes; 0 = off)
int rootcsp_slack = 0, opt_cspslack = 2;   // v26: --csp-slack S: finder down to S unused classes
int opt_ortho = 2;   // v26: --ortho R: class families (+ R orthogonal colourings) for the root CSP, matching
double opt_orthot = 0;   // v26: --ortho-time T: budget per orthogonal colouring (0: none sought)
int opt_pmatch = 1;   // v26: matching with the class families in partite subtrees (--pmatch-off)
int opt_symcap = 1;   // v26: nauty time <= 10 % of the elapsed time (--sym-cap-off)
int opt_fextend = 1;           // v31: slack step of the finder gets at least the previous proof's time
int opt_ilsmode = 0;           // v32: --ils-mode 1: NuMVC on the complement instead of the ILS
double opt_ils = 0;            // --ils T: complement ILS / NuMVC budget (sparse complements only; off: no measured gain)
double deg_cv, opt_seqcv = 0.08;   // v32: --root-seq-auto: sequential root (degeneracy probes) iff degree cv >= opt_seqcv
double opt_fshare = 0.2;   // v22: finder probe share of the time limit (v29: 0.2, was 0.1)
int opt_inseed = 1;   // v27: --input-seed / --input-seed-off
double opt_cspgaprel = 0.1;   // v27: --csp-gap-rel (v16-v26: 0.05)
int opt_racerev = 0, opt_racefork = 1;   // v24 default: racing probes as stopped/resumed processes (--race-fork-off)
const char *opt_mapfile = 0;   // test option --map FILE
double opt_misorder = 0;   // --order-mis T: colour order from sequential maximum independent sets (T s)
long long opt_misnodes = 20000;
double opt_racepre = 0;   // --race-pre T0: short pre-round of all racing configurations
double opt_racemis = 2;   // v23 default; --race-mis T (0 = off): sequential-independent-set order as a third racing order
int opt_pflmode = 0, opt_racepart = 1, opt_satrelax = 0, opt_rootcsp = 4, opt_heurdrop = 0, opt_pwdeg = 0, opt_pval = 1, opt_cspgap = 4, opt_rdom = 0;   // v11: --race-part on; v13: root CSP on; v14: --pval on
int opt_partite = 2, opt_pfl = -1, opt_pedge = 0, opt_pslack = 0, opt_noheur = 0, opt_dom = 0, opt_pbound = 1;   // v10 defaults
int opt_rootseq = 4, opt_fdepth = 0, opt_order = 2, opt_corder = -1, opt_zgap = -1, opt_rcmode = 1, opt_fl = 2, opt_flsize = 3;
int opt_recolour = 1, opt_sat = 1, opt_compact = 1, opt_preproc = 1, opt_verbose = 0;
double opt_cratio = 0.5, opt_htime = 0.5, opt_prog = 30, opt_lstime = 1.0, opt_beta = 1.0;

void die(const char *msg)
{
  fprintf(stderr, "cl2: error: %s\n", msg);
  printf("s ERROR %s\n", msg);
  exit(2);
}

double now()
{
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + 1e-9 * ts.tv_nsec;
}

static void usage()
{
  fprintf(stderr,
    "usage: cl2 [options] graph.clq        (DIMACS ASCII or binary)\n"
    "  -k K              k-clique mode: find a clique of size >= K or prove there is none\n"
    "  -t SECS           time limit; the best clique found so far is reported\n"
    "  -p SECS           progress line with estimated completion every SECS s (default 30, 0 off)\n"
    "  -v                report every new incumbent\n"
    "  -o FILE           also write the clique (1-based ids) to FILE\n"
    "  --order deg|col|auto   initial order (default auto)      --corder N  class order (1)\n"
    "  --fl N            failed-literal tests per vertex (2)    --flsize S  max class size (3)\n"
    "  --no-sat --no-recolour --no-compact --no-preproc --heur-only\n"
    "  --root-seq --rcmode M --zgap G --filter-depth D --cratio X --htime X   (see main.cpp)\n");
  exit(1);
}

// independent check of the reported clique against the input matrix
static int verify(const int *c, int sz)
{
  for (int i = 0; i < sz; ++i) {
    if (c[i] < 0 || c[i] >= N0) return 0;
    for (int j = i + 1; j < sz; ++j)
      if (c[i] == c[j] || !BTST(A0 + (size_t)c[i] * W0, c[j])) return 0;
  }
  return 1;
}

// ---- working graph construction (used once, or once per racing probe) ----
static int *g_map_init;

// Colour-sorted order: vertices class by class of the iterated-greedy colouring cmap
// (greedy over cmap reproduces its classes); classes regrouped by size per --corder.
static int *make_colour_map(const int *cmap)
{
  int *map = (int *)malloc(sizeof(int) * (N0 + 1));
  if (!opt_corder) { memcpy(map, cmap, sizeof(int) * N0); return map; }
  int *cl = (int *)malloc(sizeof(int) * (N0 + 1)), *cs = (int *)calloc(N0 + 1, sizeof(int));
  word *cb = (word *)malloc(sizeof(word) * (size_t)(N0 + 1) * W0);
  int k = 0;
  for (int i = 0; i < N0; ++i) {
    int v = cmap[i], c = 0; const word *r = A0 + (size_t)v * W0;
    while (c < k && !bs_and_empty(cb + (size_t)c * W0, r, W0)) ++c;
    if (c == k) bs_zero(cb + (size_t)k++ * W0, W0);
    BSET(cb + (size_t)c * W0, v); cl[v] = c; ++cs[c];
  }
  int *cord = (int *)malloc(sizeof(int) * (k + 1)), *st = (int *)malloc(sizeof(int) * (k + 1));
  for (int c = 0; c < k; ++c) cord[c] = c;
  for (int a = 1; a < k; ++a) {              // stable insertion sort by size
    int x = cord[a], b = a - 1;
    while (b >= 0 && (opt_corder == 1 ? cs[cord[b]] < cs[x] : cs[cord[b]] > cs[x])) { cord[b + 1] = cord[b]; --b; }
    cord[b + 1] = x;
  }
  int pos = 0;
  for (int a = 0; a < k; ++a) { st[cord[a]] = pos; pos += cs[cord[a]]; }
  for (int i = 0; i < N0; ++i) map[st[cl[cmap[i]]]++] = cmap[i];
  free(cl); free(cs); free(cb); free(cord); free(st);
  return map;
}

// Working graph = whole input graph renumbered by map.
static void build_initial(const int *map)
{
  static word *G1 = 0;
  if (!G1) { G1 = (word *)malloc(sizeof(word) * (size_t)(N0 + 1) * W0); g_map_init = (int *)malloc(sizeof(int) * (N0 + 1)); }
  memcpy(g_map_init, map, sizeof(int) * N0);
  permute_graph(A0, N0, W0, g_map_init, N0, G1, W0);
  set_working(G1, N0, g_map_init);
}

// Preprocessing of the working graph for clique size target; the survivors keep the colour-sorted
// order (opt_order 1) or are put in degeneracy order.  Returns the number of vertices left.
static int reduce_working(int target, double *tpre, int *npre)
{
  int n2 = GN;
  if (!opt_preproc) return n2;
  double tp = now();
  word *alive = (word *)malloc(sizeof(word) * GW);
  n2 = preprocess(target, alive);
  if (n2 < GN) {
    int *list = (int *)malloc(sizeof(int) * (n2 + 1));
    if (opt_order == 1) {
      int j = 0;
      for (int v = 0; v < GN; ++v) if (BTST(alive, v)) list[j++] = v;
    } else degeneracy_order(G, GN, GW, alive, list, n2);
    int W2 = WORDS(n2) > 0 ? WORDS(n2) : 1;
    word *G2 = (word *)malloc(sizeof(word) * (size_t)(n2 + 1) * W2);
    permute_graph(G, GN, GW, list, n2, G2, W2);
    int *map2 = (int *)malloc(sizeof(int) * (n2 + 1));
    for (int j = 0; j < n2; ++j) map2[j] = GMAP[list[j]];
    set_working(G2, n2, map2);
    free(list);
  }
  free(alive);
  *tpre += now() - tp;
  *npre = n2;
  printf("c preprocessing for clique size %d: %d of %d vertices remain  (%.3f s)\n", target, n2, N0, now() - tp);
  return n2;
}

// Root transversal CSP on the colour-sorted working graph, until deadline (0: none).
// Returns -1 not applicable, 1 settled, 0 interrupted (last_share: progress estimate).
// target: clique size asked (best+1, or the colour count k > best+1: "finder" -- the incumbent
// is set to target-1 meanwhile, as in k mode, and restored when no target-clique was found).
static int run_rootcsp(const int *map_col, double deadline, double *tpre, int *npre, int target)
{
  int hb = best;
  best = target - 1;
  build_initial(map_col);
  int save = opt_order; opt_order = 1;
  int n2 = reduce_working(best + 1, tpre, npre);
  opt_order = save;
  int r = 1;
  if (n2 > 0) {
    search_init();
    tdeadline = deadline;
    r = !search_rootcsp(opt_rootcsp, 1.0) ? -1 : stopflag == 1 ? 0 : 1;
  }
  if (best < target) best = hb;
  return r;
}

int main(int argc, char **argv)
{
  const char *fname = 0, *oname = 0;
  int heur_only = 0;
  for (int i = 1; i < argc; ++i) {
    const char *a = argv[i];
    if (!strcmp(a, "-k") && i + 1 < argc) { kmode = 1; K = atoi(argv[++i]); }
    else if (!strcmp(a, "-t") && i + 1 < argc) tlimit = atof(argv[++i]);
    else if (!strcmp(a, "-o") && i + 1 < argc) oname = argv[++i];
    else if (!strcmp(a, "-p") && i + 1 < argc) opt_prog = atof(argv[++i]);
    else if (!strcmp(a, "-v")) opt_verbose = 1;
    else if (!strcmp(a, "--no-sat")) opt_sat = 0;
    else if (!strcmp(a, "--root-colour")) opt_rootseq = 0;
    else if (!strcmp(a, "--root-seq")) opt_rootseq = 1;
    else if (!strcmp(a, "--root-seq-deg")) opt_rootseq = 3;
    else if (!strcmp(a, "--root-seq-auto")) opt_rootseq = 4;
    else if (!strcmp(a, "--seq-cv") && i + 1 < argc) opt_seqcv = atof(argv[++i]);
    else if (!strcmp(a, "--root-doll")) opt_rootseq = 2;
    else if (!strcmp(a, "--doll-rev")) opt_dollrev = 1;
    else if (!strcmp(a, "--order") && i + 1 < argc) {
      ++i; opt_order = !strcmp(argv[i], "col") ? 1 : !strcmp(argv[i], "deg") ? 0 : 2;
    }
    else if (!strcmp(a, "--corder") && i + 1 < argc) opt_corder = atoi(argv[++i]);
    else if (!strcmp(a, "--zgap") && i + 1 < argc) opt_zgap = atoi(argv[++i]);
    else if (!strcmp(a, "--partite") && i + 1 < argc) opt_partite = atoi(argv[++i]);
    else if (!strcmp(a, "--pfl") && i + 1 < argc) opt_pfl = atoi(argv[++i]);
    else if (!strcmp(a, "--pflmode") && i + 1 < argc) opt_pflmode = atoi(argv[++i]);
    else if (!strcmp(a, "--race-part")) opt_racepart = 1;
    else if (!strcmp(a, "--race-part-off")) opt_racepart = 0;
    else if (!strcmp(a, "--satrelax")) opt_satrelax = 1;
    else if (!strcmp(a, "--pedge") && i + 1 < argc) opt_pedge = atoi(argv[++i]);
    else if (!strcmp(a, "--pslack") && i + 1 < argc) opt_pslack = atoi(argv[++i]);
    else if (!strcmp(a, "--no-heur")) opt_noheur = 1;
    else if (!strcmp(a, "--dom") && i + 1 < argc) opt_dom = atoi(argv[++i]);
    else if (!strcmp(a, "--mhit") && i + 1 < argc) opt_mhit = atoi(argv[++i]);
    else if (!strcmp(a, "--mhcap") && i + 1 < argc) opt_mhcap = atoi(argv[++i]);
    else if (!strcmp(a, "--pnogood")) opt_pnogood = 1;
    else if (!strcmp(a, "--pnogood2")) opt_pnogood = 2;
    else if (!strcmp(a, "--pnogood-off")) opt_pnogood = 0;
    else if (!strcmp(a, "--pcol") && i + 1 < argc) opt_pcol = atoi(argv[++i]);
    else if (!strcmp(a, "--pgeom") && i + 1 < argc) opt_pgeom = atof(argv[++i]);
    else if (!strcmp(a, "--altcol") && i + 1 < argc) opt_altcol = atoi(argv[++i]);
    else if (!strcmp(a, "--iso-stat") && i + 2 < argc) { opt_isolo = atoi(argv[++i]); opt_isohi = atoi(argv[++i]); }
    else if (!strcmp(a, "--dump-nodes") && i + 2 < argc) { dump_fp = fopen(argv[++i], "w"); opt_dumpevery = atoi(argv[++i]); }
    else if (!strcmp(a, "--pbound") && i + 1 < argc) opt_pbound = atoi(argv[++i]);
    else if (!strcmp(a, "--rcmode") && i + 1 < argc) opt_rcmode = atoi(argv[++i]);
    else if (!strcmp(a, "--fl") && i + 1 < argc) opt_fl = atoi(argv[++i]);
    else if (!strcmp(a, "--flsize") && i + 1 < argc) opt_flsize = atoi(argv[++i]);
    else if (!strcmp(a, "--filter-depth") && i + 1 < argc) opt_fdepth = atoi(argv[++i]);
    else if (!strcmp(a, "--no-recolour")) opt_recolour = 0;
    else if (!strcmp(a, "--no-compact")) opt_compact = 0;
    else if (!strcmp(a, "--no-preproc")) opt_preproc = 0;
    else if (!strcmp(a, "--heur-only")) heur_only = 1;
    else if (!strcmp(a, "--cratio") && i + 1 < argc) opt_cratio = atof(argv[++i]);
    else if (!strcmp(a, "--htime") && i + 1 < argc) opt_htime = atof(argv[++i]);
    else if (!strcmp(a, "--lstime") && i + 1 < argc) opt_lstime = atof(argv[++i]);
    else if (!strcmp(a, "--ils") && i + 1 < argc) opt_ils = atof(argv[++i]);
    else if (!strcmp(a, "--ils-dmax") && i + 1 < argc) opt_ils_dmax = atoi(argv[++i]);
    else if (!strcmp(a, "--ils-slack") && i + 1 < argc) opt_ils_slack = atoi(argv[++i]);
    else if (!strcmp(a, "--ils-near") && i + 1 < argc) opt_ils_near = atoi(argv[++i]);
    else if (!strcmp(a, "--ils-mode") && i + 1 < argc) opt_ilsmode = atoi(argv[++i]);
    else if (!strcmp(a, "--eta-beta") && i + 1 < argc) opt_beta = atof(argv[++i]);
    else if (!strcmp(a, "--eta-eval")) opt_etaeval = 1;
    else if (!strcmp(a, "--gate") && i + 1 < argc) opt_gate = atof(argv[++i]);
    else if (!strcmp(a, "--heavy-ig") && i + 1 < argc) opt_hig = atoi(argv[++i]);
    else if (!strcmp(a, "--heavy-fl") && i + 1 < argc) opt_hfl = atoi(argv[++i]);
    else if (!strcmp(a, "--heavy-zgap") && i + 1 < argc) opt_hzgap = atoi(argv[++i]);
    else if (!strcmp(a, "--heavy-filter")) opt_hfilter = 1;
    else if (!strcmp(a, "--heavy-sort") && i + 1 < argc) opt_hsort = atoi(argv[++i]);
    else if (!strcmp(a, "--heavy-select")) opt_hsel = 1;
    else if (!strcmp(a, "--no-select")) opt_hsel = 0;
    else if (!strcmp(a, "--sym") && i + 1 < argc) opt_sym = atoi(argv[++i]);
    else if (!strcmp(a, "--race") && i + 1 < argc) opt_race = atof(argv[++i]);
    else if (!strcmp(a, "--race-fl")) opt_racefl = 1;
    else if (!strcmp(a, "--heur-drop")) opt_heurdrop = 1;
    else if (!strcmp(a, "--pwdeg")) opt_pwdeg = 1;
    else if (!strcmp(a, "--pold")) opt_pold = 1;
    else if (!strcmp(a, "--ppre-off")) opt_ppre = 0;
    else if (!strcmp(a, "--ppre") && i + 1 < argc) opt_ppre = atoi(argv[++i]);
    else if (!strcmp(a, "--psparse-off")) opt_psparse_off = 1;
    else if (!strcmp(a, "--pstatic")) opt_pstatic = 1;
    else if (!strcmp(a, "--ptie")) opt_pstatic = 2;
    else if (!strcmp(a, "--pstatic-try") && i + 1 < argc) opt_ptry = atoi(argv[++i]);
    else if (!strcmp(a, "--input-seed")) opt_inseed = 1;
    else if (!strcmp(a, "--input-seed-off")) opt_inseed = 0;
    else if (!strcmp(a, "--csp-gap-rel") && i + 1 < argc) opt_cspgaprel = atof(argv[++i]);
    else if (!strcmp(a, "--pval")) opt_pval = 1;
    else if (!strcmp(a, "--rdom")) opt_rdom = 1;
    else if (!strcmp(a, "--plsearch") && i + 1 < argc) opt_plsearch = atof(argv[++i]);
    else if (!strcmp(a, "--pbound-dens") && i + 1 < argc) opt_pbdens = atof(argv[++i]);
    else if (!strcmp(a, "--rdom-off")) opt_rdom = 0;
    else if (!strcmp(a, "--csp-gap") && i + 1 < argc) opt_cspgap = atoi(argv[++i]);
    else if (!strcmp(a, "--csp-gap-off")) opt_cspgap = -1;
    else if (!strcmp(a, "--tabucol") && i + 1 < argc) opt_tabucol = atof(argv[++i]);
    else if (!strcmp(a, "--prestart") && i + 1 < argc) opt_prestart = atoi(argv[++i]);
    else if (!strcmp(a, "--race-rev")) opt_racerev = 1;
    else if (!strcmp(a, "--map") && i + 1 < argc) opt_mapfile = argv[++i];
    else if (!strcmp(a, "--order-mis") && i + 1 < argc) opt_misorder = atof(argv[++i]);
    else if (!strcmp(a, "--race-mis") && i + 1 < argc) opt_racemis = atof(argv[++i]);
    else if (!strcmp(a, "--race-pre") && i + 1 < argc) opt_racepre = atof(argv[++i]);
    else if (!strcmp(a, "--race-fork")) opt_racefork = 1;
    else if (!strcmp(a, "--race-fork-off")) opt_racefork = 0;
    else if (!strcmp(a, "--kernel") && i + 1 < argc) opt_kernel = atoi(argv[++i]);
    else if (!strcmp(a, "--kernel-off")) opt_kernel = 0;
    else if (!strcmp(a, "--nodekern") && i + 1 < argc) opt_nodekern = atoi(argv[++i]);
    else if (!strcmp(a, "--nk-max") && i + 1 < argc) opt_nkmax = atoi(argv[++i]);
    else if (!strcmp(a, "--nk-mode") && i + 1 < argc) opt_nkmode = atoi(argv[++i]);
    else if (!strcmp(a, "--mis-nodes") && i + 1 < argc) opt_misnodes = atoll(argv[++i]);
    else if (!strcmp(a, "--finder-share") && i + 1 < argc) opt_fshare = atof(argv[++i]);
    else if (!strcmp(a, "--finder-extend-off")) opt_fextend = 0;
    else if (!strcmp(a, "--pval-off")) opt_pval = 0;
    else if (!strcmp(a, "--pwdeg-off")) opt_pwdeg = 0;
    else if (!strcmp(a, "--rootcsp") && i + 1 < argc) opt_rootcsp = atoi(argv[++i]);
    else if (!strcmp(a, "--ortho") && i + 1 < argc) opt_ortho = atoi(argv[++i]);
    else if (!strcmp(a, "--sym-cap")) opt_symcap = 1;
    else if (!strcmp(a, "--sym-cap-off")) opt_symcap = 0;
    else if (!strcmp(a, "--sym-re") && i + 1 < argc) opt_symre = atoi(argv[++i]);
    else if (!strcmp(a, "--pmatch")) opt_pmatch = 1;
    else if (!strcmp(a, "--pmatch-off")) opt_pmatch = 0;
    else if (!strcmp(a, "--csp-slack") && i + 1 < argc) opt_cspslack = atoi(argv[++i]);
    else if (!strcmp(a, "--ortho-time") && i + 1 < argc) opt_orthot = atof(argv[++i]);
    else if (!strcmp(a, "--race-pscale") && i + 1 < argc) opt_pscale = atof(argv[++i]);
    else if (a[0] == '-') usage();
    else if (!fname) fname = a;
    else usage();
  }
  if (!fname) usage();
  if (kmode && K < 1) die("k must be >= 1");

  double tread = 0, torder = 0, theur = 0, tpre = 0, tsearch = 0;
  int npre = -1;
  setvbuf(stdout, 0, _IOLBF, 0);             // line-buffered: logs of killed runs stay complete
  t0 = now();
  read_dimacs(fname);
  tread = now() - t0;
  printf("c cl2  file %s\nc graph n=%d m=%lld density=%.4f  read %.3f s\n", fname, N0, M0,
         N0 > 1 ? 2.0 * M0 / ((double)N0 * (N0 - 1)) : 0.0, now() - t0);
  if (kmode) printf("c k-clique mode, k=%d\n", K);
  kernel_reduce();                                  // sparse complement: solve its kernel instead
  int K_in = K;
  if (kn_on) {
    printf("c graph after the kernel: n=%d m=%lld (cliques gain %d vertices when lifted)\n", N0, M0, kn_forced);
    if (kmode) K = K > kn_forced ? K - kn_forced : 0;   // 0: the lifted empty clique already has k vertices
  }
  {                                                 // degree spread: --root-seq-auto uses it
    double sd = 0, mu = N0 > 0 ? 2.0 * M0 / N0 : 0;
    for (int v = 0; v < N0; ++v) { double d = bs_count(A0 + (size_t)v * W0, W0) - mu; sd += d * d; }
    deg_cv = N0 > 0 && mu > 0 ? sqrt(sd / N0) / mu : 0;
    if (opt_rootseq == 4) printf("c degree spread: cv %.3f -> sequential root %s\n", deg_cv, deg_cv >= opt_seqcv ? "with the degeneracy order" : "off");
  }

  // scratch shared by the modules (sized for the input graph, the largest working graph)
  cU = (word *)malloc(sizeof(word) * W0);
  cQ = (word *)malloc(sizeof(word) * W0);
  cZ = (word *)malloc(sizeof(word) * W0);
  cls = (word *)malloc(sizeof(word) * (size_t)(N0 + 1) * W0);
  cls2 = (word *)malloc(sizeof(word) * (size_t)(N0 + 1) * W0);
  bestC = (int *)malloc(sizeof(int) * (N0 + 1));
  C = (int *)malloc(sizeof(int) * (N0 + 1));
  sat_init(N0);

  // ---- vertex orders: degeneracy order always; colour-sorted order when chosen or raced
  double tord0 = now();
  word *mask = (word *)calloc(W0, sizeof(word));
  for (int v = 0; v < N0; ++v) BSET(mask, v);
  int *map_deg = (int *)malloc(sizeof(int) * (N0 + 1));
  degeneracy_order(A0, N0, W0, mask, map_deg, N0);
  int nc_deg = 0, nc_ig = 0, in_nc = 0, *in_raw = 0;   // in_*: colouring from the input order (--input-seed)
  int *cmap_raw = (int *)malloc(sizeof(int) * (N0 + 1));
  if (N0 > 0) {                              // colour counts: diagnostic + order selection
    nc_ig = colour_order(A0, N0, W0, map_deg, cmap_raw, 1000, 1.0, &nc_deg);
    // kept aside: used only if it still beats the colouring after the improvement stage (ehi-90-315-40:
    // 315 vs 317 colours before TabuCol, which reaches 315 too, but as the search order 35 -> 11628 nodes)
    if (opt_inseed) {                        // the input order as a further start: generators often
      int *idm = (int *)malloc(sizeof(int) * (N0 + 1));   // number structure (aim: clause by clause)
      for (int i = 0; i < N0; ++i) idm[i] = i;
      int nin = greedy_count(A0, N0, W0, idm);   // one greedy pass; iterated only if it beats degeneracy
      if (nin < nc_deg) {
        int *o2 = (int *)malloc(sizeof(int) * (N0 + 1)), nf = 0;
        int c2 = colour_order(A0, N0, W0, idm, o2, 1000, 1.0, &nf);
        printf("c colouring: greedy in input order %d colours, iterated greedy from it %d colours\n", nin, c2);
        if (c2 < nc_ig) { in_nc = c2; in_raw = o2; } else free(o2);
      }
      free(idm);
    }
    printf("c colouring: greedy in degeneracy order %d colours, iterated greedy %d colours\n", nc_deg, nc_ig);
  }
  if (opt_order == 2) {
    opt_order = nc_ig > 0 && nc_deg >= 1.35 * nc_ig ? 1 : 0;
    printf("c order auto: %s (ratio %.2f, threshold 1.35)\n", opt_order ? "colour-sorted" : "degeneracy",
           nc_ig > 0 ? (double)nc_deg / nc_ig : 0.0);
  }
  if (opt_corder < 0) opt_corder = 1;
  int *map_col = 0;
  if ((opt_order == 1 || opt_race > 0) && N0 > 0) {
    map_col = make_colour_map(cmap_raw);
    printf("c order: colour-sorted order prepared, %d colours (iterated greedy)\n", nc_ig);
  }
  int mis_used = 0;
  if (opt_misorder > 0 && map_col && N0 > 0) {  // colour order = sequential maximum independent sets
    double tm0 = now();
    int *mm = (int *)malloc(sizeof(int) * (N0 + 1)), nex = 0;
    int km = mis_order(A0, N0, W0, mm, opt_misnodes, opt_misorder, &nex);
    if (km > 0) { memcpy(map_col, mm, sizeof(int) * N0); mis_used = 1; }
    free(mm);
    printf("c order: sequential independent sets: %d classes, %d exact (%.3f s)%s\n", km, nex, now() - tm0,
           km > 0 ? ", used as colour order" : ", budget exceeded, not used");
  }
  int *map_mis = 0;                            // --race-mis: a third racing order
  if (opt_racemis > 0 && opt_race > 0 && map_col && N0 > 0 && !mis_used) {
    double tm0 = now();
    int nex = 0;
    map_mis = (int *)malloc(sizeof(int) * (N0 + 1));
    int km = mis_order(A0, N0, W0, map_mis, opt_misnodes, opt_racemis, &nex);
    printf("c order: sequential independent sets: %d classes, %d exact (%.3f s)%s\n", km, nex, now() - tm0,
           km > 0 ? ", raced as a third order" : ", budget exceeded, not raced");
    if (km == 0) { free(map_mis); map_mis = 0; }
  }
  if (opt_mapfile && map_col) {                // test option: colour order read from a file
    FILE *mf = fopen(opt_mapfile, "r");
    for (int i = 0; mf && i < N0; ++i) if (fscanf(mf, "%d", &map_col[i]) != 1) { fprintf(stderr, "bad map\n"); exit(1); }
    if (mf) fclose(mf);
    printf("c order: colour order read from %s\n", opt_mapfile);
  }
  if ((opt_ortho > 0 || opt_pmatch) && N0 > 0) find_families();
  build_initial(opt_order == 1 ? map_col : map_deg);
  torder = now() - tord0;

  best = 0;
  double th = now();
  if (N0 > 0 && !opt_noheur) heuristic();
  if (N0 > 0 && !opt_noheur && opt_race > 0 && map_col && !(kmode && best >= K)) {
    // racing: the greedy heuristics depend on the vertex order; run them on the other order too
    build_initial(opt_order == 1 ? map_deg : map_col);
    heuristic();
    build_initial(opt_order == 1 ? map_col : map_deg);
  }
  printf("c heuristic: greedy clique %d  (%.3f s)\n", best, now() - th);
  if (N0 > 0 && !opt_noheur && !(kmode && best >= K)) {
    double tl0 = now();
    localsearch(opt_lstime, nc_ig > 0 ? nc_ig : N0);
    printf("c heuristic: tabu search clique %d  (%.3f s)\n", best, now() - tl0);
    if (opt_ils > 0 && !(kmode && best >= K)) {     // v32: ILS when the complement is sparse
      double ti0 = now(); int b0 = best;
      if (opt_ilsmode == 1) numvc_complement(opt_ils, nc_ig > 0 ? nc_ig : N0);
      else ils_complement(opt_ils, nc_ig > 0 ? nc_ig : N0);
      if (now() - ti0 > 0.001) printf("c heuristic: complement ILS clique %d (from %d, %.3f s)\n", best, b0, now() - ti0);
    }
  }
  if (opt_heurdrop && best > 0 && !kmode) --best;   // test option: incumbent one below the heuristic's
  theur = now() - th;
  printf("c heuristic: clique %d  (%.3f s)\n", best, theur);
  // colouring improvement: iterated greedy depends on the vertex order (a permuted sudoku: 87
  // colours instead of 81); when the colour bound is near the incumbent (gap <= max(G, 10 % of
  // best)), restarts from random orders and then TabuCol try to bring it down to best+1, where the
  // root CSP applies
  int tc_fail = 0;                           // colour count the improvement stage failed to reach
  if (opt_tabucol > 0 && !kmode && N0 > 0 && nc_ig > best + 1 && opt_cspgap >= 0 &&
      nc_ig <= best + (opt_cspgap > 0.1 * best ? opt_cspgap : 0.1 * best)) {
    double tt0 = now();
    int nc0 = nc_ig, *seq = (int *)malloc(sizeof(int) * (N0 + 1)), *out = (int *)malloc(sizeof(int) * (N0 + 1));
    // first iterated greedy from random start orders (half the budget), then TabuCol
    unsigned rs = 4711;
    int tries = 0;
    for (int i = 0; i < N0; ++i) seq[i] = i;
    while (nc_ig > best + 1 && now() - tt0 < 0.5 * opt_tabucol) {
      ++tries;
      for (int i = N0 - 1; i > 0; --i) {
        rs = rs * 1103515245u + 12345u;
        int j = (rs >> 8) % (i + 1), t = seq[i]; seq[i] = seq[j]; seq[j] = t;
      }
      int k = colour_order(A0, N0, W0, seq, out, 1000, 0.5 * opt_tabucol - (now() - tt0), 0);
      if (k < nc_ig) { nc_ig = k; memcpy(cmap_raw, out, sizeof(int) * N0); }
    }
    int nc1 = nc_ig;
    while (nc_ig > best + 1) {
      double rem = opt_tabucol - (now() - tt0);
      memcpy(seq, cmap_raw, sizeof(int) * N0);
      if (rem <= 0 || !colour_tabu(A0, N0, W0, seq, nc_ig - 1, rem, 1LL << 40)) break;
      memcpy(cmap_raw, seq, sizeof(int) * N0); --nc_ig;
    }
    if (nc_ig > best + 1) tc_fail = nc_ig - 1;
    free(seq); free(out);
    printf("c tabu colouring: %d -> restarts %d (%d tries) -> tabu %d colours (%.3f s)\n", nc0, nc1, tries, nc_ig, now() - tt0);
    if (nc_ig < nc0 && map_col && !mis_used && !opt_mapfile) {
      free(map_col); map_col = make_colour_map(cmap_raw);
      build_initial(opt_order == 1 ? map_col : map_deg);
    }
  }
  if (in_raw && in_nc < nc_ig) {             // the input-order colouring is still better: use it
    printf("c colouring: input-order colouring used (%d < %d colours)\n", in_nc, nc_ig);
    nc_ig = in_nc; memcpy(cmap_raw, in_raw, sizeof(int) * N0);
    if (map_col && !mis_used && !opt_mapfile) {
      free(map_col); map_col = make_colour_map(cmap_raw);
      build_initial(opt_order == 1 ? map_col : map_deg);
    }
  }
  free(in_raw); in_raw = 0;
  // colouring certificate: omega <= iterated-greedy colour count
  int certified = !kmode && nc_ig > 0 && best >= nc_ig;
  int knone = kmode && nc_ig > 0 && K > nc_ig && best < K;
  if (certified || knone)
    printf("c colouring certificate: omega <= %d %s\n", nc_ig, certified ? "= clique found, optimal" : "< k, no k-clique");
  if (opt_pbound && !certified && !knone && !(kmode && best >= K) && N0 > 0) {
    int pb = partition_bound(2.0, kmode ? K - 1 : best);
    printf("c partition bound: omega <= %d (t=%d, %.3f s)\n", pb, st_pbt, st_pbtime);
    if (!kmode && best >= pb) { certified = 1; printf("c partition certificate: clique found, optimal\n"); }
    if (!kmode && !certified && opt_plsearch > 0 && partition_lsearch(opt_plsearch, best) && best >= pb) {
      certified = 1; printf("c partition certificate: clique of the bound's size found, optimal\n");
    }
    if (kmode && K > pb && best < K) { knone = 1; printf("c partition certificate: no k-clique\n"); }
  }

  int found = kmode && best >= K;
  int status_timeout = 0;
  double global_deadline = tlimit > 0 ? t0 + tlimit : 0;
  if (!found && !heur_only && N0 > 0 && !certified && !knone) {
    int hbest = best;
    double ts = now();
    int done = 0;                              // 1: the search question is settled
    // root transversal CSP (iterated-greedy colouring with best+1 classes): with racing it is a
    // probe (opt_race s) that competes on its predicted total like the other configurations
    double csp_pred = 1e300;
    int csp_ok = opt_rootcsp >= 0 && !kmode && map_col && nc_ig == best + 1;
    int nprobes = opt_race > 0 ? (map_col ? 2 : 1) * (opt_racefl ? 2 : 1) + (opt_racepart && opt_partite ? 1 : 0) + (map_mis ? 1 : 0) : 0;
    if (opt_rootcsp >= 0 && opt_cspgap >= 0 && !kmode && map_col && nc_ig > best + 1 && nc_ig <= best + (opt_cspgap > opt_cspgaprel * best ? opt_cspgap : opt_cspgaprel * best)) {
      // finder: is there a clique as large as the colouring bound?  One probe of max(opt_race,
      // finder share of the time limit) s (60 s without a limit): success means optimal at once,
      // and on the union every instance where the 3 s probe ended unfinished timed out anyway
      double fb = tlimit > 0 ? opt_fshare * tlimit : 60;
      if (fb < opt_race) fb = opt_race;
      double tc0 = now(), dl = opt_race > 0 ? tc0 + fb : global_deadline;
      if (global_deadline > 0 && (dl <= 0 || global_deadline < dl)) dl = global_deadline;
      int ncol = nc_ig, r;
      for (;;) {                                     // --csp-slack: after a "none" the next target
        int hb = best;                               // (one less) with the same colourings
        double tstep = now();
        rootcsp_restarts = 1; rootcsp_slack = ncol - nc_ig;
        r = run_rootcsp(map_col, dl, &tpre, &npre, nc_ig);
        rootcsp_restarts = 0; rootcsp_slack = 0;
        if (best >= nc_ig) done = 1;                   // clique of the bound's size: optimal
        else if (r == 1 && nc_ig - 1 == best) done = 1; // none, and best = bound - 1: optimal
        if (!done && global_deadline > 0 && now() >= global_deadline) { done = 1; status_timeout = 1; }
        printf("c root csp finder (clique size %d, incumbent %d%s): %s (%.3f s)\n", nc_ig, hb, ncol > nc_ig ? ", slack" : "",
               best >= nc_ig ? "found, optimal" : r == 1 ? "none exists" : r == 0 ? "probe ended" : "not applicable", now() - tc0);
        // a proof of "none" lowers the bound by one: the gap-1 CSP then applies to the next bound
        if (!done && r == 1) nc_ig -= 1;
        // v31 (--finder-extend): the next (slack) step gets at least the time this proof took
        // (geometric-50-20-d4-75-52 at 1800 s: 50 refuted after 346 s of the 360 s budget, the
        // 49-clique then needs 238 s); at most doubles the finder's share, only after long proofs
        if (!done && r == 1 && opt_fextend && dl > 0) {
          double need = now() + (now() - tstep);
          if (need > dl) dl = need;
          if (global_deadline > 0 && dl > global_deadline) dl = global_deadline;
        }
        if (done || r != 1 || ncol - nc_ig > opt_cspslack || nc_ig <= best + 1 || (dl > 0 && now() >= dl)) break;
      }
      csp_ok = !done && nc_ig == best + 1;
      // the improvement stage already sought best+1 colours (restarts + TabuCol) in vain: the root
      // CSP's own restarts would only repeat that search (ehi: 1 s each)
      if (csp_ok && tc_fail == nc_ig) { csp_ok = 0; printf("c root csp: skipped, no %d-colouring found before\n", nc_ig); }
    }
    if (csp_ok) {
      double tc0 = now(), dl = opt_race > 0 ? tc0 + opt_race : global_deadline;
      if (global_deadline > 0 && (dl <= 0 || global_deadline < dl)) dl = global_deadline;
      // the probe continues at its deadline if its predicted remaining time is below the racing
      // probes' cost (soft_budget); then it runs to the global deadline
      soft_continued = 0; soft_deadline = 0; soft_rival = 1e300; tglobal = global_deadline;
      soft_budget = nprobes * opt_race; race_scale = 1 / opt_pscale;
      int r = run_rootcsp(map_col, dl, &tpre, &npre, best + 1);
      soft_budget = 0; race_scale = 1;
      if (soft_continued) printf("c root csp: predicted to finish within the racing budget -> continued\n");
      if (r < 0) csp_ok = 0;
      else if (r == 1 || (global_deadline > 0 && now() >= global_deadline) || opt_race <= 0) {
        done = 1; status_timeout = r == 0;
      } else {
        csp_pred = last_share > 1e-12 ? (now() - tc0) / last_share / opt_pscale : 1e30;
      }
      printf("c root csp: %s (%.3f s)%s", r < 0 ? "not applicable" : r == 1 ? "settled" : done ? "interrupted" : "probe ended",
             now() - tc0, done || r < 0 ? "\n" : "");
      if (!done && r == 0) printf(", explored ~%.4g%%, predicted total %.4g s\n", 100 * last_share, csp_pred);
    }
    if (done) ;
    else if (opt_race > 0) {
      // ---- racing: probe each configuration, keep the one with least predicted total time
      // the configuration preferred by the ratio rule (opt_order) is probed last; if it is still the
      // best when its probe ends, it simply continues (no restart)
      int rorder[8], rfl[8], rpart[8], nconf = 0;
      int orders = map_col ? 2 : 1, fls = opt_racefl ? 2 : 1;
      int pref = opt_order, preffl = opt_fl;
      for (int oi = 0; oi < orders; ++oi) {
        int o = orders == 1 ? 0 : (oi == 0 ? 1 - pref : pref);
        for (int f = 0; f < fls; ++f) {
          int fl = opt_racefl ? 2 * f : opt_fl;
          if (opt_racefl && o == pref && fls == 2) fl = f == 0 ? 2 - preffl : preffl;  // preferred fl last
          rorder[nconf] = o; rfl[nconf] = fl; rpart[nconf] = opt_partite; ++nconf;
        }
      }
      if (opt_racepart && opt_partite && nconf > 0) {
        // --race-part: the preferred configuration also without partite subtrees, probed just
        // before it (the preferred one with partite subtrees stays last and may continue)
        rorder[nconf] = rorder[nconf - 1]; rfl[nconf] = rfl[nconf - 1]; rpart[nconf] = rpart[nconf - 1];
        rpart[nconf - 1] = 0; ++nconf;
      }
      if (map_mis && nconf < 8) {                     // --race-mis: probed first
        for (int c = nconf; c > 0; --c) { rorder[c] = rorder[c - 1]; rfl[c] = rfl[c - 1]; rpart[c] = rpart[c - 1]; }
        rorder[0] = 2; rfl[0] = opt_fl; rpart[0] = opt_partite; ++nconf;
      }
      if (opt_racerev)                                // --race-rev: preferred configuration first
        for (int a = 0, b = nconf - 1; a < b; ++a, --b) {
          int t = rorder[a]; rorder[a] = rorder[b]; rorder[b] = t;
          t = rfl[a]; rfl[a] = rfl[b]; rfl[b] = t;
          t = rpart[a]; rpart[a] = rpart[b]; rpart[b] = t;
        }
      double pred[8];
      int bestc = -1, fork_csp = 0;
      // --race-fork: every configuration runs in its own forked process; the controller stops and
      // resumes them (SIGSTOP/SIGCONT; one runs at a time), so a probe never restarts: round-robin
      // slices until each had opt_race s, then the predicted best simply continues.  A probe that
      // finishes ends the race; it prints the result (its total time counts from program start).
      int rf_child = 0;
      if (opt_racefork && !done && !kmode) {
        int pid[8], wfd[8], rfd[8], alive[8], nalive = 0;
        double used[8], pr[8], sh[8];
        const double sl[5] = {0.25, 0.25, 0.5, 1, 1};
        int finished = -1, winner = -1;
        for (int c = 0; c < nconf; ++c) { pid[c] = -1; alive[c] = 0; used[c] = 0; pr[c] = 1e300; sh[c] = 0; }
        for (int r = 0; r < 5 && finished < 0 && winner < 0 && !rf_child; ++r) {
          for (int c = 0; c < nconf && finished < 0 && !rf_child; ++c) {
            if (r > 0 && !alive[c]) continue;
            if (global_deadline > 0 && now() >= global_deadline) break;
            double tslice0 = now(), dl = tslice0 + sl[r] * opt_race / 3;
            if (r == 0) {
              int p1[2], p2[2];
              if (pipe(p1) || pipe(p2)) die("pipe");
              fflush(stdout);
              pid[c] = fork();
              if (pid[c] < 0) die("fork");
              if (pid[c] == 0) {                    // ---- child: probe c
                prctl(PR_SET_PDEATHSIG, SIGKILL);   // never outlive the controller (stopped or not)
                if (getppid() == 1) _exit(3);
                close(p1[0]); close(p2[1]);
                for (int d = 0; d < c; ++d) if (alive[d]) { close(wfd[d]); close(rfd[d]); }
                rf_mode = 1; rf_wfd = p1[1]; rf_rfd = p2[0];
                opt_order = rorder[c] ? 1 : 0; opt_fl = rfl[c]; opt_partite = rpart[c];
                build_initial(rorder[c] == 2 ? map_mis : rorder[c] ? map_col : map_deg);
                if (reduce_working(best + 1, &tpre, &npre) > 0) {
                  search_init();
                  // the first slice starts with the search: on large graphs the probe's set-up (working
                  // graph, preprocessing: 1.5-2.4 s on qcp-25-264-03) outlasted a 0.25 s slice, and the probe
                  // reported after ~0 s of search with a meaningless prediction that then won the race
                  tdeadline = now() + (dl - tslice0); if (global_deadline > 0 && tdeadline > global_deadline) tdeadline = global_deadline;
                  tglobal = global_deadline;
                  soft_deadline = 0; soft_budget = 0; soft_rival = 1e300;
                  race_scale = rpart[c] ? 1 / opt_pscale : 1;
                  search_root();
                  status_timeout = stopflag == 1;
                }
                RaceMsg m; m.type = 1; m.used = 0; m.share = 1; m.pred = 0; m.nodes = 0;
                if (write(rf_wfd, &m, sizeof m) != (ssize_t)sizeof m) _exit(3);
                rf_mode = 0; race_scale = 1;
                printf("c race (fork): probe %d (order %s, fl %d, partite %d) finished the search\n", c,
                       rorder[c] == 2 ? "indep-sets" : rorder[c] ? "colour" : "degeneracy", rfl[c], rpart[c]);
                rf_child = 1; done = 1;
                break;
              }
              close(p1[1]); close(p2[0]);
              rfd[c] = p1[0]; wfd[c] = p2[1]; alive[c] = 1; ++nalive;
            } else {
              if (write(wfd[c], &dl, sizeof dl) != (ssize_t)sizeof dl) { alive[c] = 0; --nalive; continue; }
              kill(pid[c], SIGCONT);
            }
            RaceMsg m;
            if (read(rfd[c], &m, sizeof m) != (ssize_t)sizeof m) {   // the probe died
              alive[c] = 0; --nalive; waitpid(pid[c], 0, 0); continue;
            }
            if (m.type == 1) { finished = c; break; }
            // the probe stops itself right after its report; resuming it before it has actually
            // stopped would lose the SIGCONT and leave it stopped for ever (seen with all processes
            // pinned to one core): wait until it is stopped
            int wst = 0;
            if (waitpid(pid[c], &wst, WUNTRACED) != pid[c] || !WIFSTOPPED(wst)) {
              alive[c] = 0; --nalive; continue;
            }
            used[c] = m.used; pr[c] = m.pred; sh[c] = m.share;
          }
          if (rf_child || finished >= 0 || nalive == 0) break;
          // commit early: the predicted best needs no more than the others' remaining probe time
          int b = -1;
          for (int c = 0; c < nconf; ++c) if (alive[c] && (b < 0 || pr[c] < pr[b])) b = c;
          double others = 0;
          for (int c = 0; c < nconf; ++c) if (alive[c] && c != b) others += opt_race - used[c] > 0 ? opt_race - used[c] : 0;
          if (b >= 0 && pr[b] < 1e29 && pr[b] - used[b] <= others && pr[b] < csp_pred) winner = b;
        }
        if (!rf_child) {
          for (int c = 0; c < nconf && finished < 0; ++c)   // (a finished probe is printing its result)
            if (alive[c])
              printf("c race (fork) probe %d: order %s, fl %d, partite %d: %.2f s, explored ~%.4g%%, predicted total %.4g s%s\n", c,
                     rorder[c] == 2 ? "indep-sets" : rorder[c] ? "colour" : "degeneracy", rfl[c], rpart[c], used[c], 100 * sh[c], pr[c],
                     "");
          if (finished < 0 && winner < 0 && nalive > 0)
            for (int c = 0; c < nconf; ++c) if (alive[c] && (winner < 0 || pr[c] < pr[winner])) winner = c;
          if (finished < 0 && winner >= 0 && csp_pred < pr[winner]) winner = -1;   // root CSP wins
          int go = finished >= 0 ? finished : winner;
          for (int c = 0; c < nconf; ++c)
            if (alive[c] && c != go) { kill(pid[c], SIGKILL); waitpid(pid[c], 0, 0); }
          if (go >= 0) {
            if (finished < 0) {
              printf("c race (fork) winner: probe %d continues\n", go);
              fflush(stdout);
              double dl = global_deadline;
              if (write(wfd[go], &dl, sizeof dl) == (ssize_t)sizeof dl) kill(pid[go], SIGCONT);
            }
            int st = 0;
            waitpid(pid[go], &st, 0);
            exit(WIFEXITED(st) ? WEXITSTATUS(st) : 1);
          }
          if (nalive > 0 || finished >= 0) {        // root CSP wins: as in the restart-based race
            for (int c = 0; c < nconf; ++c) pred[c] = pr[c];
            bestc = 0;
            for (int c = 0; c < nconf; ++c) if (pr[c] < pr[bestc]) bestc = c;
            fork_csp = 1;
          }
        }
      }
      // --race-pre T0: a short pre-round, every configuration T0 s; one that finishes ends the race
      // (most instances that some configuration solves in under a second then cost no full probes)
      for (int c = 0; c < nconf && !done && opt_racepre > 0; ++c) {
        opt_order = rorder[c] ? 1 : 0; opt_fl = rfl[c]; opt_partite = rpart[c];
        build_initial(rorder[c] == 2 ? map_mis : rorder[c] ? map_col : map_deg);
        int n2 = reduce_working(kmode ? K : best + 1, &tpre, &npre);
        if (n2 == 0) { done = 1; break; }
        if (kmode) best = K - 1;
        search_init();
        tdeadline = now() + opt_racepre;
        if (global_deadline > 0 && global_deadline < tdeadline) tdeadline = global_deadline;
        soft_continued = 0; soft_deadline = 0; soft_rival = 1e300; soft_budget = 0; race_scale = 1;
        tglobal = global_deadline;
        long long nb = nodes;
        search_root();
        if (kmode && stopflag != 2) best = hbest > best ? hbest : best;
        if (stopflag != 1) {
          printf("c race pre-round: probe %d (order %s, fl %d, partite %d) finished, %lld nodes\n",
                 c, rorder[c] == 2 ? "indep-sets" : rorder[c] ? "colour" : "degeneracy", rfl[c], rpart[c], nodes - nb);
          done = 1; break;
        }
        if (global_deadline > 0 && now() >= global_deadline) { status_timeout = 1; done = 1; break; }
      }
      for (int c = 0; c < nconf && !done && !fork_csp; ++c) {
        opt_order = rorder[c] ? 1 : 0; opt_fl = rfl[c]; opt_partite = rpart[c];
        build_initial(rorder[c] == 2 ? map_mis : rorder[c] ? map_col : map_deg);
        int n2 = reduce_working(kmode ? K : best + 1, &tpre, &npre);
        if (n2 == 0) { done = 1; break; }
        if (kmode) best = K - 1;
        search_init();
        double tp0 = now();
        tdeadline = tp0 + opt_race;
        if (global_deadline > 0 && global_deadline < tdeadline) tdeadline = global_deadline;
        long long nb = nodes;
        soft_continued = 0;
        soft_deadline = c == nconf - 1 && (bestc >= 0 || csp_pred < 1e300);  // last probe may continue if it is the best
        soft_rival = bestc >= 0 && pred[bestc] < csp_pred ? pred[bestc] : csp_pred;
        race_scale = rpart[c] ? 1 / opt_pscale : 1;
        soft_budget = (nconf - 1 - c) * opt_race;      // a probe nearly done goes on at once
        tglobal = global_deadline;
        search_root();
        soft_deadline = 0; race_scale = 1; soft_budget = 0;
        double tp = now() - tp0;
        if (soft_continued) {
          printf("c race: probe %d (order %s, fl %d, partite %d) %s at its deadline -> continued, %lld nodes\n",
                 c, rorder[c] == 2 ? "indep-sets" : rorder[c] ? "colour" : "degeneracy", rfl[c], rpart[c], c == nconf - 1 ? "predicted best" : "nearly done", nodes - nb);
          status_timeout = stopflag == 1;
          done = 1; break;
        }
        if (kmode && stopflag != 2) best = hbest > best ? hbest : best;
        if (stopflag != 1) { done = 1; break; }            // finished within the probe (or k found)
        if (global_deadline > 0 && now() >= global_deadline) { status_timeout = 1; done = 1; break; }
        pred[c] = last_share > 1e-12 ? (rpart[c] ? 1 / opt_pscale : 1) * tp / last_share : 1e30;
        printf("c race probe %d: order %s, fl %d, partite %d: %.2f s, %lld nodes, explored ~%.4g%%, predicted total %.4g s\n",
               c, rorder[c] == 2 ? "indep-sets" : rorder[c] ? "colour" : "degeneracy", rfl[c], rpart[c], tp, nodes - nb, 100 * last_share, pred[c]);
        if (bestc < 0 || pred[c] < pred[bestc]) bestc = c;
      }
      if (!done && csp_pred < (bestc >= 0 ? pred[bestc] : 1e300)) {
        printf("c race winner: root csp\n");
        int r = run_rootcsp(map_col, global_deadline, &tpre, &npre, best + 1);
        done = 1; status_timeout = r == 0;
      }
      if (!done) {
        opt_order = rorder[bestc] ? 1 : 0; opt_fl = rfl[bestc]; opt_partite = rpart[bestc];
        printf("c race winner: order %s, fl %d, partite %d\n", rorder[bestc] == 2 ? "indep-sets" : opt_order ? "colour" : "degeneracy", opt_fl, opt_partite);
        build_initial(rorder[bestc] == 2 ? map_mis : opt_order ? map_col : map_deg);
        int n2 = reduce_working(kmode ? K : best + 1, &tpre, &npre);
        if (n2 == 0) done = 1;
      }
    } else {
      // the root CSP may have left a working graph reduced for a larger clique size (finder)
      build_initial(opt_order == 1 ? map_col : map_deg);
      int n2 = reduce_working(kmode ? K : best + 1, &tpre, &npre);
      if (n2 == 0) done = 1;
    }
    if (!done) {
      if (kmode) best = K - 1;
      search_init();
      tdeadline = global_deadline;
      search_root();
      status_timeout = stopflag == 1;
    }
    tsearch = now() - ts;
    if (kmode) { found = stopflag == 2; if (!found) best = hbest; }
  }

  double ttot = now() - t0;
  const char *status;
  if (kmode) status = found ? "FOUND" : (status_timeout || heur_only ? "TIMEOUT" : "NONE");
  else status = status_timeout || heur_only ? "TIMEOUT" : "OPTIMUM";
  if (heur_only && !found) status = "HEURISTIC";

  if (kn_on) {                                      // lift to the input graph (reinstalled)
    int *lc;
    best = kernel_lift(bestC, best, &lc);
    free(bestC); bestC = lc; K = K_in;
  }
  if (!verify(bestC, best)) die("reported clique failed verification");
  std::sort(bestC, bestC + best);
  printf("s %s %d\n", status, best);
  printf("v");
  for (int i = 0; i < best; ++i) printf(" %d", bestC[i] + 1);
  printf("\n");
  printf("c ---------------------------------------------------------------- statistics\n");
  printf("c time      total %.3f s = read %.3f + order %.3f + heuristic %.3f + preproc %.3f + search %.3f\n",
         ttot, tread, torder, theur, tpre, tsearch);
  printf("c clique    size %d, found at %.3f s%s\n", best, best ? tbest - t0 : 0.0,
         kmode && !found ? " (heuristic; below k)" : "");
  if (npre >= 0) printf("c preproc   %d of %d vertices kept\n", npre, N0);
  printf("c tree      nodes %lld  branching nodes %lld  leaves %lld  max depth %d  %.0f nodes/s\n",
         nodes, st_branched, nodes - st_branched, st_maxdepth, tsearch > 0 ? nodes / tsearch : 0.0);
  printf("c sat       attempts %lld  absorbed %lld (%.1f%%), of these by failed literals %lld (%lld tests)\n",
         st_satcalls, st_absorbed, st_satcalls ? 100.0 * st_absorbed / st_satcalls : 0.0, st_flabs, st_fltests);
  printf("c recolour  attempts %lld  moved %lld (%.1f%%)\n", st_rcalls, st_recoloured,
         st_rcalls ? 100.0 * st_recoloured / st_rcalls : 0.0);
  printf("c compact   %lld subproblems relabelled\n", st_compact);
  printf("c filter    %lld candidates deleted at nodes of depth <= %d\n", st_filtered, opt_fdepth);
  if (opt_gate >= 0) printf("c gate      %lld heavy nodes (predicted subtree >= %g)\n", st_heavy, opt_gate);
  if (opt_sym) printf("c symmetry  %s: %lld group computations (%.3f s), %lld vertices pruned by orbits\n",
                      sym_available() ? "nauty" : "unavailable", st_symcalls, st_symtime, st_symdel);
  if (opt_hsel) printf("c select    standard %lld  sorted %lld  ig %lld  ig+sorted %lld\n", st_sel[0], st_sel[1], st_sel[2], st_sel[3]);
  printf("c coverage %lld passes, %lld candidates deleted (gap <= %d)\n", st_zcalls, st_zdel, opt_zgap);
  if (opt_partite) printf("c partite  %lld subtrees, %lld nodes, %lld deleted by AC, %lld by failed-vertex tests (%lld tests), %lld forced, %lld empty classes, %lld sparse-mode subtrees\n",
                         st_partite, st_pnodes, st_pdel, st_pfldel, st_pfltests, st_pforced, st_pfail, st_psparse);
  if (st_ptry) printf("c ptry      %lld static trials at the root, %lld not finished\n", st_ptry, st_ptryfail);
  if (st_dollprune) printf("c doll      %lld nodes pruned by the doll bound\n", st_dollprune);
  if (st_ppre) printf("c ppre      %lld partite subtrees failed in the sweep before the local layout\n", st_ppre);
  if (st_tnodes) printf("c root csp %lld nodes, %lld deleted by AC, %lld forced, %lld empty classes\n", st_tnodes, st_tdel, st_tforced, st_tfail);
  if (opt_pslack) printf("c pslack   %lld unused-class branches\n", st_punused);
  if (opt_dom) printf("c dominance %lld candidates removed\n", st_domdel);
  if (opt_symre) printf("c sym-re    %lld recomputations, %lld further vertices pruned by their orbits\n", st_symre, st_symdel2);
  if (opt_nodekern) printf("c nodekern %lld tries, %lld not sparse, %lld pruned by gained+kernel size, %lld solved exactly\n", st_nktry, st_nkskip, st_nkprune, st_nkexact);
  if (opt_altcol) printf("c altcol %lld tests, %lld nodes closed\n", st_alttry, st_altok);
  if (opt_isolo >= 0) printf("c iso-stat depths %d..%d: %lld canonical forms, %lld repeats, %.1f s\n", opt_isolo, opt_isohi, st_isocalls, st_isorep, st_isotime);
  if (opt_mhit)
    printf("c mhit children %lld pruned %lld with-singleton %lld avg-sets %.2f | branching nodes: live %lld min-pivot %lld pivot<live %lld\n",
           st_mhchild, st_mhprune, st_mhsing, st_mhchild ? (double)st_mhsets / st_mhchild : 0.0, st_mhlive, st_mhpiv, st_mhpivwin);
  if (opt_pedge) printf("c pedge    %lld passes, %lld edges deleted\n", st_pepasses, st_pedges);
  printf("r %s %d %.3f %lld\n", status, best, ttot, nodes);
  if (oname) {
    FILE *f = fopen(oname, "w");
    if (!f) die("cannot open output file");
    for (int i = 0; i < best; ++i) fprintf(f, "%d%c", bestC[i] + 1, i + 1 < best ? ' ' : '\n');
    fclose(f);
  }
  return 0;
}
