#!/usr/bin/env python3
"""boundary.py -- known-optimum tests of cl2 at the 64-bit word boundaries (external review, 2026-12-18).

The differential harness (one_case.sh) compares cl2 with tests/brute, which handles at most 64 vertices, so its
graphs never need more than one machine word per bitset row.  Here graphs of 63-65, 127-129 and 191-193 vertices
are composed from parts of at most 64 vertices whose clique numbers tests/brute computes, by operations that
preserve a known clique number:
  union of parts            omega = max of the parts
  join of parts             omega = sum of the parts (every vertex of one part adjacent to every vertex of the others)
  clique blow-up by t       every vertex replaced by K_t, every edge by all t*t cross edges: omega = t * omega
and the vertices are then renumbered at random.  Parts come from tests/gen (G(n,p), circulant, twin blow-up,
k-partite, crown complement).  Every graph is run in every configuration of tests/one_case.sh (max mode must give
omega, -k omega FOUND, -k omega+1 NONE), on the frozen debug build (sanitizers + proof checker).
The program is not changed.  Usage (after make): python3 -I tests/boundary.py [GRAPHS_PER_SIZE] [JOBS] [BIN], BIN default ./cl2-dbg
Output: FAIL lines, a summary; graphs of failed cases are kept in tests/boundary-work/."""
import os, random, re, subprocess, sys
from multiprocessing import Pool

D = os.path.dirname(os.path.abspath(__file__))
PER = int(sys.argv[1]) if len(sys.argv) > 1 else 6
JOBS = int(sys.argv[2]) if len(sys.argv) > 2 else 40
FROZEN = os.path.join(D, '..', 'bench', 'cl2-ph4-dbg')     # the frozen debug build in the study's directory
BIN = sys.argv[3] if len(sys.argv) > 3 else (FROZEN if os.path.exists(FROZEN) else os.path.join(D, '..', 'cl2-dbg'))
WD = os.path.join(D, 'boundary-work')
SIZES = [63, 64, 65, 127, 128, 129, 191, 192, 193]
TL = 120                                     # wall-clock limit per run (s); a run over it is reported, not failed

def configs():
    s = open(os.path.join(D, 'one_case.sh')).read()
    block = s[s.index('for cfg in'):s.index('; do', s.index('for cfg in'))]
    return re.findall(r'"([^"]*)"', block)

