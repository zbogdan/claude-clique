#!/usr/bin/env python3
"""real_check.py BIN OUTDIR [JOBS] (with CL2_INSTANCES=DIR) -- final testing step D: every configuration of tests/one_case.sh on real
instances with known omega (max mode, -k omega, -k omega+1; 120 s each).  Prints FAIL lines and a summary;
a TIMEOUT is not a failure (reported separately), a wrong value is."""
import os, re, shlex, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
D = os.path.dirname(os.path.abspath(__file__))
BIN, OUT = sys.argv[1], sys.argv[2]
JOBS = int(sys.argv[3]) if len(sys.argv) > 3 else 25
INST = [  # (file, omega): omega published or proven by every solver of the final campaign
 ('gen400_p0.9_65.clq', 65), ('evil-N138-p98-myc23x6.clq', 12),
 ('evil-N150-p98-s3m25x6.clq', 24), ('monoton-6.clq', 14), ('vc-exact_033.gr.clqc', 1685),
 ('p_hat300-2.clq', 25), ('matr-del-8.clq', 30), ('aim-50-1-6-unsat-1.clq', 68),
 ('rand-2-40-8-753-010-60.clq', 39), ('vc-exact_077.gr.clqc', 63), ('composed-75-01-25-2.clq', 82),
 ('latin_square_10.clq', 90), ('qcp-10-67-12_X2.clq', 99)]
# The graphs are looked up by name in $CL2_INSTANCES (the unpacked instances/ of the repository); graphs not found
# there (some were later removed from the test suite) are skipped with a message.
INSTDIR = os.environ.get('CL2_INSTANCES', '')
def path(f):
    p = os.path.join(INSTDIR, os.path.basename(f))
    if os.path.exists(p): return p
    print('skipped (not in $CL2_INSTANCES):', os.path.basename(f)); return None
src = open(os.path.join(D, 'one_case.sh')).read()
loop = re.search(r'for cfg in (.*?); do', src, re.S).group(1)
cfgs = [c.replace('\\\n', ' ') for c in re.findall(r'"([^"]*)"', loop)]
os.makedirs(OUT, exist_ok=True)
jobs = []
for f, om in INST:
    if path(f) is None: continue
    for ci, c in enumerate(cfgs):
        for mode in ('max', 'k', 'k1'):
            jobs.append((path(f), om, c, ci, mode))
def run(j):
    f, om, c, ci, mode = j
    a = shlex.split(c) + (['-k', str(om)] if mode == 'k' else ['-k', str(om + 1)] if mode == 'k1' else [])
    try:
        out = subprocess.run([BIN, '-t', '120'] + a + [f], capture_output=True, text=True, timeout=300).stdout
    except subprocess.TimeoutExpired:
        return (j, 'HANG')
    r = [l for l in out.splitlines() if l.startswith('r ')]
    if not r: return (j, 'NO-RESULT ' + out[-300:].replace('\n', ' | '))
    st, sz = r[0].split()[1], int(r[0].split()[2])
    if st == 'TIMEOUT': return (j, 'TIMEOUT' if sz <= om else 'FAIL size %d > %d' % (sz, om))
    if mode == 'max': ok = st == 'OPTIMUM' and sz == om
    elif mode == 'k': ok = st == 'FOUND' and sz >= om
    else: ok = st == 'NONE'
    return (j, 'OK' if ok else 'FAIL got ' + r[0])
nf = nt = 0
with ThreadPoolExecutor(JOBS) as ex, open(os.path.join(OUT, 'log.txt'), 'w') as lg:
    for j, res in ex.map(run, jobs):
        if res != 'OK':
            line = '%s %s cfg#%d "%s" %s: %s' % ('TIMEOUT' if res == 'TIMEOUT' else 'FAIL', os.path.basename(j[0]), j[3], j[2], j[4], res)
            lg.write(line + '\n'); lg.flush()
            if res == 'TIMEOUT': nt += 1
            else: nf += 1; print(line, flush=True)
print('real_check: %d configs x %d instances x 3 modes = %d runs, failures %d, timeouts %d' % (len(cfgs), len(INST), len(jobs), nf, nt))
