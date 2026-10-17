"""Control-flow recovery for the flattened MASTER.DAT image.

Recursive descent from the LE entry point, seeded and extended with LE fixup
information: every absolute 32-bit reference in the program is a fixup, so code
pointers (callbacks, vtables, jump tables) can be found exactly instead of guessed.
"""
import bisect
import os
import struct
import sys
from collections import defaultdict

import capstone
from capstone import x86 as X

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import le_flatten  # noqa: E402

# Instructions that never appear in Watcom game code: decoding one means we are in data.
IMPLAUSIBLE = {'sysret', 'sysenter', 'sysexit', 'arpl', 'daa', 'das', 'aaa', 'aas', 'aam', 'aad',
               'sldt', 'lcall', 'ljmp', 'int1', 'into', 'bound', 'hlt', 'salc', 'xlatb', 'lsl',
               'verr', 'verw', 'lar', 'lgdt', 'lidt', 'ltr', 'str', 'smsw', 'lmsw', 'clts', 'invd',
               'wbinvd', 'rdmsr', 'wrmsr', 'rdtsc', 'cpuid', 'ud2', 'icebp', 'retf', 'iret'}

JCC = {'je', 'jne', 'jb', 'jae', 'jbe', 'ja', 'jl', 'jge', 'jle', 'jg', 'js', 'jns',
       'jo', 'jno', 'jp', 'jnp', 'jcxz', 'jecxz', 'loop', 'loope', 'loopne'}


class Image:
    def __init__(self, path):
        img, meta = le_flatten.flatten(open(path, 'rb').read())
        self.data = img
        self.base = meta['load_base']
        self.entry = meta['entry']
        self.initial_esp = meta['initial_esp']
        self.objects = meta['objects']
        code = self.objects[0]
        self.code_lo, self.code_hi = code['base'], code['base'] + code['vsize']
        self.fixups = dict(meta['fixups'])            # source -> target
        self.fixup_src = sorted(self.fixups)

    def is_code(self, a):
        return self.code_lo <= a < self.code_hi

    def u32(self, a):
        return struct.unpack_from('<I', self.data, a - self.base)[0]

    def fixups_in(self, lo, hi):
        i = bisect.bisect_left(self.fixup_src, lo)
        out = []
        while i < len(self.fixup_src) and self.fixup_src[i] < hi:
            out.append(self.fixup_src[i])
            i += 1
        return out