def part(n, rng):
    """a random part of n <= 64 vertices from tests/gen and its clique number from tests/brute"""
    mode = rng.choice([0, 0, 1, 2, 3, 5])
    p = {0: rng.uniform(0.1, 0.9), 1: rng.uniform(0.2, 0.8), 2: rng.uniform(0.4, 0.9),
         3: rng.uniform(0.6, 0.95), 5: rng.uniform(0.3, 0.6)}[mode]
    planted = rng.randint(0, n // 3) if mode == 0 and rng.random() < 0.3 else (rng.randint(0, 1) if mode == 3 else 0)
    txt = subprocess.run([os.path.join(D, 'gen'), str(n), '%.3f' % p, str(rng.randrange(10**9)), str(planted), str(mode)],
                         capture_output=True, text=True, check=True).stdout
    nv, E = 0, set()
    for l in txt.split('\n'):
        t = l.split()
        if t and t[0] == 'p': nv = int(t[2])
        elif t and t[0] == 'e':
            u, v = int(t[1]) - 1, int(t[2]) - 1
            if u != v: E.add((min(u, v), max(u, v)))
    f = os.path.join(WD, 'part-%d.clq' % rng.randrange(10**12))
    write(f, nv, E)
    om = int(subprocess.run([os.path.join(D, 'brute'), f], capture_output=True, text=True, check=True).stdout.split()[0])
    os.remove(f)
    return nv, E, om, 'gen-m%d' % mode

def write(f, n, E):
    with open(f, 'w') as h:
        h.write('p edge %d %d\n' % (n, len(E)))
        for u, v in sorted(E): h.write('e %d %d\n' % (u + 1, v + 1))

def combine(parts, how):
    """union or join of parts given as (n, E, omega)"""
    n, E, off = 0, set(), []
    for pn, pE, _ in parts:
        off.append(n); E |= {(u + n, v + n) for u, v in pE}; n += pn
    if how == 'join':
        for a in range(len(parts)):
            for b in range(a + 1, len(parts)):
                for u in range(off[a], off[a] + parts[a][0]):
                    for v in range(off[b], off[b] + parts[b][0]): E.add((u, v))
        return n, E, sum(p[2] for p in parts)
    return n, E, max(p[2] for p in parts)

def blowup(pn, pE, om, t):
    E = {(u * t + i, u * t + j) for u in range(pn) for i in range(t) for j in range(i + 1, t)}
    E |= {(min(u * t + i, v * t + j), max(u * t + i, v * t + j)) for u, v in pE for i in range(t) for j in range(t)}
    return pn * t, E, om * t

def split(n, rng, lo=8, hi=64):
    """sizes of at least lo and at most hi summing to n"""
    k = -(-n // hi) + rng.randint(0, 1)
    while True:
        cuts = sorted(rng.sample(range(1, n), k - 1)) if k > 1 else []
        sz = [b - a for a, b in zip([0] + cuts, cuts + [n])]
        if all(lo <= s <= hi for s in sz): return sz

def make(case):
    n, idx = case
    rng = random.Random(n * 1000 + idx)
    kind = ['join', 'union', 'mixed', 'blowup'][idx % 4]
    if kind in ('join', 'union'):
        ps = [part(s, rng) for s in split(n, rng)]
        g = combine([(a, b, c) for a, b, c, _ in ps], kind); desc = kind + '(' + ','.join('%d:%s' % (p[0], p[3]) for p in ps) + ')'
    elif kind == 'mixed':                    # join(A, union(B, C))
        a = rng.randint(8, min(64, n - 16)); rest = split(n - a, rng)
        A = part(a, rng); R = [part(s, rng) for s in rest]
        u = combine([(x, y, z) for x, y, z, _ in R], 'union') if len(R) > 1 else (R[0][0], R[0][1], R[0][2])
        g = combine([(A[0], A[1], A[2]), u], 'join'); desc = 'join(%d,union(%s))' % (a, ','.join(str(s) for s in rest))
    else:                                    # blow-up of a part by t, joined or united with a filler part
        t = rng.choice([2, 3])
        if n - 64 * t > 64: t = 3                # the filler part must stay within 64 vertices
        m = min(64, (n - 8) // t); f = n - m * t
        while f > 64: m += 1; f = n - m * t
        assert m <= 64 and f <= 64, (n, t, m, f)
        P = part(m, rng); b = blowup(P[0], P[1], P[2], t)
        how = rng.choice(['join', 'union'])
        g = combine([b, part(f, rng)[:3]], how) if f > 0 else b; desc = '%s(blowup%d(%d),%d)' % (how, t, m, f)
    gn, gE, om = g
    perm = list(range(gn)); rng.shuffle(perm)
    E = {(min(perm[u], perm[v]), max(perm[u], perm[v])) for u, v in gE}
    f = os.path.join(WD, 'b%d-%d.clq' % (n, idx)); write(f, gn, E)
    assert gn == n, (gn, n)
    return f, n, om, desc

def run(args):
    f, cfg, k = args
    cmd = [BIN] + cfg.split() + (['-k', str(k)] if k else []) + [f]
    try:
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=TL,
                             env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0')).stdout
    except subprocess.TimeoutExpired:
        return 'OVER', None
    r = [l.split() for l in out.split('\n') if l.startswith('r ')]
    return (r[0][1], int(r[0][2])) if r else ('NORESULT', None)

if __name__ == '__main__':
    os.makedirs(WD, exist_ok=True)
    CFG = configs()
    with Pool(JOBS) as P:
        graphs = P.map(make, [(n, i) for n in SIZES for i in range(PER)])
        jobs, meta = [], []
        for f, n, om, desc in graphs:
            for cfg in CFG:
                for k, want in ((0, 'OPTIMUM'), (om, 'FOUND'), (om + 1, 'NONE')):
                    jobs.append((f, cfg, k)); meta.append((f, n, om, desc, cfg, k, want))
        res = P.map(run, jobs, chunksize=4)
    fails, over, bad = 0, 0, set()
    for (f, n, om, desc, cfg, k, want), (st, val) in zip(meta, res):
        if st == 'OVER': over += 1; continue
        ok = st == want and (k or val == om)
        if not ok:
            fails += 1; bad.add(f)
            print('FAIL %s n=%d omega=%d %s cfg=%r %s got %s %s' % (os.path.basename(f), n, om, desc, cfg,
                                                                   '-k %d' % k if k else 'max', st, val))
    for f, *_ in graphs:
        if f not in bad: os.remove(f)
    print('graphs %d (sizes %s), configurations %d, runs %d: %d failures, %d over %d s' %
          (len(graphs), SIZES, len(CFG), len(jobs), fails, over, TL))
    print('omega per graph:', ' '.join('%d/%d' % (n, om) for _, n, om, _ in graphs))
