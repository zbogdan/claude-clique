// cl2.h -- globals and prototypes shared by all modules of the maximum clique program.
#ifndef CL2_H
#define CL2_H

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "bits.h"

// ---------------- input graph (original numbering, 0-based) ----------------
extern int N0, W0;          // vertices, words per row
extern long long M0;        // edges actually stored
extern word *A0;            // N0 x W0 adjacency matrix

// ---------------- working graph (the search runs on this; compaction swaps it) --------
extern int GN, GW;          // vertices, words per row
extern word *G;             // GN x GW adjacency matrix
extern int *GMAP;           // working index -> original vertex id

// ---------------- search state ----------------
extern int best;            // size of the incumbent clique
extern int *bestC;          // incumbent, original ids
extern int *C;              // current clique, original ids
extern long long nodes;
extern long long st_absorbed, st_recoloured, st_compact;   // statistics
extern long long st_satcalls, st_rcalls, st_branched, st_filtered, st_zdel, st_zcalls, st_fltests, st_flabs;
extern int st_maxdepth;
extern double tsearch0;     // start of the exact search (progress estimates refer to it)
extern double tdeadline;    // absolute time at which the search stops (0: none)
extern long long nodes0;    // node counter at the start of the current search
extern double last_share;   // explored share estimated when the search was stopped by tdeadline
// racing, last probe: at tdeadline, continue (deadline := tglobal) if the predicted total time
// beats soft_rival, otherwise stop
extern int soft_deadline, soft_continued;
extern double soft_rival, tglobal, race_scale, soft_budget;
extern int stopflag;        // 0 running, 1 time limit, 2 k-clique found
extern double t0, tbest;    // program start, time incumbent was found

// ---------------- options ----------------
extern int kmode, K;
extern double tlimit;
extern int opt_etaeval;
extern double opt_gate;     // heavy-node threshold on predicted subtree size (<0: off)
extern double opt_race;     // racing probe time per configuration (0: off)
extern int opt_racefl;
extern int opt_hig, opt_hfl, opt_hzgap, opt_hfilter, opt_hsort, opt_hsel;
extern long long st_sel[4];
extern int opt_sym, opt_symcap;         // 0 off, 1 orbits at the root, 2 also at heavy nodes
extern long long st_symcalls, st_symdel;
extern double st_symtime;
int  sym_available(void);
int  sym_orbits(const word *P, int pc, int *orb);
unsigned long long sym_canon_hash(const word *P, int pc);
extern double opt_pgeom;
extern int opt_isolo, opt_isohi, opt_pnogood, opt_altcol, opt_pcol;
extern long long st_alttry, st_altok;
extern long long st_isocalls, st_isorep;
extern double st_isotime;
extern long long st_heavy;
extern int opt_rootseq, opt_fdepth, opt_order, opt_corder, opt_zgap, opt_rcmode, opt_fl, opt_flsize;
extern int opt_satrelax;   // relaxation in the MaxSAT step (sat.cpp)
extern int opt_recolour, opt_sat, opt_compact, opt_preproc, opt_verbose;
extern int opt_prestart, rootcsp_restarts, rootcsp_slack, opt_cspslack;
extern double opt_orthot;     // time per orthogonal colouring (--ortho-time)
extern int opt_pmatch;        // matching with the class families in partite subtrees (--pmatch)
extern int fam_n, *fam_lab;
void find_families(void);
extern int opt_ortho;         // orthogonal colourings for the root CSP (--ortho R)
struct RaceMsg { int type; double used, share, pred; long long nodes; };   // type 0 paused, 1 finished
extern int rf_mode, rf_wfd, rf_rfd;
extern int opt_partite, opt_pfl, opt_pedge, opt_pslack, opt_dom, opt_pflmode, opt_pwdeg, opt_pval, opt_rdom;
extern long long st_psparse;
extern int opt_pold, opt_psparse_off, opt_pstatic, opt_ptry, opt_ppre;
extern long long st_ptry, st_ptryfail, st_ppre;
extern long long st_dollprune;   // --root-doll
extern int opt_dollrev;
extern double deg_cv, opt_seqcv;   // --pold: old partite engine (v26); --psparse-off: no sparse mode
extern long long st_rdom;
extern double opt_pbdens;
extern long long st_domdel;
extern int opt_mhit, opt_mhcap, opt_dumpevery;
extern FILE *dump_fp;
extern long long st_mhprune, st_mhsing, st_mhchild, st_mhsets, st_mhlive, st_mhpiv, st_mhpivwin;
int  partition_bound(double budget, int target);
int  partition_lsearch(double budget, int target);   // after partition_bound: local search for a clique of its size   // root bound for very dense graphs (partbound.cpp)
extern double st_pbtime; extern int st_pbt, opt_pbound;   // partite subtrees at exact-colouring nodes; failed-vertex tests there
extern long long st_partite, st_pnodes, st_pdel, st_pforced, st_pfail, st_pfltests, st_pfldel, st_pedges, st_pepasses, st_punused;
extern double opt_cratio, opt_htime, opt_prog, opt_lstime, opt_beta;

