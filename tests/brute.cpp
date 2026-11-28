// brute.cpp -- reference maximum clique for n <= 64, deliberately naive:
// include/exclude branching on the lowest candidate, bound |C| + |P|.
// Shares no code with cl2.  Prints omega.
#include <cstdio>
#include <cstdlib>
#include <cstring>
typedef unsigned long long u64;
static u64 adj[64];
static int best;
static void rec(u64 P, int c)
{
  if (!P) { if (c > best) best = c; return; }
  if (c + __builtin_popcountll(P) <= best) return;
  int v = __builtin_ctzll(P);
  rec(P & adj[v], c + 1);
  rec(P & ~(1ULL << v), c);
}
int main(int argc, char **argv)
{
  if (argc < 2) { fprintf(stderr, "usage: brute file\n"); return 1; }
  FILE *f = fopen(argv[1], "r");
  if (!f) return 1;
  char line[256];
  int n = -1;
  while (fgets(line, sizeof line, f)) {
    if (line[0] == 'p') { char t[32]; int m; sscanf(line, "p %31s %d %d", t, &n, &m); }
    else if (line[0] == 'e') {
      int u, v; sscanf(line, "e %d %d", &u, &v); --u; --v;
      if (u != v) { adj[u] |= 1ULL << v; adj[v] |= 1ULL << u; }
    }
  }
  if (n < 0 || n > 64) { fprintf(stderr, "brute: n must be 0..64\n"); return 1; }
  u64 all = n == 64 ? ~0ULL : ((1ULL << n) - 1);
  rec(all, 0);
  printf("%d\n", best);
  return 0;
}
