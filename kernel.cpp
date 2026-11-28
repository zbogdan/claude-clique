// kernel.cpp -- reductions on the complement before the search (--kernel D).
// A maximum clique of G is a maximum independent set of the complement H.  When H is sparse (average
// degree <= D) the independent-set reductions of mis.cpp are applied to H until none applies; the program
// then solves the complement of what is left of H (the kernel) as an ordinary clique problem, and a clique
// of the kernel is lifted to one of G with 'kn_forced' more vertices.
#include "cl2.h"

int opt_kernel = 64;           // --kernel D: average complement degree up to which reductions run (0: off)
int kn_on, kn_forced;          // kernel installed; vertices gained by lifting
static int kn_n0, kn_w0;       // the input graph, kept for lifting and verification
static long long kn_m0;
static word *kn_a0;
static int *kn_map;            // kernel vertex -> vertex of the reduced complement
static Dyn KD;

void kernel_reduce()
{
  if (opt_kernel <= 0 || N0 < 2) return;
  double cm = (double)N0 * (N0 - 1) / 2 - M0;
  if (2 * cm / N0 > opt_kernel) return;
  double t = now();
  dyn_init(&KD, N0);
  for (int u = 0; u < N0; ++u) {
    const word *r = A0 + (size_t)u * W0;
    for (int v = 0; v < N0; ++v) if (v != u && !((r[v >> 6] >> (v & 63)) & 1)) dyn_arc(&KD, u, v);
  }
  dyn_reduce(&KD);
  int nk = 0;
  for (int v = 0; v < KD.n; ++v) if (KD.alive[v]) ++nk;
  kn_forced = KD.ntaken + KD.nfold;
  printf("c kernel: complement avg degree %.2f, %d -> %d vertices, %d taken, %d folds (%.3f s)\n",
         2 * cm / N0, N0, nk, KD.ntaken, KD.nfold, now() - t);
  // a marginal kernel (< 1 % of the vertices removed) gains nothing but renumbers the graph, which the finder
  // is sensitive to (vc-exact_142: 2980 -> 2974, solved on 2 of 3 numberings without, 0 of 3 with it)
  if (N0 - nk < (N0 / 100 > 1 ? N0 / 100 : 1)) { dyn_free(&KD); return; }
  kn_on = 1;                                        // install the kernel's complement as the input graph
  kn_n0 = N0; kn_w0 = W0; kn_m0 = M0; kn_a0 = A0;
  kn_map = (int *)malloc(sizeof(int) * (nk + 1));
  int *loc = (int *)malloc(sizeof(int) * (KD.n + 1)), i = 0;
  for (int v = 0; v < KD.n; ++v) if (KD.alive[v]) { loc[v] = i; kn_map[i++] = v; }
  N0 = nk; W0 = WORDS(nk) > 0 ? WORDS(nk) : 1;
  A0 = (word *)calloc((size_t)(nk > 0 ? nk : 1) * W0, sizeof(word));
  M0 = 0;
  for (int a = 0; a < nk; ++a) {
    word *r = A0 + (size_t)a * W0;
    for (int b = 0; b < nk; ++b) if (b != a) BSET(r, b);
    int v = kn_map[a];
    for (int j = 0; j < KD.deg[v]; ++j) BCLR(r, loc[KD.adj[v][j]]);
    M0 += nk - 1 - KD.deg[v];
  }
  M0 /= 2;
  free(loc);
}

// clique c[0..sz) of the kernel -> clique of the input graph (written to *out, size returned); the
// input graph is reinstalled
int kernel_lift(const int *c, int sz, int **out)
{
  if (!kn_on) return sz;
  char *in = (char *)calloc(KD.n + 1, 1);
  for (int i = 0; i < sz; ++i) in[kn_map[c[i]]] = 1;
  dyn_lift(&KD, in);
  free(A0);
  N0 = kn_n0; W0 = kn_w0; M0 = kn_m0; A0 = kn_a0;
  int *r = (int *)malloc(sizeof(int) * (N0 + 1)), n = 0;
  for (int v = 0; v < N0; ++v) if (in[v]) r[n++] = v;
  if (n != sz + kn_forced) die("kernel lift: size mismatch");
  free(in);
  kn_on = 0;
  *out = r;
  return n;
}
