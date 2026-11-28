#!/usr/bin/env python3
"""verify.py DIR -- check the unpacked instances in DIR against graphs.tsv: vertex count, edge count and the
fingerprint of the edge set (graphhash.py) of every graph, including those that were stored in binary format."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from graphhash import graph_hash
DIR = sys.argv[1]; bad = 0; n = 0
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'graphs.tsv')):
    if l.startswith('#'): continue
    f, v, e, h, _ = l.rstrip('\n').split('\t')
    p = os.path.join(DIR, os.path.basename(f)); n += 1
    if not os.path.exists(p): print('MISSING', p); bad += 1; continue
    if graph_hash(p) != (int(v), int(e), h): print('DIFFERENT', p); bad += 1
print('%d graphs, %d problems' % (n, bad))
sys.exit(1 if bad else 0)