class Program:
    def __init__(self, image):
        self.im = image
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.insns = {}                 # addr -> capstone insn
        self.owner = {}                 # byte addr -> insn addr (for overlap detection)
        self.func_entries = set()
        self.labels = set()             # jump targets
        self.jump_tables = {}           # jmp insn addr -> [targets]
        self.unresolved = []            # (addr, text) indirect jumps without a table
        self.bad = []                   # decode failures / jumps outside code
        self.data_in_code = set()       # bytes of jump tables inside the code object
        self.rejected = set()           # pointer targets judged to be data
        self.getpc_calls = set()        # calls whose return address is consumed as a data pointer

    def decode(self, a):
        if a in self.insns:
            return self.insns[a]
        off = a - self.im.base
        ins = next(self.md.disasm(bytes(self.im.data[off:off + 16]), a, 1), None)
        if ins is None:
            return None
        self.insns[a] = ins
        for b in range(a, a + ins.size):
            self.owner.setdefault(b, a)
        return ins

    def fixups_consistent(self, ins):
        """Every fixup inside an instruction must sit exactly on its imm or disp field."""
        ok = set()
        if getattr(ins, 'imm_offset', 0):
            ok.add(ins.address + ins.imm_offset)
        if getattr(ins, 'disp_offset', 0):
            ok.add(ins.address + ins.disp_offset)
        return all(f in ok for f in self.im.fixups_in(ins.address, ins.address + ins.size))

    def is_getpc_thunk(self, target):
        """call X where X starts with pop: the call never returns to the next instruction."""
        if not self.im.is_code(target):
            return False
        off = target - self.im.base
        ins = next(self.md.disasm(bytes(self.im.data[off:off + 16]), target, 1), None)
        return ins is not None and ins.mnemonic == 'pop'

    def jump_table(self, ins):
        """jmp dword ptr [disp + reg*4] where disp is a fixup into a table of code pointers."""
        op = ins.operands[0]
        if op.type != X.X86_OP_MEM or (op.mem.base == 0 and op.mem.index == 0):
            return None
        table = op.mem.disp & 0xFFFFFFFF
        targets = []
        a = table
        while a in self.im.fixups and self.im.is_code(self.im.fixups[a]):
            if a in self.owner:                     # ran into decoded code
                break
            targets.append(self.im.fixups[a])
            self.data_in_code.update(range(a, a + 4))
            a += 4
        return targets or None

    def explore(self, seeds):
        work = list(seeds)
        while work:
            a = work.pop()
            while True:
                if not self.im.is_code(a):
                    self.bad.append((a, 'flow leaves code object'))
                    break
                if a in self.insns:
                    break
                ins = self.decode(a)
                if ins is None:
                    self.bad.append((a, 'decode failed'))
                    break
                if not self.fixups_consistent(ins):
                    self.bad.append((a, f'fixup misaligned in {ins.mnemonic} {ins.op_str}'))
                m = ins.mnemonic.replace('notrack ', '')
                nxt = a + ins.size
                op0 = ins.operands[0] if ins.operands else None
                if m == 'call':
                    if op0.type == X.X86_OP_IMM:
                        t = op0.imm & 0xFFFFFFFF
                        if t not in self.func_entries:
                            self.func_entries.add(t)
                            work.append(t)
                        if self.is_getpc_thunk(t):
                            self.getpc_calls.add(a)
                            break
                    a = nxt
                    continue
                if m == 'jmp':
                    if op0.type == X.X86_OP_IMM:
                        t = op0.imm & 0xFFFFFFFF
                        self.labels.add(t)
                        work.append(t)
                    else:
                        tbl = self.jump_table(ins)
                        if tbl:
                            self.jump_tables[a] = tbl
                            self.labels.update(tbl)
                            work.extend(tbl)
                        else:
                            self.unresolved.append((a, f'{m} {ins.op_str}'))
                    break
                if m in JCC:
                    t = op0.imm & 0xFFFFFFFF
                    self.labels.add(t)
                    work.append(t)
                    a = nxt
                    continue
                if m in ('ret', 'retf', 'iretd', 'iret', 'hlt'):
                    break
                a = nxt

    def plausible(self, seed, limit=4000):
        """Speculatively decode from seed (not following calls); reject anything that looks like data."""
        seen = set()
        work = [seed]
        while work:
            a = work.pop()
            while a not in seen:
                if len(seen) > limit:
                    return True
                if not self.im.is_code(a) or a in self.data_in_code:
                    return False
                if a in self.insns:
                    break                               # joined confirmed code at an instruction start
                if a in self.owner:
                    return False                        # lands inside a confirmed instruction
                off = a - self.im.base
                ins = next(self.md.disasm(bytes(self.im.data[off:off + 16]), a, 1), None)
                if ins is None or ins.mnemonic in IMPLAUSIBLE or not self.fixups_consistent(ins):
                    return False
                if ins.bytes[:2] == b'\x00\x00':
                    return False                        # add [eax], al: zero padding
                seen.add(a)
                m = ins.mnemonic.replace('notrack ', '')
                if m in ('ret', 'iretd'):
                    break
                if m == 'jmp':
                    if ins.operands[0].type == X.X86_OP_IMM:
                        work.append(ins.operands[0].imm & 0xFFFFFFFF)
                    break
                if m in JCC:
                    work.append(ins.operands[0].imm & 0xFFFFFFFF)
                if m == 'call' and ins.operands[0].type == X.X86_OP_IMM:
                    t = ins.operands[0].imm & 0xFFFFFFFF
                    if not self.im.is_code(t):
                        return False
                    if self.is_getpc_thunk(t):
                        break
                a += ins.size
        return True

    def code_pointer_seeds(self):
        """Fixups whose target is code and whose source is data, a pointer immediate or a table."""
        seeds = set()
        for src, tgt in self.im.fixups.items():
            if not self.im.is_code(tgt) or tgt in self.insns or tgt in self.rejected:
                continue
            if not self.im.is_code(src) or (src not in self.owner and src not in self.data_in_code):
                # Pointer stored in the data object or in a table inside code: may point at data.
                if self.plausible(tgt):
                    seeds.add(tgt)
                else:
                    self.rejected.add(tgt)
                continue
            ia = self.owner.get(src)
            if ia is None:
                continue
            ins = self.insns[ia]
            # Immediate operand (mov reg, offset f / push offset f / mov [x], offset f) = code pointer.
            # Memory displacement into code = table reference, handled by jump_table().
            if ins.imm_offset and ia + ins.imm_offset == src:
                # Immediate pointer: a callback, or a data table that happens to live in code.
                if self.plausible(tgt):
                    seeds.add(tgt)
                else:
                    self.rejected.add(tgt)
        return seeds

    def int_stub_tables(self):
        """Watcom int386() calls into a table of `int N; ret` stubs at table + 3*N."""
        code = bytes(self.im.data[self.im.code_lo - self.im.base:self.im.code_hi - self.im.base])
        stubs = set()
        k = code.find(b'\xcd\x00\xc3\xcd\x01\xc3')
        while k >= 0:
            for n in range(256):
                a = k + 3 * n
                if code[a:a + 3] in (bytes([0xCD, n, 0xC3]), b'\xcc\x90\xc3'):
                    stubs.add(self.im.code_lo + a)
            k = code.find(b'\xcd\x00\xc3\xcd\x01\xc3', k + 1)
        return stubs

    def run(self, extra_seeds=()):
        extra_seeds = set(extra_seeds) | self.int_stub_tables()
        self.func_entries.add(self.im.entry)
        seeds = {self.im.entry, *extra_seeds}
        self.func_entries.update(extra_seeds)
        while seeds:
            self.explore(seeds)
            new = self.code_pointer_seeds() - set(self.insns)
            self.func_entries.update(new)
            seeds = new
        return self


def main():
    from collections import Counter
    im = Image(sys.argv[1])
    p = Program(im).run()
    covered = len(p.owner)
    print(f'functions {len(p.func_entries)}  insns {len(p.insns)}  '
          f'bytes {covered:#x}/{im.code_hi - im.code_lo:#x} ({100 * covered / (im.code_hi - im.code_lo):.1f}%)')
    print(f'jump tables {len(p.jump_tables)}  unresolved indirect jmps {len(p.unresolved)}  bad {len(p.bad)}')
    for u in p.unresolved[:15]:
        print('  unresolved', hex(u[0]), u[1])
    for b in p.bad[:15]:
        print('  bad', hex(b[0]), b[1])
    overlap = [a for a in p.insns if p.owner[a] != a]
    print('overlapping insn starts', len(overlap))
    c = Counter()
    pre = Counter()
    for ins in p.insns.values():
        c[ins.mnemonic] += 1
        for b in ins.prefix:
            if b:
                pre[hex(b)] += 1
    print('mnemonics', len(c))
    print(' '.join(f'{m}:{n}' for m, n in c.most_common()))
    print('prefixes', dict(pre))


if __name__ == '__main__':
    main()
