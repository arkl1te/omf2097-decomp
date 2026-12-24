#!/usr/bin/env python3
"""How much of the program is hand-written, and which generated functions to rewrite next. Functions that only network play
needs are counted apart, as they stay as they are.

Usage: progress.py [N]   (N candidates, ranked by callers, then size)"""
import collections
import glob
import os
import re
import sys

GEN = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'recomp', 'gen')
rep = {l.split()[0] for l in open(os.path.join(GEN, 'replaced.txt'))}
network = set()
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'symbols.txt')):
    w = l.partition('#')[0].split()
    if w[:1] == ['part'] and '%06x' % int(w[2], 16) in rep:
        rep.add('%06x' % int(w[1], 16))
    if w[:1] == ['func'] and 'network' in w[3:]:
        network.add('%06x' % int(w[1], 16))
size, mod, name, calls = {}, {}, {}, collections.defaultdict(set)
for f in glob.glob(os.path.join(GEN, '*.c')):
    m0 = os.path.basename(f)[:-2]
    if m0 in ('dispatch', 'adapters'):
        continue
    for m in re.finditer(r'/\* (\S+) @ 0x([0-9a-f]+)[^\n]*\*/\nvoid \S+\(void\) \{\n(.*?)\n\}\n', open(f).read(), re.S):
        a = m.group(2)
        name[a], mod[a] = m.group(1), m0
        size[a] = len(re.findall(r'// [0-9a-f]{6}', m.group(3)))
        calls[a] = {c.replace('_abi', '') for c in re.findall(r'CALL\((\w+),', m.group(3))}
byname = {v: k for k, v in name.items()}
callers = collections.defaultdict(set)
for a, cs in calls.items():
    for c in cs:
        if c in byname:
            callers[byname[c]].add(a)
game = [a for a in name if mod[a] != 'clib' and a not in network]
done = [a for a in game if a in rep]
print(f'game code: {len(done)}/{len(game)} functions, {sum(size[a] for a in done)}/{sum(size[a] for a in game)} '
      f'instructions hand-written ({100 * sum(size[a] for a in done) / sum(size[a] for a in game):.1f}%)')
print(f'for network play only: {len(network)} functions, {sum(size[a] for a in network)} instructions')
n = int(sys.argv[1]) if len(sys.argv) > 1 else 30
rows = sorted(((len(callers[a]), -size[a], a) for a in game if a not in rep), reverse=True)
for c, s, a in rows[:n]:
    unnamed = sum(1 for x in calls[a] if x.startswith('f_'))
    print(f'{a} {name[a]:28s} {mod[a]:9s} callers {c:3d} insns {-s:5d} unnamed callees {unnamed}')
