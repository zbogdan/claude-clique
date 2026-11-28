#!/usr/bin/env python3
"""check_solver.py -- run any maximum clique program on a set of graphs and check its answers.

    python3 tests/check_solver.py LIST --cmd 'PROGRAM ARGS {graph}' --size REGEX [--clique REGEX]
                                  [--dir DIR] [--timeout SEC] [--jobs N]

LIST    a text file with one graph per line: FILE OMEGA, where OMEGA is the clique number, or '>=K' when only a
        lower bound is known (the correctness set's omega.txt; instances/omega.txt for the test suite)
--cmd   the command line; {graph} is replaced by the graph's path
--size  a regular expression whose first group is the clique size in the program's output
--clique  optional: a regular expression whose first group is the list of clique vertices (numbers, 1-based as in
        DIMACS, separated by blanks or commas); the vertices are then checked to be pairwise adjacent and as many as
        the reported size
--dir   directory of the graph files (default: the directory of LIST)
--timeout  seconds per graph (default 600); --jobs  parallel runs (default 1; use one per physical core at most)

Example, for cl2 (the result lines read 's OPTIMUM 19' and 'v 1 10 26 ...'):

    python3 tests/check_solver.py graphs/omega.txt --cmd './cl2 {graph}' --size '^s OPTIMUM (\\d+)' --clique '^v ([\\d ]+)'

A run is OK if the size equals OMEGA (and the clique checks out), WRONG if it differs or the clique is not one,
TIMEOUT, or NO-ANSWER if the output does not match --size.  Against a lower bound '>=K' a larger size is reported as
NEW (a clique of that size is then worth checking with --clique), a smaller one as WRONG.  Exit status 1 if any run
is WRONG.
"""
import argparse, os, re, shlex, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ap = argparse.ArgumentParser(description=__doc__.split('\n')[1])
ap.add_argument('list'); ap.add_argument('--cmd', required=True); ap.add_argument('--size', required=True)
ap.add_argument('--clique'); ap.add_argument('--dir'); ap.add_argument('--timeout', type=float, default=600)
ap.add_argument('--jobs', type=int, default=1)
a = ap.parse_args()
DIR = a.dir or os.path.dirname(os.path.abspath(a.list))
SIZE = re.compile(a.size, re.M); CLQ = re.compile(a.clique, re.M) if a.clique else None

def edges(path):
    """adjacency sets of a DIMACS text graph (1-based)"""
    adj = {}
    with open(path) as f:
        for l in f:
            if l[:1] == 'e':
                _, u, v = l.split()[:3]; u, v = int(u), int(v)
                adj.setdefault(u, set()).add(v); adj.setdefault(v, set()).add(u)
    return adj

def check(entry):
    name, om = entry
    path = os.path.join(DIR, name)
    cmd = shlex.split(a.cmd.replace('{graph}', path))
    try:
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=a.timeout).stdout
    except subprocess.TimeoutExpired:
        return name, 'TIMEOUT', ''
    m = SIZE.search(out)
    if not m: return name, 'NO-ANSWER', ''
    size = int(m.group(1))
    note = ''
    if CLQ:
        c = CLQ.search(out)
        if not c: return name, 'WRONG', 'size %d, no clique in the output' % size
        vs = [int(x) for x in re.split(r'[\s,]+', c.group(1).strip()) if x]
        adj = edges(path)
        bad = [(u, v) for i, u in enumerate(vs) for v in vs[i + 1:] if v not in adj.get(u, ())]
        if len(set(vs)) != size or bad:
            return name, 'WRONG', 'size %d, clique of %d distinct vertices, %d non-adjacent pairs' % (size, len(set(vs)), len(bad))
        note = 'clique checked'
    if om.startswith('>='):
        lb = int(om[2:])
        if size < lb: return name, 'WRONG', 'size %d below the known clique of %d' % (size, lb)
        return name, ('NEW' if size > lb else 'OK'), 'size %d, known lower bound %d %s' % (size, lb, note)
    return name, ('OK' if size == int(om) else 'WRONG'), 'size %d, omega %s %s' % (size, om, note)

entries = []
for l in open(a.list):
    p = l.split()
    if p and not p[0].startswith('#'): entries.append((p[0], p[1]))
count = {}
with ThreadPoolExecutor(a.jobs) as ex:
    for name, st, note in ex.map(check, entries):
        count[st] = count.get(st, 0) + 1
        if st != 'OK': print('%-9s %s  %s' % (st, name, note), flush=True)
print('%d graphs: %s' % (len(entries), ', '.join('%s %d' % kv for kv in sorted(count.items()))))
sys.exit(1 if count.get('WRONG') else 0)
