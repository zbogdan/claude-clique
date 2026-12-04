#!/usr/bin/env python3
"""extremes.py OUTDIR -- final testing step B: every option that takes a value, at 0, 1 and a huge value (time-like
options: 2 s), as the configuration list of a copy of tests/one_case.sh written to OUTDIR/one_case_ext.sh."""
import os, re, sys
D = os.path.dirname(os.path.abspath(__file__))
out = sys.argv[1]; os.makedirs(out, exist_ok=True)
main = open(os.path.join(D, '..', 'src', 'main.cpp')).read()
opts = sorted(set(re.findall(r'strcmp\(a, "([^"]+)"\) && i \+ 1 < argc', main)))
skip = {'-k', '-t', '-o', '-p', '--map', '--dump-nodes', '--iso-stat', '--order'}
timelike = {'--htime', '--lstime', '--ils', '--tabucol', '--ortho-time', '--race', '--race-pre', '--race-mis', '--order-mis',
            '--finder-share'}
cfgs = []
for o in opts:
    if o in skip: continue
    for v in ('0', '1', '2' if o in timelike else '1000000'):
        cfgs.append('%s %s' % (o, v))
cfgs += ['--order col', '--order deg', '--order mis', '--iso-stat 0 0', '--iso-stat 0 1000000', '--dump-nodes /dev/null 1000000',
         '-p 1000000', '-t 1000000']
src = open(os.path.join(D, 'one_case.sh')).read()
m = re.search(r'for cfg in (.*?); do', src, re.S)
new = src[:m.start(1)] + ' '.join('"%s"' % c for c in cfgs) + src[m.end(1):]
new = new.replace('d=$(dirname "$0")', 'd=%s' % D)
open(os.path.join(out, 'one_case_ext.sh'), 'w').write(new)
print(len(cfgs), 'configurations')
