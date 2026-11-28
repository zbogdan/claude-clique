#!/usr/bin/env python3
"""graphhash.py FILE... -- vertex count, edge count and a fingerprint of the edge set of DIMACS text graphs.

The fingerprint is the SHA-256 of the sorted list of distinct edges {i, j}, i < j, each written as two 4-byte
little-endian integers; it does not depend on the order of the edge lines, on comments or on duplicate lines, so it
identifies the same graph in the original file and after a conversion to the DIMACS binary format and back.
Uses numpy when available (fast); without it, plain Python (slower on the largest graphs).
"""
import hashlib, sys

def graph_hash(fn):
    n = None; a = []
    with open(fn) as f:
        for l in f:
            if l[:1] == 'e':
                p = l.split(); a.append((int(p[1]), int(p[2])))
            elif l[:1] == 'p':
                n = int(l.split()[2])
    try:
        import numpy as np
        e = np.array(a, dtype=np.int64).reshape(-1, 2)
        lo, hi = np.minimum(e[:, 0], e[:, 1]), np.maximum(e[:, 0], e[:, 1])
        k = np.unique((lo * (n + 1) + hi)[lo != hi])
        pairs = np.stack([k // (n + 1), k % (n + 1)], axis=1).astype('<u4')
        return n, len(k), hashlib.sha256(pairs.tobytes()).hexdigest()
    except ImportError:
        s = sorted({(min(i, j), max(i, j)) for i, j in a if i != j})
        h = hashlib.sha256()
        for i, j in s: h.update(i.to_bytes(4, 'little') + j.to_bytes(4, 'little'))
        return n, len(s), h.hexdigest()

if __name__ == '__main__':
    for fn in sys.argv[1:]:
        n, m, h = graph_hash(fn)
        print('%s\t%d\t%d\t%s' % (fn, n, m, h))
