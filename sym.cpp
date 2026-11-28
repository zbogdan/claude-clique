// sym.cpp -- vertex orbits of graph automorphism groups, for symmetry pruning in the search.
//
// The only module of cl2 that uses external code: the automorphism group is computed by nauty
// (B. McKay, A. Piperno; Apache License 2.0; fetched and built by ext/get-nauty.sh, core
// automorphism routines only).  Built only when ext/nauty exists (make defines CL2_NAUTY);
// otherwise sym_orbits reports "unavailable" and the search runs without symmetry pruning.
//
// Use in the search (see branch() in search.cpp): for a node with candidate set P0, the
// subproblem is "maximum clique of the induced graph G[P0]".  Let Gamma = Aut(G[P0]).  When a
// branching vertex v is finished, every clique of G[P0] containing v (or an earlier finished
// vertex) has been explored or bounded.  For u in the Gamma-orbit of v and any clique K
// containing u, an automorphism maps K to a clique of the same size containing v, so u can be
// deleted from P for the rest of the node.  Deleting vertices keeps every bound valid.
#include "cl2.h"

#ifdef CL2_NAUTY
extern "C" {
#include "nauty.h"
#include "nausparse.h"
}
#endif

long long st_symcalls, st_symdel;
double st_symtime;

int sym_available(void)
{
#ifdef CL2_NAUTY
  return 1;
#else
  return 0;
#endif
}

// orb[v] for v in P: smallest working index in the orbit of v under Aut(G[P]).
// Returns the number of orbits, or -1 if nauty is not available.
// The group is computed with nauty's sparse interface on G[P] or on its complement, whichever has
// fewer edges (a graph and its complement have the same automorphisms): on nearly complete graphs
// the dense interface took minutes per call (n = 6795, density 0.9995: 3 calls, 224 s).
int sym_orbits(const word *P, int pc, int *orb)
{
#ifdef CL2_NAUTY
  double ts = now();
  ++st_symcalls;
  int *list = (int *)malloc(sizeof(int) * (pc + 1));
  int *pos = (int *)malloc(sizeof(int) * (GN + 1));
  int n = 0;
  for (int w = 0; w < GW; ++w)
    for (word x = P[w]; x; x &= x - 1) { int v = (w << 6) + ctz64(x); pos[v] = n; list[n++] = v; }
  // degrees within P, and whether the complement is sparser
  long long ne = 0;
  int *deg = (int *)malloc(sizeof(int) * (n + 1));
  for (int j = 0; j < n; ++j) { deg[j] = bs_and_count(G + (size_t)list[j] * GW, P, GW); ne += deg[j]; }
  int comp = ne > (long long)n * (n - 1) / 2;       // more than half the possible edges: use complement
  if (comp) for (int j = 0; j < n; ++j) deg[j] = n - 1 - deg[j];
  size_t nde = 0;
  for (int j = 0; j < n; ++j) nde += deg[j];
  SG_DECL(sg);
  SG_ALLOC(sg, n, nde > 0 ? nde : 1, "sym_orbits");
  sg.nv = n; sg.nde = nde;
  size_t off = 0;
  for (int j = 0; j < n; ++j) {
    sg.v[j] = off; sg.d[j] = deg[j];
    const word *r = G + (size_t)list[j] * GW;
    for (int w = 0; w < GW; ++w) {
      word x = (comp ? ~r[w] : r[w]) & P[w];
      for (; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        if (u != list[j]) sg.e[off++] = pos[u];
      }
    }
  }
  int *lab = (int *)malloc(sizeof(int) * n), *ptn = (int *)malloc(sizeof(int) * n);
  int *orbits = (int *)malloc(sizeof(int) * n);
  DEFAULTOPTIONS_SPARSEGRAPH(options);
  options.getcanon = FALSE;
  statsblk stats;
  sparsenauty(&sg, lab, ptn, orbits, &options, &stats, NULL);
  int no = 0;
  for (int j = 0; j < n; ++j) {
    orb[list[j]] = list[orbits[j]];          // nauty: orbits[j] = least element of j's orbit
    if (orbits[j] == j) ++no;
  }
  SG_FREE(sg);
  free(list); free(pos); free(deg); free(lab); free(ptn); free(orbits);
  st_symtime += now() - ts;
  return no;
#else
  (void)P; (void)pc; (void)orb;
  return -1;
#endif
}

// Analysis (N5, --iso-stat): 64-bit hash of the canonical form of G[P] (nauty's canonical labelling
// of the sparser of G[P] and its complement).  Equal graphs up to isomorphism give equal hashes.
unsigned long long sym_canon_hash(const word *P, int pc)
{
#ifdef CL2_NAUTY
  double ts = now();
  int *list = (int *)malloc(sizeof(int) * (pc + 1));
  int *pos = (int *)malloc(sizeof(int) * (GN + 1));
  int n = 0;
  for (int w = 0; w < GW; ++w)
    for (word x = P[w]; x; x &= x - 1) { int v = (w << 6) + ctz64(x); pos[v] = n; list[n++] = v; }
  long long ne = 0;
  int *deg = (int *)malloc(sizeof(int) * (n + 1));
  for (int j = 0; j < n; ++j) { deg[j] = bs_and_count(G + (size_t)list[j] * GW, P, GW); ne += deg[j]; }
  int comp = ne > (long long)n * (n - 1) / 2;
  if (comp) for (int j = 0; j < n; ++j) deg[j] = n - 1 - deg[j];
  size_t nde = 0;
  for (int j = 0; j < n; ++j) nde += deg[j];
  SG_DECL(sg); SG_DECL(cg);
  SG_ALLOC(sg, n, nde > 0 ? nde : 1, "sym_canon_hash");
  sg.nv = n; sg.nde = nde;
  size_t off = 0;
  for (int j = 0; j < n; ++j) {
    sg.v[j] = off; sg.d[j] = deg[j];
    const word *r = G + (size_t)list[j] * GW;
    for (int w = 0; w < GW; ++w) {
      word x = (comp ? ~r[w] : r[w]) & P[w];
      for (; x; x &= x - 1) {
        int u = (w << 6) + ctz64(x);
        if (u != list[j]) sg.e[off++] = pos[u];
      }
    }
  }
  int *lab = (int *)malloc(sizeof(int) * n), *ptn = (int *)malloc(sizeof(int) * n);
  int *orbits = (int *)malloc(sizeof(int) * n);
  DEFAULTOPTIONS_SPARSEGRAPH(options);
  options.getcanon = TRUE;
  statsblk stats;
  sparsenauty(&sg, lab, ptn, orbits, &options, &stats, &cg);
  sortlists_sg(&cg);
  unsigned long long h = 0x9E3779B97F4A7C15ULL ^ (unsigned long long)(n * 2 + comp);
  for (int j = 0; j < n; ++j) {
    h = (h ^ (unsigned long long)cg.d[j]) * 0x100000001B3ULL;
    for (int k = 0; k < cg.d[j]; ++k) h = (h ^ (unsigned long long)cg.e[cg.v[j] + k]) * 0x100000001B3ULL;
  }
  SG_FREE(sg); SG_FREE(cg);
  free(list); free(pos); free(deg); free(lab); free(ptn); free(orbits);
  st_symtime += now() - ts;
  return h;
#else
  (void)P; (void)pc;
  return 0;
#endif
}
