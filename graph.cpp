// graph.cpp -- DIMACS input (ASCII and binary), vertex ordering, induced subgraphs.
#include "cl2.h"

int N0, W0;
long long M0;
word *A0;

static void add_edge(int u, int v)
{
  if (u < 0 || v < 0 || u >= N0 || v >= N0) die("edge endpoint out of range");
  if (u == v) return;                       // self-loops are ignored
  BSET(A0 + (size_t)u * W0, v);
  BSET(A0 + (size_t)v * W0, u);
}

static void alloc_graph(int n)
{
  if (n < 0) die("negative vertex count");
  N0 = n; W0 = WORDS(n) > 0 ? WORDS(n) : 1;
  A0 = (word *)calloc((size_t)(n > 0 ? n : 1) * W0, sizeof(word));
  if (!A0) die("out of memory for adjacency matrix");
}

// parse "p <word> n m" starting at s (pointing at 'p'); returns n
static int parse_p_line(const char *s)
{
  ++s;
  while (*s == ' ' || *s == '\t') ++s;
  while (*s && *s != ' ' && *s != '\t' && *s != '\n') ++s;   // format word (edge, col, ...)
  char *e;
  long n = strtol(s, &e, 10);
  if (e == s) die("malformed p line");
  return (int)n;
}

static long long count_edges()
{
  long long m = 0;
  for (size_t i = 0; i < (size_t)N0 * W0; ++i) m += popc(A0[i]);
  return m / 2;
}

void read_dimacs(const char *fname)
{
  FILE *f = fopen(fname, "rb");
  if (!f) die("cannot open input file");
  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  fseek(f, 0, SEEK_SET);
  char *buf = (char *)malloc(len + 1);
  if (!buf) die("out of memory reading file");
  if ((long)fread(buf, 1, len, f) != len) die("read error");
  buf[len] = 0;
  fclose(f);

  int got_p = 0;
  if (len > 0 && buf[0] >= '0' && buf[0] <= '9') {
    // ---- binary DIMACS: "<preamble length>\n<preamble><packed lower triangle>"
    char *e;
    long plen = strtol(buf, &e, 10);
    while (*e && *e != '\n') ++e;
    if (*e != '\n') die("malformed binary header");
    char *pre = e + 1, *data = pre + plen;
    if (data > buf + len) die("binary preamble longer than file");
    for (char *s = pre; s < data; ) {
      if (*s == 'p') { alloc_graph(parse_p_line(s)); got_p = 1; }
      while (s < data && *s != '\n') ++s;
      ++s;
    }
    if (!got_p) die("no p line in binary preamble");
    const unsigned char *d = (const unsigned char *)data;
    const unsigned char *end = (const unsigned char *)buf + len;
    for (int i = 0; i < N0; ++i) {
      int nb = (i + 8) / 8;
      if (d + nb > end) die("binary file truncated");
      for (int j = 0; j < i; ++j)
        if (d[j >> 3] & (0x80 >> (j & 7))) add_edge(i, j);
      d += nb;
    }
  } else {
    // ---- ASCII DIMACS
    char *s = buf;
    while (*s) {
      while (*s == ' ' || *s == '\t' || *s == '\r') ++s;
      if (*s == 'p') {
        if (got_p) die("second p line");
        alloc_graph(parse_p_line(s));
        got_p = 1;
      } else if (*s == 'e') {
        if (!got_p) die("edge before p line");
        char *e;
        long u = strtol(s + 1, &e, 10);
        long v = strtol(e, &e, 10);
        add_edge((int)u - 1, (int)v - 1);
      }
      while (*s && *s != '\n') ++s;
      if (*s) ++s;
    }
    if (!got_p) die("no p line");
  }
  free(buf);
  M0 = count_edges();
}

// Degeneracy (min-width) ordering of the m vertices in mask: repeatedly remove a vertex of
// minimum degree in the remaining graph; the vertex removed last gets order[0].
void degeneracy_order(const word *adj, int n, int W, const word *mask, int *order, int m)
{
  int *deg = (int *)malloc(sizeof(int) * (n > 0 ? n : 1));
  word *alive = (word *)malloc(sizeof(word) * W);
  bs_copy(alive, mask, W);
  for (int v = 0; v < n; ++v)
    deg[v] = BTST(mask, v) ? bs_and_count(adj + (size_t)v * W, mask, W) : 0;
  for (int t = m - 1; t >= 0; --t) {
    int bv = -1, bd = 0x7fffffff;
    for (int w = 0; w < W; ++w)
      for (word x = alive[w]; x; x &= x - 1) {
        int v = (w << 6) + ctz64(x);
        if (deg[v] < bd) { bd = deg[v]; bv = v; }
      }
    order[t] = bv;
    BCLR(alive, bv);
    const word *r = adj + (size_t)bv * W;
    for (int w = 0; w < W; ++w)
      for (word x = r[w] & alive[w]; x; x &= x - 1) --deg[(w << 6) + ctz64(x)];
  }
  free(deg); free(alive);
}

// Subgraph induced by mask (m vertices), vertices keep their relative order.
// dst must hold m rows of dW = WORDS(m) words; rows are built by bit extraction.
void induce(const word *src, int sW, const word *mask, word *dst, int dW, int m)
{
  int j = 0;
  for (int w = 0; w < sW; ++w)
    for (word x = mask[w]; x; x &= x - 1) {
      const word *r = src + (size_t)((w << 6) + ctz64(x)) * sW;
      word *d = dst + (size_t)j * dW;
      bs_zero(d, dW);
      int off = 0;
      for (int y = 0; y < sW; ++y) {
        if (!mask[y]) continue;
        word bits = pext64(r[y], mask[y]);
        int k = popc(mask[y]), sh = off & 63;
        d[off >> 6] |= bits << sh;
        if (sh + k > 64) d[(off >> 6) + 1] |= bits >> (64 - sh);
        off += k;
      }
      ++j;
    }
  (void)m;
}

// Subgraph on list[0..m-1] in that order (a relabelling): new vertex j = old list[j].
void permute_graph(const word *src, int sN, int sW, const int *list, int m, word *dst, int dW)
{
  int *pos = (int *)malloc(sizeof(int) * (sN > 0 ? sN : 1));
  word *mask = (word *)calloc(sW, sizeof(word));
  for (int j = 0; j < m; ++j) { pos[list[j]] = j; BSET(mask, list[j]); }
  for (int j = 0; j < m; ++j) {
    word *d = dst + (size_t)j * dW;
    bs_zero(d, dW);
    const word *r = src + (size_t)list[j] * sW;
    for (int w = 0; w < sW; ++w)
      for (word x = r[w] & mask[w]; x; x &= x - 1) BSET(d, pos[(w << 6) + ctz64(x)]);
  }
  free(pos); free(mask);
}

void set_working(word *adj, int n, int *map)
{
  G = adj; GN = n; GW = WORDS(n) > 0 ? WORDS(n) : 1; GMAP = map;
}
