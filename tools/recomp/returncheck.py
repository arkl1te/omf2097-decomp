#!/usr/bin/env python3
"""Does any original code use a result that a hand-written function does not declare?

A function declared void (or with a narrow result) in symbols.txt leaves EAX (or AH) as it was. If the
original left something useful there, the original code that calls it goes wrong, and no self-test or replay
shows it, as they compare only the declared result. This follows the leftover value from each call through
the original code that can run next, and reports what uses it.

Usage: returncheck.py MASTER.DAT        (exit code 1 if it finds any)
"""
import os
import sys

from capstone import x86 as X

import translate as T

if len(sys.argv) != 2:
    sys.exit(__doc__)
T.SYMS = SY = T.Symbols(os.path.join(T.HERE, 'symbols.txt'))
im = T.Image(sys.argv[1])
p = T.Program(im).run(extra_seeds=[a for a in SY.func if im.is_code(a)])
F = {e: T.FuncGen(p, e) for e in sorted(p.func_entries & set(p.insns))}
B = {}                      # register name -> (full register, which of its 4 bytes)
for r in 'abcd':
    B[f'e{r}x'] = (f'e{r}x', 15); B[f'{r}x'] = (f'e{r}x', 3); B[f'{r}l'] = (f'e{r}x', 1); B[f'{r}h'] = (f'e{r}x', 2)
for r in ('si', 'di', 'bp'): B['e' + r] = ('e' + r, 15); B[r] = ('e' + r, 3)
def ev(ins):
    rd, wr = ins.regs_access(); n = ins.reg_name
    return [B[n(x)] for x in rd if n(x) in B], [B[n(x)] for x in wr if n(x) in B]
def tget(t, r): return dict(t).get(r, 0)
def tset(t, r, v):
    d = dict(t); d[r] = v
    return tuple(sorted((k, x) for k, x in d.items() if x))
def step(e, b, t):
    """(leftovers after the instruction, its use of one or None)"""
    ins = p.insns[b]; m = ins.mnemonic; ops = ins.operands; n = ins.reg_name
    reg = lambda o: B.get(n(o.reg)) if o.type == X.X86_OP_REG else None
    rd, wr = ev(ins)
    if m in ('xor', 'sub') and len(ops) == 2 and reg(ops[0]) and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
        r, k = reg(ops[0]); return tset(t, r, tget(t, r) & ~k), None
    if m == 'mov' and len(ops) == 2 and reg(ops[0]) and reg(ops[1]):
        (d, dk), (s, sk) = reg(ops[0]), reg(ops[1])
        v = tget(t, s) & sk
        if sk == 2: v >>= 1
        if dk == 2: v <<= 1
        return tset(t, d, tget(t, d) & ~dk | v), None
    if m == 'and' and reg(ops[0]) and ops[1].type == X.X86_OP_IMM:
        r, k = reg(ops[0]); imm = (ops[1].imm & 0xffffffff) << (8 if k == 2 else 0)
        keep = sum(1 << i for i in range(4) if imm >> (8 * i) & 0xff)
        v = tget(t, r) & k & keep
        if not v: return tset(t, r, tget(t, r) & ~k), None
    if m == 'int' : rd = [('eax', 2)]; wr = [('eax', 15)]
    for r, k in rd:
        if tget(t, r) & k: return t, f'{b:06x} {m} {ins.op_str}'
    for r, k in wr: t = tset(t, r, tget(t, r) & ~k)
    return t, None
def is_save(e, b):          # a push in the function's prologue (saving the register, not using it)
    a = e
    for _ in range(14):
        i = p.insns.get(a)
        if i is None: return False
        if a == b: return i.mnemonic == 'push'
        if i.mnemonic not in ('push',) and not (i.mnemonic in ('sub',) and 'esp' in i.op_str): return False
        a += i.size
    return False
callers = {}
for e, f in F.items():
    if e in SY.replaced: continue
    for b in f.body:
        i = p.insns[b]
        if i.mnemonic == 'call' and i.operands[0].type == X.X86_OP_IMM: callers.setdefault(i.operands[0].imm & 0xffffffff, []).append((e, b))
def follow(e, b, t):
    uses = set(); seen = set(); work = []
    for s in F[e].succ(b)[0]: work.append((e, s, t, 0))
    while work and len(seen) < 60000:
        e, a, t, depth = work.pop()
        if (e, a, t) in seen or not t: continue
        seen.add((e, a, t)); ins = p.insns[a]; m = ins.mnemonic; f = F[e]
        target = ins.operands[0].imm & 0xffffffff if m in ('call', 'jmp') and ins.operands and ins.operands[0].type == X.X86_OP_IMM else None
        if is_save(e, a): work.append((e, a + ins.size, t, depth)); continue
        if m == 'ret':
            if tget(t, 'eax'):
                for ce, cb in callers.get(e, []):
                    for s in F[ce].succ(cb)[0]: work.append((ce, s, (('eax', tget(t, 'eax')),), depth))
            continue
        if m == 'call' and target is not None:
            if target in SY.replaced:
                ret, prm = SY.replaced[target]
                for r, (ty, nm) in zip(('eax', 'edx', 'ebx', 'ecx'), prm):
                    bits = T.RET_BITS.get(ty, 32); k = 1 if bits == 8 else 3 if bits == 16 else 15
                    if target not in SY.stack_only and tget(t, r) & k and not nm.startswith('unused'): uses.add(f'{a:06x} argument {nm} of {SY.func[target]}')
            elif target in F: work.append((target, target, t, depth + 1))
            t = tset(t, 'eax', 0)            # results of the callee are looked at by its own check
            for s in f.succ(a)[0]: work.append((e, s, t, depth))
            continue
        if m == 'call':
            t2, u = step(e, a, t)
            if u: uses.add(u); continue
            t = tset(t, 'eax', 0)
            for s in f.succ(a)[0]: work.append((e, s, t, depth))
            continue
        if m == 'jmp' and target is not None and not f.inside(target):
            if target in F: work.append((target, target, t, depth))
            continue
        t, u = step(e, a, t)
        if u: uses.add(u); continue
        for s in f.succ(a)[0]: work.append((e, s, t, depth))
    return uses
sites = bad = 0
for t, (ret, _) in sorted(SY.replaced.items()):
    if ret == 'isr': continue
    bits = T.RET_BITS.get(ret, 32)
    if bits == 32: continue
    taint = {0: 3, 8: 2, 16: 0}[bits]       # the low 16 bits: compiled code often copies a meaningless upper half
    for e, b in callers.get(t, []):
        sites += 1; u = follow(e, b, (('eax', taint),))
        if u: bad += 1; print(f'{b:06x} {T.fname(e)} after {SY.func[t]} -> {ret}: ' + ' | '.join(sorted(u)[:4]))
print(f'{sites} calls checked, {bad} use a result that is not declared')
sys.exit(bad > 0)