// ---------------- stack arenas for per-node buffers ----------------
extern word *warena; extern size_t wtop, wcap;
extern int *iarena;  extern size_t itop, icap;

void die(const char *msg);
static inline word *walloc(size_t n)
{ word *p = warena + wtop; wtop += n; if (wtop > wcap) die("word arena overflow"); return p; }
static inline int *ialloc(size_t n)
{ int *p = iarena + itop; itop += n; if (itop > icap) die("int arena overflow"); return p; }

// ---------------- scratch shared by colouring / SAT / preprocessing ----------------
extern word *cU, *cQ, *cZ;  // one row each (W0 words)
extern word *cls;           // colour classes below kmin, up to N0 rows of W0 words
extern word *cls2;          // second class buffer (heavy colouring)
extern int nlow;            // number of classes stored in cls by the last colour_sort
extern int ncls;            // total number of classes used by the last colour_sort

// ---------------- functions ----------------
double now();
void read_dimacs(const char *fname);
void degeneracy_order(const word *adj, int n, int W, const word *mask, int *order, int m);
void induce(const word *src, int sW, const word *mask, word *dst, int dW, int m);
void permute_graph(const word *src, int sN, int sW, const int *list, int m, word *dst, int dW);
void set_working(word *adj, int n, int *map);
int  colour_order(const word *adj, int n, int W, const int *init, int *out, int iters, double tbudget, int *k0);
int  greedy_count(const word *adj, int n, int W, const int *seq);
extern int opt_inseed;         // --input-seed: iterated greedy also from the input order (v27)
extern double opt_cspgaprel;   // --csp-gap-rel R: finder gap up to max(--csp-gap, R best) (v27)
int  mis_order(const word *adj, int n, int W, int *out, long long nodelim, double tbudget, int *nexact);
int  colour_tabu(const word *adj, int n, int W, int *seq, int k, double tbudget, long long maxit);
void record(int sz);

int  colour_sort(word *P, int pc, int kmin, int *ord, int *col);
int  colour_heavy(word *P, int pc, int kmin, int *ord, int *col, int passes);
int  colour_count(const word *S, int limit);
int  sat_filter(int kmin, int *ord, int *col, int cnt);
void sat_init(int n);
// mis.cpp: maximum independent set of a sparse graph (reductions, branch and reduce)
struct Dyn {                   // dynamic sparse graph; vertices 0..n-1, fold vertices are appended
  int n, cap_n;
  int **adj, *deg, *cap;
  char *alive;
  int *taken, ntaken;          // vertices put into the solution by reductions
  int *fx, nfold;              // fold records (x, v, u, w)
};
void dyn_init(Dyn *D, int n);
void dyn_free(Dyn *D);
void dyn_arc(Dyn *D, int u, int v);
void dyn_reduce(Dyn *D);
void dyn_lift(const Dyn *D, char *in);
extern long long mis_nodes;
extern int opt_symre;
extern long long st_symre, st_symdel2;
extern int opt_nodekern, opt_nkmax, opt_nkmode;
extern long long st_nktry, st_nkskip, st_nkprune, st_nkexact;
int mis_solve(int n, const int *off, const int *ad, int lo, double deadline, int *out);
// kernel.cpp: independent-set reductions on a sparse complement (--kernel D)
extern int opt_kernel, kn_on, kn_forced;
void kernel_reduce();
int kernel_lift(const int *c, int sz, int **out);

int  heuristic(void);
void localsearch(double budget, int ub);
void ils_complement(double budget, int ub);
void numvc_complement(double budget, int ub);   // v32: ILS on a sparse complement
extern int opt_ils_dmax, opt_ils_slack, opt_ils_near;
int  preprocess(int target, word *alive);
void search_init(void);
void search_reset(void);
void search_root(void);
int  search_rootcsp(int nextra, double budget);
extern long long st_tnodes, st_tdel, st_tforced, st_tfail;

#endif
