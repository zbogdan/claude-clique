// bits.h -- raw bit-set operations on rows of 64-bit words.
// A set over n elements occupies WORDS(n) words; element i is bit (i&63) of word (i>>6).
#ifndef BITS_H
#define BITS_H

#ifdef __BMI2__
#include <immintrin.h>
#endif

typedef unsigned long long word;

#define WORDS(n)   (((n) + 63) >> 6)
#define BSET(a, i) ((a)[(i) >> 6] |=  (1ULL << ((i) & 63)))
#define BCLR(a, i) ((a)[(i) >> 6] &= ~(1ULL << ((i) & 63)))
#define BTST(a, i) (((a)[(i) >> 6] >> ((i) & 63)) & 1ULL)

static inline int popc(word x) { return __builtin_popcountll(x); }
static inline int ctz64(word x) { return __builtin_ctzll(x); }

static inline word pext64(word x, word m)
{
#ifdef __BMI2__
  return _pext_u64(x, m);
#else
  word r = 0, bb = 1;
  for (; m; m &= m - 1, bb <<= 1)
    if (x & m & (0 - m)) r |= bb;
  return r;
#endif
}

static inline void bs_zero(word *a, int W) { for (int i = 0; i < W; ++i) a[i] = 0; }
static inline void bs_copy(word *d, const word *s, int W) { for (int i = 0; i < W; ++i) d[i] = s[i]; }

static inline void bs_and(word *d, const word *a, const word *b, int W)
{ for (int i = 0; i < W; ++i) d[i] = a[i] & b[i]; }

static inline int bs_count(const word *a, int W)
{ int c = 0; for (int i = 0; i < W; ++i) c += popc(a[i]); return c; }

static inline int bs_and_count(const word *a, const word *b, int W)
{ int c = 0; for (int i = 0; i < W; ++i) c += popc(a[i] & b[i]); return c; }

static inline int bs_empty(const word *a, int W)
{ for (int i = 0; i < W; ++i) if (a[i]) return 0; return 1; }

static inline int bs_and_empty(const word *a, const word *b, int W)
{ for (int i = 0; i < W; ++i) if (a[i] & b[i]) return 0; return 1; }

// first element of a, or -1
static inline int bs_last(const word *a, int W)    // highest set bit, -1 if empty
{ for (int i = W - 1; i >= 0; --i) if (a[i]) return (i << 6) + 63 - __builtin_clzll(a[i]); return -1; }
static inline int bs_first(const word *a, int W)
{ for (int i = 0; i < W; ++i) if (a[i]) return (i << 6) + ctz64(a[i]); return -1; }

// first element of a&b, or -1
static inline int bs_and_first(const word *a, const word *b, int W)
{ for (int i = 0; i < W; ++i) { word x = a[i] & b[i]; if (x) return (i << 6) + ctz64(x); } return -1; }

#endif
