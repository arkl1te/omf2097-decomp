#!/usr/bin/env python3
"""Static recompiler: x86-32 (Watcom flat model) -> C.

Every guest function becomes `void NAME(void)` operating on the global CPU state `cpu` and the
flat guest memory (see runtime/cpu.h for the macros). Names come from symbols.txt; unnamed
functions are f_XXXXXX. Output is split into one file per original source module.

Usage: translate.py MASTER.DAT out_dir [--asm]
"""
import os
import re
import sys
from collections import defaultdict

from capstone import x86 as X

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyze import Image, Program, JCC  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))

CF, ZF, SF, OF = 1, 2, 4, 8
ALL = CF | ZF | SF | OF
EXIT_LIVE = CF | ZF | SF | OF        # flags assumed live when control leaves a function

COND = {  # suffix -> (C expression on the flag variables, flags used)
    'o': ('cpu.of', OF), 'no': ('!cpu.of', OF),
    'b': ('cpu.cf', CF), 'ae': ('!cpu.cf', CF),
    'e': ('cpu.zf', ZF), 'ne': ('!cpu.zf', ZF),
    'be': ('(cpu.cf | cpu.zf)', CF | ZF), 'a': ('!(cpu.cf | cpu.zf)', CF | ZF),
    's': ('cpu.sf', SF), 'ns': ('!cpu.sf', SF),
    'l': ('(cpu.sf != cpu.of)', SF | OF), 'ge': ('(cpu.sf == cpu.of)', SF | OF),
    'le': ('(cpu.zf | (cpu.sf != cpu.of))', ZF | SF | OF),
    'g': ('(!cpu.zf & (cpu.sf == cpu.of))', ZF | SF | OF),
}

REG = {
    'eax': 'EAX', 'ecx': 'ECX', 'edx': 'EDX', 'ebx': 'EBX', 'esp': 'ESP', 'ebp': 'EBP', 'esi': 'ESI', 'edi': 'EDI',
    'ax': 'AX', 'cx': 'CX', 'dx': 'DX', 'bx': 'BX', 'sp': 'SP', 'bp': 'BP', 'si': 'SI', 'di': 'DI',
    'al': 'AL', 'cl': 'CL', 'dl': 'DL', 'bl': 'BL', 'ah': 'AH', 'ch': 'CH', 'dh': 'DH', 'bh': 'BH',
    'cs': 'cpu.cs', 'ds': 'cpu.ds', 'es': 'cpu.es', 'fs': 'cpu.fs', 'gs': 'cpu.gs', 'ss': 'cpu.ss',
}
SEGS = {'cs', 'ds', 'es', 'fs', 'gs', 'ss'}
SEG_PREFIX = {'ds': 'M', 'ss': 'S', 'cs': 'S', 'es': 'ES', 'fs': 'FS', 'gs': 'GS'}
UT = {1: 'uint8_t', 2: 'uint16_t', 4: 'uint32_t', 8: 'uint64_t'}
ST = {1: 'int8_t', 2: 'int16_t', 4: 'int32_t', 8: 'int64_t'}
SIGN = {1: '0x80u', 2: '0x8000u', 4: '0x80000000u'}
ALU_OP = {'add': '+', 'sub': '-', 'and': '&', 'or': '|', 'xor': '^'}


class Unsupported(Exception):
    pass


# ---- symbols ------------------------------------------------------------------------
class Symbols:
    def __init__(self, path):
        self.func = {}          # addr -> name
        self.func_note = {}
        self.hooked = set()
        self.replaced = {}      # addr -> (return type, [(param type, param name)]): hand-written in src/
        self.stack_only = set()
        self.dead = set()       # code that nothing reaches, left out
        self.data = []          # (addr, size, name)
        self.modules = []       # (name, first function, last function)
        for raw in open(path):
            line, _, note = raw.partition('#')
            parts = line.split()
            if not parts:
                continue
            if parts[0] == 'func':
                a = int(parts[1], 16)
                self.func[a] = parts[2]
                self.func_note[a] = note.strip()
                if 'hook' in parts[3:]:
                    self.hooked.add(a)
                if 'replace' in parts[3:]:
                    proto = line.split(' replace ', 1)[1].strip()
                    if proto == 'isr':
                        self.replaced[a] = ('isr', [])
                        continue
                    stack_only = proto.startswith('stack ')
                    if stack_only:              # all arguments on the stack ([esp+4] first), callee pops
                        proto = proto[6:]
                        self.stack_only.add(a)
                    m = re.match(r'^([\w ]+?)\s*\((.*)\)$', proto)
                    if not m:
                        raise SystemExit(f'symbols.txt: bad prototype for {parts[2]}: {proto}')
                    params = []
                    for prm in filter(None, (x.strip() for x in m.group(2).split(','))):
                        if prm == 'void':
                            continue
                        typ, _, pname = prm.rpartition(' ')
                        params.append((typ.strip(), pname))
                    self.replaced[a] = (m.group(1).strip(), params)
            elif parts[0] == 'dead':
                self.dead.add(int(parts[1], 16))
            elif parts[0] == 'module':
                self.modules.append((parts[1], int(parts[2], 16), int(parts[3], 16)))
            elif parts[0] == 'data':
                self.data.append((int(parts[1], 16), int(parts[2]), parts[3]))
        self.data.sort()
        names = list(self.func.values()) + [d[2] for d in self.data]
        dup = {n for n in names if names.count(n) > 1}
        if dup:
            raise SystemExit(f'symbols.txt: duplicate names {dup}')

    def data_at(self, a):
        """(name, offset) of the data symbol containing address a, or None."""
        lo, hi = 0, len(self.data)
        while lo < hi:
            mid = (lo + hi) // 2
            if self.data[mid][0] <= a:
                lo = mid + 1
            else:
                hi = mid
        if lo:
            addr, size, name = self.data[lo - 1]
            if a < addr + max(size, 1):
                return name, a - addr
        return None


SYMS = None


def fname(a):
    """C name generated code uses to call the guest function at a."""
    if a in SYMS.replaced:
        return f'{SYMS.func[a]}_abi'
    return SYMS.func.get(a) or f'f_{a:06x}'


def original(a):
    """C name of the generated version of a replaced function; with `hook` as well it has a wrapper in runtime/hooks.c."""
    return ('hook_' if a in SYMS.hooked else 'guest_') + SYMS.func[a]


RET_BITS = {'void': 0, 'uint8_t': 8, 'int8_t': 8, 'char': 8, 'uint16_t': 16, 'int16_t': 16}


def adapter(a):
    """Register-ABI glue for a hand-written function: Watcom passes EAX, EDX, EBX, ECX."""
    name = SYMS.func[a]
    ret, params = SYMS.replaced[a]
    if ret == 'isr':      # interrupt handler: everything preserved, returns with iretd
        return (f'void {name}_abi(void) {{\n  ORIGINAL_IF_CHOSEN({original(a)});\n  FN_ENTER(0x{a:x}u);\n  uint32_t saved_eax = EAX;\n  {name}();\n'
                f'  EAX = saved_eax;\n  cpu.ret = POP32(); cpu.cs = (uint16_t)POP32(); set_eflags(POP32());\n}}\n')
    # Arguments 5 and up are on the stack (the callee pops them), above the return address.
    if a in SYMS.stack_only:
        srcs = [f'S32(ESP + {4 * (i + 1)})' for i in range(len(params))]
    else:
        srcs = ['EAX', 'EDX', 'EBX', 'ECX'] + [f'S32(ESP + {4 * (i + 1)})' for i in range(len(params) - 4)]
    call = f'{name}(' + ', '.join(f'({t}){r}' for (t, _), r in zip(params, srcs)) + ')'
    bits = RET_BITS.get(ret, 32)
    store = {0: f'{call};', 8: f'AL = (uint8_t){call};', 16: f'AX = (uint16_t){call};'}.get(bits, f'EAX = (uint32_t){call};')
    nstack = len(params) if a in SYMS.stack_only else max(0, len(params) - 4)
    ret_stmt = f'RET_N({4 * nstack});' if nstack else 'RET();'
    return f'void {name}_abi(void) {{\n  ORIGINAL_IF_CHOSEN({original(a)});\n  FN_ENTER(0x{a:x}u);\n  {store}\n  {ret_stmt}\n}}\n'



def lab(a):
    return f'L_{a:06x}'


def hexs(v, size=4):
    """Unsigned constant of the given operand size."""
    v &= (1 << (8 * size)) - 1
    if v < 10:
        return str(v)
    return f'0x{v:x}u' if size == 4 and v >= 0x80000000 else f'0x{v:x}'


def signed(v, size):
    v &= (1 << (8 * size)) - 1
    return v - (1 << (8 * size)) if v >> (8 * size - 1) else v


def c_string(b):
    s = b.decode('latin-1')
    out = s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n').replace('\r', '\\r').replace('\t', '\\t')
    return ''.join(ch if 32 <= ord(ch) < 127 or ch == '\\' else f'\\x{ord(ch):02x}' for ch in out)


class FuncGen:
    def __init__(self, prog, entry, asm=False):
        self.p = prog
        self.im = prog.im
        self.entry = entry
        self.asm = asm
        self.body = []
        self.collect()

    # ---- control flow -------------------------------------------------
    def succ(self, a):
        """(intra-function successors, is_exit) for instruction a."""
        ins = self.p.insns[a]
        m = self.mn(ins)
        nxt = a + ins.size
        op0 = ins.operands[0] if ins.operands else None
        if m in ('ret', 'retf', 'iretd', 'hlt'):
            return [], True
        if m == 'jmp' and self.is_far(ins):
            return [], True
        if m == 'jmp':
            if op0.type == X.X86_OP_IMM:
                t = op0.imm & 0xFFFFFFFF
                return ([t] if self.inside(t) else []), not self.inside(t)
            if a in self.p.jump_tables:
                ts = self.p.jump_tables[a]
                return [t for t in ts if self.inside(t)], True
            return [], True
        if m in JCC:
            t = op0.imm & 0xFFFFFFFF
            out = [x for x in (t, nxt) if self.inside(x)]
            return out, len(out) < 2
        if m == 'call' and a in self.p.getpc_calls:
            return [], True
        return ([nxt] if self.inside(nxt) else []), not self.inside(nxt)

    def inside(self, t):
        """Is target t part of this function's body (vs a tail call to another function)?"""
        if t == self.entry:
            return True
        if t in self.p.func_entries:
            return False
        return t in self.p.insns

    def collect(self):
        seen = set()
        work = [self.entry]
        while work:
            a = work.pop()
            if a in seen or a not in self.p.insns:
                continue
            seen.add(a)
            s, _ = self.succ(a)
            work.extend(s)
        self.body = sorted(seen)
        self.bodyset = seen

    def liveness(self):
        live_in = {a: 0 for a in self.body}
        live_out = {a: 0 for a in self.body}
        changed = True
        while changed:
            changed = False
            for a in reversed(self.body):
                ins = self.p.insns[a]
                s, ex = self.succ(a)
                out = EXIT_LIVE if ex else 0
                for t in s:
                    out |= live_in.get(t, EXIT_LIVE)
                gen, kill = self.flag_effect(ins)
                inn = gen | (out & ~kill)
                if out != live_out[a] or inn != live_in[a]:
                    live_out[a], live_in[a] = out, inn
                    changed = True
        return live_out

    # ---- instruction metadata ---------------------------------------
    @staticmethod
    def mn(ins):
        m = ins.mnemonic
        if m.startswith('notrack '):
            m = m[8:]
        return m

    def flag_effect(self, ins):
        """(flags read, flags definitely written)."""
        m = self.mn(ins)
        base = m.split()[-1]
        if base in ('add', 'sub', 'cmp', 'neg', 'and', 'or', 'xor', 'test'):
            return 0, ALL
        if base in ('adc', 'sbb'):
            return CF, ALL
        if base in ('inc', 'dec'):
            return 0, ZF | SF | OF
        if base in ('shl', 'sal', 'shr', 'sar', 'shld', 'shrd'):
            cnt = ins.operands[-1]
            if cnt.type == X.X86_OP_IMM and (cnt.imm & 31):
                return 0, ALL
            return 0, 0
        if base in ('rol', 'ror'):
            return 0, 0
        if base in ('rcl', 'rcr'):
            return CF, 0
        if base in ('imul', 'mul'):
            return 0, ALL
        if base in ('div', 'idiv'):
            return 0, 0
        if base == 'bsr':
            return 0, ZF
        if base in ('aam', 'aad'):
            return 0, ZF | SF
        if base[:-1] in ('movs', 'stos', 'lods', 'scas', 'cmps') and base[-1] in 'bwd':
            rep = self.rep_prefix(ins)
            if base.startswith(('scas', 'cmps')):
                return 0, (0 if rep else ALL)
            return 0, 0
        if base.startswith('set') or (base.startswith('j') and base[1:] in COND):
            return COND[base[3:] if base.startswith('set') else base[1:]][1], 0
        if base in ('loope', 'loopne'):
            return ZF, 0
        if base in ('stc', 'clc'):
            return 0, CF
        if base == 'cmc':
            return CF, CF
        if base in ('pushfd', 'pushf', 'lahf'):
            return ALL, 0
        if base in ('popfd', 'popf'):
            return 0, ALL
        if base == 'sahf':
            return 0, CF | ZF | SF
        if base in ('int', 'call', 'int3', 'lsl', 'verr', 'verw', 'lar'):
            return 0, ALL
        if base == 'bt':
            return 0, CF
        return 0, 0

    # ---- operands --------------------------------------------------------
    def data_ref(self, a, size=None):
        """Absolute address a as C text: a data symbol name (+ offset) or a hex constant."""
        sym = SYMS.data_at(a)
        if sym:
            name, off = sym
            return name if not off else f'{name} + {off}'
        return hexs(a)

    def addr(self, ins, mem):
        """Address expression of a memory operand, without the segment base."""
        parts = []
        if mem.base:
            parts.append(REG[ins.reg_name(mem.base)])
        if mem.index:
            idx = REG[ins.reg_name(mem.index)]
            parts.append(idx if mem.scale == 1 else f'{idx} * {mem.scale}')
        disp = mem.disp & 0xFFFFFFFF
        if not parts:
            return self.data_ref(disp)
        if disp:
            sym = SYMS.data_at(disp) if disp >= 0x10000 else None
            if sym:
                parts.insert(0, self.data_ref(disp))
            elif signed(disp, 4) < 0:
                return ' + '.join(parts) + f' - {hexs(-signed(disp, 4))}'
            else:
                parts.append(hexs(disp))
        return ' + '.join(parts)

    def seg_of(self, ins, mem):
        if mem.segment:
            return ins.reg_name(mem.segment)
        b = ins.reg_name(mem.base) if mem.base else None
        return 'ss' if b in ('esp', 'ebp') else 'ds'

    def mref(self, ins, op, size=None):
        """A memory operand as an lvalue, e.g. M32(EBX + 8)."""
        size = size or op.size
        return f'{SEG_PREFIX[self.seg_of(ins, op.mem)]}{8 * size}({self.addr(ins, op.mem)})'

    def ea(self, ins, op, with_seg=True):
        """Linear address of a memory operand (for instructions that need it as a value)."""
        a = self.addr(ins, op.mem)
        seg = self.seg_of(ins, op.mem)
        if with_seg and seg not in ('cs', 'ss'):
            return f'(uint32_t)(SEGBASE_{seg.upper()} + {a})'
        return f'(uint32_t)({a})'

    def imm(self, ins, op, size):
        v = op.imm & ((1 << (8 * size)) - 1)
        if size == 4 and ins.address + ins.imm_offset in self.im.fixups:
            if self.im.is_code(v) and v in self.p.func_entries:
                self.note = f'&{fname(v)}'
            else:
                s = self.string_at(v)
                if s is not None:
                    self.note = f'"{s}"'
                return self.data_ref(v)
        return hexs(v, size)

    def string_at(self, a):
        off = a - self.im.base
        if not (0 <= off < len(self.im.data)):
            return None
        end = self.im.data.find(b'\x00', off, off + 200)
        if end < 0 or end - off < 2:
            return None
        b = bytes(self.im.data[off:end])
        if sum(32 <= c < 127 or c in (9, 10, 13) for c in b) < len(b):
            return None
        s = c_string(b)
        return s if len(s) <= 48 else s[:45] + '...'

    def rd(self, ins, op, size=None):
        size = size or op.size
        if op.type == X.X86_OP_REG:
            n = ins.reg_name(op.reg)
            return f'(uint16_t){REG[n]}' if n in SEGS else REG[n]
        if op.type == X.X86_OP_IMM:
            return self.imm(ins, op, size)
        if op.type == X.X86_OP_MEM:
            return self.mref(ins, op, size)
        raise Unsupported('operand')

    def srd(self, ins, op, size):
        """Operand read as a signed value."""
        if op.type == X.X86_OP_IMM:
            return str(signed(op.imm, size))
        return f'({ST[size]}){self.rd(ins, op, size)}'

    def wr(self, ins, op, val):
        if op.type == X.X86_OP_REG:
            n = ins.reg_name(op.reg)
            if n in SEGS:
                return f'seg_load(SEG_{n.upper()}, {val});'
            return f'{REG[n]} = {val};'
        if op.type == X.X86_OP_MEM:
            return f'{self.mref(ins, op)} = {val};'
        raise Unsupported('write operand')

    def ea_decl(self, ins):
        for op in ins.operands:
            if op.type == X.X86_OP_MEM:
                return f'uint32_t ea = {self.ea(ins, op)}; '
        return ''

    # ---- flag helpers -----------------------------------------------------
    @staticmethod
    def zs(live, n):
        out = ''
        if live & ZF:
            out += 'cpu.zf = (r == 0); '
        if live & SF:
            out += f'cpu.sf = (r >> {8 * n - 1}) & 1; '
        return out

    # ---- fused compare-and-branch ---------------------------------------------
    def fused_cond(self, ins, cc):
        """C condition for `ins` (cmp/test or an ALU op) followed by jCC/setCC, or None."""
        base = self.mn(ins).split()[-1]
        ops = ins.operands
        if base == 'cmp':
            d, s = ops
            n = d.size
            a, b = self.rd(ins, d), self.rd(ins, s, n)
            sa, sb = self.srd(ins, d, n), self.srd(ins, s, n)
            return {'e': f'{a} == {b}', 'ne': f'{a} != {b}', 'b': f'{a} < {b}', 'ae': f'{a} >= {b}',
                    'be': f'{a} <= {b}', 'a': f'{a} > {b}', 'l': f'{sa} < {sb}', 'ge': f'{sa} >= {sb}',
                    'le': f'{sa} <= {sb}', 'g': f'{sa} > {sb}',
                    's': f'({ST[n]})({UT[n]})({a} - {b}) < 0', 'ns': f'({ST[n]})({UT[n]})({a} - {b}) >= 0'}.get(cc)
        if base == 'test':
            d, s = ops
            n = d.size
            same = d.type == s.type == X.X86_OP_REG and d.reg == s.reg
            x = self.rd(ins, d) if same else f'({self.rd(ins, d)} & {self.rd(ins, s, n)})'
            sx = f'({ST[n]}){x}'
            return {'e': f'{x} == 0', 'ne': f'{x} != 0', 's': f'{sx} < 0', 'ns': f'{sx} >= 0', 'l': f'{sx} < 0',
                    'ge': f'{sx} >= 0', 'le': f'{sx} <= 0', 'g': f'{sx} > 0', 'be': f'{x} == 0', 'a': f'{x} != 0',
                    'b': '0', 'ae': '1', 'o': '0', 'no': '1'}.get(cc)
        if base in ('add', 'sub', 'and', 'or', 'xor', 'inc', 'dec', 'neg'):
            d = ops[0]
            n = d.size
            x = self.rd(ins, d)
            sx = f'({ST[n]}){x}'
            conds = {'e': f'{x} == 0', 'ne': f'{x} != 0', 's': f'{sx} < 0', 'ns': f'{sx} >= 0'}
            if base in ('and', 'or', 'xor'):        # these clear OF and CF
                conds.update({'l': f'{sx} < 0', 'ge': f'{sx} >= 0', 'le': f'{sx} <= 0', 'g': f'{sx} > 0',
                              'be': f'{x} == 0', 'a': f'{x} != 0'})
            return conds.get(cc)
        return None

    def plan_fusion(self, live, labels):
        """Map jCC/setCC address -> (flag-producer address, condition text) where it can be fused."""
        fused = {}
        for a in self.body:
            ins = self.p.insns[a]
            nxt = a + ins.size
            if nxt not in self.bodyset or nxt in labels:
                continue
            j = self.p.insns[nxt]
            jm = self.mn(j)
            if jm in JCC and jm[1:] in COND:
                cc = jm[1:]
            elif jm.startswith('set') and jm[3:] in COND:
                cc = jm[3:]
            else:
                continue
            if live[nxt] & ALL:
                continue                         # the flags are needed again after the branch
            base = self.mn(ins).split()[-1]
            if base in ('cmp', 'test', 'add', 'sub', 'and', 'or', 'xor', 'inc', 'dec', 'neg') and \
                    not (base in ('xor', 'sub') and ins.operands[0].type == ins.operands[-1].type == X.X86_OP_REG
                         and ins.operands[0].reg == ins.operands[-1].reg and len(ins.operands) == 2):
                self.note = None
                cond = self.fused_cond(ins, cc)
                if cond is not None:
                    fused[nxt] = (a, cond)
        return fused

    # ---- emission -----------------------------------------------------------
    def gen(self):
        live = self.liveness()
        name = f'guest_{SYMS.func[self.entry]}' if self.entry in SYMS.hooked | set(SYMS.replaced) else fname(self.entry)
        labels = set()
        for a in self.body:
            s, _ = self.succ(a)
            for t in s:
                if t != a + self.p.insns[a].size or self.is_jump(self.p.insns[a]):
                    labels.add(t)
        if self.body[0] != self.entry:
            labels.add(self.entry)
        fused = self.plan_fusion(live, labels)
        producers = {src: jcc for jcc, (src, _) in fused.items()}
        self.fused = fused

        items = []     # ('label', addr) | ('goto', text) | ('insn', addr, code, note)
        if self.body[0] != self.entry:
            items.append(('goto', f'goto {lab(self.entry)};'))
        prev_falls_to = None
        for a in self.body:
            ins = self.p.insns[a]
            if prev_falls_to is not None and prev_falls_to != a:
                items.append(('goto', f'goto {lab(prev_falls_to)};'))
                labels.add(prev_falls_to)
            self.note = None
            try:
                if a in producers:
                    base = self.mn(ins).split()[-1]
                    code = '' if base in ('cmp', 'test') else self.insn(ins, 0)
                else:
                    code = self.insn(ins, live[a])
            except Unsupported as e:
                code = f'UNIMPL(0x{a:x}, "{ins.mnemonic} {ins.op_str}");'
                self.p.unsupported[f'{ins.mnemonic} ({e})'] += 1
            note = self.note
            if self.asm:
                note = f'{ins.mnemonic} {ins.op_str}' + (f'  {note}' if note else '')
            items.append(('insn', a, code, note))
            s, ex = self.succ(a)
            nxt = a + ins.size
            falls = nxt in s and not self.is_jump(ins)
            if self.falls_through(ins) and not falls:
                # Falls through into another function's entry: tail call.
                if nxt in self.p.func_entries:
                    items.append(('goto', f'{fname(nxt)}(); return;'))
                else:
                    items.append(('goto', f'jump_indirect(0x{nxt:x}u); return;'))
                prev_falls_to = None
            else:
                prev_falls_to = nxt if falls else None
        if prev_falls_to is not None:
            items.append(('goto', f'goto {lab(prev_falls_to)};'))
            labels.add(prev_falls_to)

        out = []
        for it in items:
            if it[0] == 'insn' and it[1] in labels:
                out.append(('label', it[1]))
            out.append(it)
        return self.render(name, self.count_blocks(out))

    def render(self, name, items):
        note = SYMS.func_note.get(self.entry)
        head = f'/* {fname(self.entry)} @ 0x{self.entry:06x}' + (f': {note}' if note else '') + ' */'
        lines = [head, f'void {name}(void) {{', f'  FN_ENTER(0x{self.entry:x}u);']
        for it in items:
            if it[0] == 'label':
                lines.append(f'{lab(it[1])}:')
            elif it[0] in ('goto', 'raw'):
                lines.append(f'  {it[1]}')
            else:
                _, a, code, note = it
                if not code:
                    continue           # a compare folded into the branch that follows
                text = f'  {code}'
                comment = f'// {a:06x}' + (f' {note}' if note else '')
                pad = max(2, 64 - len(text))
                lines.append(text + ' ' * pad + comment)
        lines.append('}')
        return '\n'.join(lines) + '\n'

    @staticmethod
    def count_blocks(items):
        """Put ICOUNT(n) before each straight-line run of n guest instructions. A run ends at a
        label, a bare goto, or an instruction that can jump or return."""
        out, start, n = [], None, 0
        for it in items:
            if it[0] == 'insn':
                if start is None:
                    start, n = len(out), 0
                    out.append(None)
                out.append(it)
                n += 1
                if 'goto ' in it[2] or 'return' in it[2] or 'RET' in it[2]:
                    out[start], start = ('raw', f'ICOUNT({n});'), None
            else:
                if start is not None:
                    out[start], start = ('raw', f'ICOUNT({n});'), None
                out.append(it)
        assert start is None
        return out

    @staticmethod
    def rep_prefix(ins):
        """Repeat prefix from the raw prefix bytes: capstone omits it from some mnemonics (f2 a5 -> movsd)."""
        pre = set()
        for b in ins.bytes:                  # capstone reports no prefix at all for f2 a5
            if b not in (0x66, 0x67, 0xF0, 0xF2, 0xF3, 0x26, 0x2E, 0x36, 0x3E, 0x64, 0x65):
                break
            pre.add(b)
        if 0xF2 in pre:
            return 'repne'
        if 0xF3 in pre:
            return 'repe' if ins.mnemonic.split()[-1][:-1] in ('scas', 'cmps') else 'rep'
        return ''

    @staticmethod
    def is_far(ins):
        """FF /3 (call m16:32) and FF /5 (jmp m16:32); capstone reports them as near."""
        return ins.opcode[0] == 0xFF and ((ins.modrm >> 3) & 7) in (3, 5)

    def is_jump(self, ins):
        return self.mn(ins) == 'jmp'

    def falls_through(self, ins):
        m = self.mn(ins)
        if m in ('ret', 'retf', 'iretd', 'jmp', 'hlt'):
            return False
        if m == 'call' and ins.address in self.p.getpc_calls:
            return False
        return True

    def goto(self, a, t):
        """Statement transferring control to t (label, or tail call to another function)."""
        poll = f'IRQ_POLL_AT(0x{a:x}u); ' if t <= a else ''
        if t in self.bodyset:
            return f'{{ {poll}goto {lab(t)}; }}' if poll else f'goto {lab(t)};'
        if t in self.p.func_entries:
            return f'{{ {fname(t)}(); return; }}'
        return f'{{ jump_indirect(0x{t:x}u); return; }}'

    def insn(self, ins, live):
        m = self.mn(ins)
        ops = ins.operands
        a = ins.address
        nxt = a + ins.size
        parts = m.split()
        base = parts[-1]

        # ---- control flow ----
        if base == 'jmp' and not self.is_far(ins):
            op = ops[0]
            if op.type == X.X86_OP_IMM:
                return self.goto(a, op.imm & 0xFFFFFFFF)
            tgt = self.rd(ins, op, 4)
            if a in self.p.jump_tables:
                cases = ' '.join(f'case 0x{t:x}: {self.goto(a, t)}' for t in sorted(set(self.p.jump_tables[a])))
                return f'switch ({tgt}) {{ {cases} default: jump_indirect({tgt}); return; }}'
            return f'jump_indirect({tgt}); return;'
        if base in JCC:
            t = ops[0].imm & 0xFFFFFFFF
            if base in ('loop', 'loope', 'loopne'):
                cond = {'loop': '', 'loope': ' && cpu.zf', 'loopne': ' && !cpu.zf'}[base]
                return f'if (--ECX != 0{cond}) {self.goto(a, t)}'
            if base == 'jecxz':
                return f'if (ECX == 0) {self.goto(a, t)}'
            if base == 'jcxz':
                return f'if (CX == 0) {self.goto(a, t)}'
            cond = self.fused[a][1] if a in self.fused else COND[base[1:]][0]
            return f'if ({cond}) {self.goto(a, t)}'
        if base in ('call', 'jmp') and self.is_far(ins):
            decl = self.ea_decl(ins)
            if base == 'call':
                return (f'{{ {decl}uint32_t t = RD32(ea); uint16_t sel = RD16(ea + 4); PUSH32(cpu.cs); '
                        f'seg_load(SEG_CS, sel); CALL_INDIRECT(t, 0x{nxt:x}); }}')
            return f'{{ {decl}uint32_t t = RD32(ea); seg_load(SEG_CS, RD16(ea + 4)); jump_indirect(t); return; }}'
        if base == 'retf':
            n = ops[0].imm if ops else 0
            return f'cpu.ret = POP32(); seg_load(SEG_CS, (uint16_t)POP32()); ESP += {n}; return;'
        if base == 'call':
            op = ops[0]
            if op.type == X.X86_OP_IMM:
                t = op.imm & 0xFFFFFFFF
                if t in self.p.func_entries:
                    call = f'CALL({fname(t)}, 0x{nxt:x});'
                else:
                    call = f'CALL_INDIRECT(0x{t:x}, 0x{nxt:x});'
                if a in self.p.getpc_calls:
                    call += ' return;'
                return call
            return f'CALL_INDIRECT({self.rd(ins, op, 4)}, 0x{nxt:x});'
        if base == 'ret':
            n = ops[0].imm if ops else 0
            return f'RET_N({n});' if n else 'RET();'
        if base == 'iretd':
            return 'cpu.ret = POP32(); cpu.cs = (uint16_t)POP32(); set_eflags(POP32()); return;'
        if base in ('int', 'int3', 'int1'):
            n = ops[0].imm if ops else 3
            return f'cpu_int(0x{n:x}, 0x{nxt:x});'
        if base == 'hlt':
            return 'UNIMPL(0x%x, "hlt"); return;' % a

        # ---- data movement ----
        if base == 'mov':
            d, s = ops
            return self.wr(ins, d, self.rd(ins, s, d.size if s.type == X.X86_OP_IMM else None))
        if base in ('movzx', 'movsx'):
            d, s = ops
            v = self.rd(ins, s)
            return self.wr(ins, d, v if base == 'movzx' else f'({ST[s.size]}){v}')
        if base == 'lea':
            d, s = ops
            return self.wr(ins, d, self.addr(ins, s.mem))
        if base == 'xchg':
            d, s = ops
            n = d.size
            if d.type == X.X86_OP_MEM or s.type == X.X86_OP_MEM:
                mop = d if d.type == X.X86_OP_MEM else s
                rop = s if mop is d else d
                return (f'{{ {self.ea_decl(ins)}{UT[n]} t = RD{8 * n}(ea); WR{8 * n}(ea, {self.rd(ins, rop)}); '
                        f'{self.wr(ins, rop, "t")} }}')
            return f'{{ {UT[n]} t = {self.rd(ins, d)}; {self.wr(ins, d, self.rd(ins, s))} {self.wr(ins, s, "t")} }}'
        if base == 'push':
            op = ops[0]
            if op.type == X.X86_OP_IMM:
                return f'PUSH32({self.imm(ins, op, 4)});'
            if op.size == 2 and not (op.type == X.X86_OP_REG and ins.reg_name(op.reg) in SEGS):
                return f'PUSH16({self.rd(ins, op)});'
            return f'PUSH32({self.rd(ins, op)});'
        if base == 'pop':
            op = ops[0]
            if op.type == X.X86_OP_REG and ins.reg_name(op.reg) in SEGS:
                return self.wr(ins, op, '(uint16_t)POP32()')
            pop = 'POP16()' if op.size == 2 else 'POP32()'
            if op.type == X.X86_OP_MEM:
                return f'{{ {UT[op.size]} v = {pop}; {self.wr(ins, op, "v")} }}'
            return self.wr(ins, op, pop)
        if base == 'pushal':
            return ('{ uint32_t t = ESP; PUSH32(EAX); PUSH32(ECX); PUSH32(EDX); PUSH32(EBX); PUSH32(t); '
                    'PUSH32(EBP); PUSH32(ESI); PUSH32(EDI); }')
        if base == 'popal':
            return ('EDI = POP32(); ESI = POP32(); EBP = POP32(); ESP += 4; EBX = POP32(); EDX = POP32(); '
                    'ECX = POP32(); EAX = POP32();')
        if base == 'pushfd':
            return 'PUSH32(get_eflags());'
        if base == 'popfd':
            return 'set_eflags(POP32());'
        if base == 'lahf':
            return 'AH = (uint8_t)get_eflags();'
        if base == 'sahf':
            return 'cpu.cf = AH & 1; cpu.zf = (AH >> 6) & 1; cpu.sf = (AH >> 7) & 1;'
        if base == 'cwde':
            return 'EAX = (int16_t)AX;'
        if base == 'cbw':
            return 'AX = (int8_t)AL;'
        if base == 'cwd':
            return 'DX = (AX & 0x8000) ? 0xFFFF : 0;'
        if base in ('aam', 'aad'):
            imm = ops[0].imm & 0xFF if ops else 10
            if base == 'aam':
                if imm == 0:
                    raise Unsupported('aam 0')
                code = f'{{ uint8_t r = AL % {imm}; AH = AL / {imm}; AL = r; '
            else:
                code = f'{{ uint8_t r = (uint8_t)(AL + AH * {imm}); AL = r; AH = 0; '
            return code + self.zs(live, 1) + '}'
        if base == 'cdq':
            return 'EDX = (EAX & 0x80000000u) ? 0xFFFFFFFFu : 0;'
        if base in ('les', 'lds', 'lfs', 'lgs', 'lss'):
            d, s = ops
            seg = base[1:].upper()
            return (f'{{ {self.ea_decl(ins)}{self.wr(ins, d, f"RD{8 * d.size}(ea)")} '
                    f'seg_load(SEG_{seg}, RD16(ea + {d.size})); }}')
        if base.startswith('set'):
            cond = self.fused[a][1] if a in self.fused else COND[base[3:]][0]
            return self.wr(ins, ops[0], f'({cond})')
        if base == 'leave':
            return 'ESP = EBP; EBP = POP32();'
        if base == 'enter':
            size, level = ops[0].imm, ops[1].imm
            if level:
                raise Unsupported('enter with nesting')
            return f'PUSH32(EBP); EBP = ESP; ESP -= {size};'
        if base in ('nop', 'wait', 'fwait'):
            return ';'

        # ---- flags ----
        simple_flags = {'stc': 'cpu.cf = 1;', 'clc': 'cpu.cf = 0;', 'cmc': 'cpu.cf ^= 1;', 'cld': 'cpu.df = 0;',
                        'std': 'cpu.df = 1;', 'cli': 'cpu.iflag = 0;', 'sti': 'cpu.iflag = 1; IRQ_POLL();'}
        if base in simple_flags:
            return simple_flags[base]

        # ---- ALU ----
        if base in ('add', 'sub', 'cmp', 'adc', 'sbb', 'and', 'or', 'xor', 'test'):
            d, s = ops
            n = d.size
            t = UT[n]
            if base in ('xor', 'sub') and d.type == X.X86_OP_REG and s.type == X.X86_OP_REG and d.reg == s.reg:
                fl = ''.join(f for bit, f in ((CF, 'cpu.cf = 0; '), (OF, 'cpu.of = 0; '), (ZF, 'cpu.zf = 1; '),
                                             (SF, 'cpu.sf = 0; ')) if live & bit)
                return f'{self.wr(ins, d, "0")} {fl}'.strip()
            if not (live & ALL):
                if base in ('cmp', 'test'):
                    return ';'
                if base in ALU_OP:
                    if s.type == X.X86_OP_IMM and base in ('add', 'sub') and signed(s.imm, n) < 0:
                        flip = '-' if base == 'add' else '+'
                        return f'{self.rd(ins, d)} {flip}= {hexs(-signed(s.imm, n), n)};'
                    return f'{self.rd(ins, d)} {ALU_OP[base]}= {self.rd(ins, s, n)};'
            av, bv = self.rd(ins, d), self.rd(ins, s, n)
            expr = {'add': 'a + b', 'sub': 'a - b', 'cmp': 'a - b', 'adc': 'a + b + c', 'sbb': 'a - b - c',
                    'and': 'a & b', 'or': 'a | b', 'xor': 'a ^ b', 'test': 'a & b'}[base]
            code = f'{{ {t} a = {av}, b = {bv}; '
            if base in ('adc', 'sbb'):
                code += 'uint32_t c = cpu.cf; '
            code += f'{t} r = ({t})({expr}); '
            if base in ('add', 'adc'):
                if live & CF:
                    code += 'cpu.cf = (r < a) || (c && r == a); ' if base == 'adc' else 'cpu.cf = (r < a); '
                if live & OF:
                    code += f'cpu.of = (((a ^ r) & (b ^ r)) >> {8 * n - 1}) & 1; '
            elif base in ('sub', 'cmp', 'sbb'):
                if live & CF:
                    code += 'cpu.cf = (a < b) || (c && a == b); ' if base == 'sbb' else 'cpu.cf = (a < b); '
                if live & OF:
                    code += f'cpu.of = (((a ^ b) & (a ^ r)) >> {8 * n - 1}) & 1; '
            else:
                if live & CF:
                    code += 'cpu.cf = 0; '
                if live & OF:
                    code += 'cpu.of = 0; '
            code += self.zs(live, n)
            if base not in ('cmp', 'test'):
                code += self.wr(ins, d, 'r')
            return code + ' }'
        if base in ('inc', 'dec', 'neg', 'not'):
            d = ops[0]
            n = d.size
            t = UT[n]
            x = self.rd(ins, d)
            if base == 'not' or not (live & ALL):
                return {'inc': f'{x}++;', 'dec': f'{x}--;', 'neg': f'{x} = -{x};', 'not': f'{x} = ~{x};'}[base]
            expr = {'inc': 'a + 1', 'dec': 'a - 1', 'neg': '0 - a'}[base]
            code = f'{{ {t} a = {x}; {t} r = ({t})({expr}); '
            if base == 'inc' and live & OF:
                code += f'cpu.of = (r == {SIGN[n]}); '
            if base == 'dec' and live & OF:
                code += f'cpu.of = (a == {SIGN[n]}); '
            if base == 'neg':
                if live & CF:
                    code += 'cpu.cf = (a != 0); '
                if live & OF:
                    code += f'cpu.of = (a == {SIGN[n]}); '
            code += self.zs(live, n)
            return code + self.wr(ins, d, 'r') + ' }'
        if base in ('shl', 'sal', 'shr', 'sar'):
            d, c = ops
            n = d.size
            t = UT[n]
            bits = 8 * n
            if c.type == X.X86_OP_IMM and (c.imm & 31) == 0:
                return ';'
            x = self.rd(ins, d)
            if not (live & ALL):
                k = str(c.imm & 31) if c.type == X.X86_OP_IMM else '(CL & 31)'
                if base in ('shl', 'sal'):
                    return f'{x} <<= {k};' if n == 4 else f'{x} = (uint32_t){x} << {k};'
                if base == 'shr':
                    return f'{x} >>= {k};'
                return f'{x} = ({ST[n]}){x} >> {k};'
            cnt = f'({c.imm & 31})' if c.type == X.X86_OP_IMM else '(CL & 31)'
            code = f'{{ unsigned k = {cnt}; '
            if c.type != X.X86_OP_IMM:
                code += 'if (k) { '
            code += f'{t} a = {x}; {t} r; '
            if base in ('shl', 'sal'):
                code += f'r = ({t})((uint64_t)a << k); '
                if live & CF:
                    code += f'cpu.cf = (k <= {bits}) ? (((uint64_t)a >> ({bits} - k)) & 1) : 0; '
                if live & OF:
                    code += f'cpu.of = ((r >> {bits - 1}) & 1) ^ (((uint64_t)a >> ({bits} - k)) & 1); '
            elif base == 'shr':
                code += f'r = ({t})((uint64_t)a >> k); '
                if live & CF:
                    code += 'cpu.cf = ((uint64_t)a >> (k - 1)) & 1; '
                if live & OF:
                    code += f'cpu.of = (a >> {bits - 1}) & 1; '
            else:
                code += f'r = ({t})(({ST[n]})a >> (k > {bits - 1} ? {bits - 1} : k)); '
                if live & CF:
                    code += f'cpu.cf = ((int64_t)({ST[n]})a >> (k - 1)) & 1; '
                if live & OF:
                    code += 'cpu.of = 0; '
            code += self.zs(live, n) + self.wr(ins, d, 'r')
            if c.type != X.X86_OP_IMM:
                code += ' }'
            return code + ' }'
        if base in ('shld', 'shrd'):
            d, s, c = ops
            if d.size != 4:
                raise Unsupported('16-bit shld/shrd')
            cnt = f'({c.imm & 31})' if c.type == X.X86_OP_IMM else '(CL & 31)'
            if base == 'shld':
                body = ('uint32_t r = (uint32_t)((((uint64_t)a << 32 | b) << k) >> 32); '
                        'cpu.cf = (a >> (32 - k)) & 1; cpu.of = ((r ^ a) >> 31) & 1; ')
            else:
                body = ('uint32_t r = (uint32_t)((((uint64_t)b << 32) | a) >> k); '
                        'cpu.cf = (a >> (k - 1)) & 1; cpu.of = ((r ^ a) >> 31) & 1; ')
            return (f'{{ unsigned k = {cnt}; if (k) {{ uint32_t a = {self.rd(ins, d)}, b = {self.rd(ins, s)}; '
                    f'{body}{self.zs(live, 4)}{self.wr(ins, d, "r")} }} }}')
        if base in ('rol', 'ror', 'rcl', 'rcr'):
            d, c = ops
            cnt = f'{c.imm & 31}' if c.type == X.X86_OP_IMM else '(CL & 31)'
            return self.wr(ins, d, f'op_{base}{8 * d.size}({self.rd(ins, d)}, {cnt})')
        if base == 'imul':
            if len(ops) == 1:
                s = ops[0]
                n = s.size
                v = self.rd(ins, s)
                if n == 4:
                    return (f'{{ int64_t r = (int64_t)(int32_t)EAX * (int32_t){v}; '
                            f'EAX = (uint32_t)r; EDX = (uint32_t)((uint64_t)r >> 32); '
                            f'cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = (EAX >> 31) & 1; }}')
                if n == 2:
                    return (f'{{ int32_t r = (int32_t)(int16_t)AX * (int16_t){v}; '
                            f'AX = (uint16_t)r; DX = (uint16_t)((uint32_t)r >> 16); '
                            f'cpu.cf = cpu.of = (r != (int16_t)r); cpu.zf = ((uint16_t)r == 0); cpu.sf = (AX >> 15) & 1; }}')
                return (f'{{ int16_t r = (int16_t)(int8_t)AL * (int8_t){v}; AX = (uint16_t)r; '
                        f'cpu.cf = cpu.of = (r != (int8_t)r); cpu.zf = ((uint8_t)r == 0); cpu.sf = (AL >> 7) & 1; }}')
            d = ops[0]
            s1, s2 = (ops[0], ops[1]) if len(ops) == 2 else (ops[1], ops[2])
            n = d.size
            if not (live & ALL):
                return self.wr(ins, d, f'(uint32_t){self.rd(ins, s1)} * {self.rd(ins, s2, n)}')
            wide = 'int64_t' if n == 4 else 'int32_t'
            return (f'{{ {wide} r = ({wide})({ST[n]}){self.rd(ins, s1)} * ({wide})({ST[n]}){self.rd(ins, s2, n)}; '
                    f'cpu.cf = cpu.of = (r != ({ST[n]})r); cpu.zf = (({UT[n]})r == 0); '
                    f'cpu.sf = (({UT[n]})r >> {8 * n - 1}) & 1; {self.wr(ins, d, "r")} }}')
        if base == 'mul':
            s = ops[0]
            n = s.size
            v = self.rd(ins, s)
            if n == 4:
                return (f'{{ uint64_t r = (uint64_t)EAX * {v}; EAX = (uint32_t)r; '
                        f'EDX = (uint32_t)(r >> 32); cpu.cf = cpu.of = (EDX != 0); cpu.zf = (EAX == 0); cpu.sf = EAX >> 31; }}')
            if n == 2:
                return (f'{{ uint32_t r = (uint32_t)AX * {v}; AX = (uint16_t)r; '
                        f'DX = (uint16_t)(r >> 16); cpu.cf = cpu.of = (DX != 0); cpu.zf = (AX == 0); cpu.sf = AX >> 15; }}')
            return (f'{{ uint16_t r = (uint16_t)AL * {v}; AX = r; '
                    f'cpu.cf = cpu.of = (AH != 0); cpu.zf = (AL == 0); cpu.sf = AL >> 7; }}')
        if base in ('div', 'idiv'):
            s = ops[0]
            return f'op_{base}{8 * s.size}({self.rd(ins, s)}, 0x{a:x});'
        if base == 'bsr':
            d, s = ops
            return (f'{{ uint32_t v = {self.rd(ins, s)}; if (v) {{ cpu.zf = 0; '
                    f'{self.wr(ins, d, "31 - __builtin_clz(v)")} }} else cpu.zf = 1; }}')

        # ---- strings ----
        if base[:-1] in ('movs', 'stos', 'lods', 'scas', 'cmps') and base[-1] in 'bwd':
            n = {'b': 1, 'w': 2, 'd': 4}[base[-1]]
            src_seg = 'SEGBASE_DS'
            for op in ops:
                if op.type == X.X86_OP_MEM and op.mem.segment and ins.reg_name(op.mem.base) == 'esi':
                    src_seg = f'SEGBASE_{ins.reg_name(op.mem.segment).upper()}'
            rep = {'': '', 'rep': 'rep_', 'repe': 'repe_', 'repne': 'repne_'}[self.rep_prefix(ins)]
            if base[:-1] in ('movs', 'stos', 'lods') and rep:
                rep = 'rep_'
            return f'op_{rep}{base[:-1]}{8 * n}({src_seg});'

        # ---- I/O ----
        if base == 'in':
            d, p = ops
            port = self.rd(ins, p) if p.type == X.X86_OP_REG else f'0x{p.imm:x}'
            return self.wr(ins, d, f'io_in{8 * d.size}({port})')
        if base == 'out':
            p, s = ops
            port = self.rd(ins, p) if p.type == X.X86_OP_REG else f'0x{p.imm:x}'
            return f'io_out{8 * s.size}({port}, {self.rd(ins, s)});'

        # ---- system ----
        if base in ('lsl', 'lar', 'verr', 'verw'):
            if base in ('verr', 'verw'):
                return f'cpu.zf = op_verr({self.rd(ins, ops[0])});'
            d, s = ops
            return (f'{{ uint32_t v; cpu.zf = op_{base}({self.rd(ins, s)}, &v); '
                    f'if (cpu.zf) {{ {self.wr(ins, d, "v")} }} }}')

        # ---- x87 ----
        if base.startswith('f'):
            return self.fpu(ins, base, ops)
        raise Unsupported(base)

    @staticmethod
    def fpu_arith_reg(ins):
        """Register-form fadd/fmul/fsub(r)/fdiv(r)(p), decoded from the opcode bytes: the operand
        order and the sub/subr, div/divr naming of the DC/DE forms are easy to get wrong from the
        mnemonic text (one-operand 'faddp st(1)' is ST(1) = ST(1) + ST(0), then pop)."""
        op0 = next(b for b in ins.bytes if b in (0xD8, 0xDC, 0xDE))
        modrm = ins.bytes[ins.bytes.index(op0) + 1]
        r, i = (modrm >> 3) & 7, modrm & 7
        if op0 == 0xD8:      # ST(0) = ST(0) op ST(i)
            d, s = 0, i
            kind = {0: '+', 1: '*', 4: '-', 5: 'r-', 6: '/', 7: 'r/'}[r]
        else:                # DC: ST(i) = ST(i) op ST(0); DE: the same, then pop
            d, s = i, 0
            kind = {0: '+', 1: '*', 4: 'r-', 5: '-', 6: 'r/', 7: '/'}[r]
        expr = f'ST({s}) {kind[1]} ST({d})' if kind[0] == 'r' else f'ST({d}) {kind} ST({s})'
        return f'ST({d}) = {expr};' + (' fpu_pop();' if op0 == 0xDE else '')

    def fpu(self, ins, base, ops):
        decl = self.ea_decl(ins)

        def st(op):
            return int(ins.reg_name(op.reg)[3:-1])

        def memval(op):
            if op.size == 4:
                return 'RDF32(ea)'
            if op.size == 8:
                return 'RDF64(ea)'
            if op.size == 10:
                return 'RDF80(ea)'
            raise Unsupported('fpu mem size')

        if base == 'fld':
            op = ops[0]
            if op.type == X.X86_OP_REG:
                return f'fpu_push(ST({st(op)}));'
            return f'{{ {decl}fpu_push({memval(op)}); }}'
        if base == 'fild':
            op = ops[0]
            return f'{{ {decl}fpu_push((double)({ST[op.size]})RD{8 * op.size}(ea)); }}'
        if base in ('fst', 'fstp'):
            op = ops[0]
            pop = ' fpu_pop();' if base == 'fstp' else ''
            if op.type == X.X86_OP_REG:
                return f'ST({st(op)}) = ST(0);{pop}'
            w = {4: 'WRF32', 8: 'WRF64', 10: 'WRF80'}[op.size]
            return f'{{ {decl}{w}(ea, ST(0));{pop} }}'
        if base in ('fistp', 'fist'):
            op = ops[0]
            pop = ' fpu_pop();' if base == 'fistp' else ''
            return f'{{ {decl}WR{8 * op.size}(ea, ({UT[op.size]})({ST[op.size]})fpu_round(ST(0)));{pop} }}'
        consts = {'fld1': '1.0', 'fldz': '0.0', 'fldln2': '0.69314718055994530942', 'fldpi': '3.14159265358979323846',
                  'fldl2e': '1.44269504088896340736', 'fldl2t': '3.32192809488736234787', 'fldlg2': '0.30102999566398119521'}
        if base in consts:
            return f'fpu_push({consts[base]});'
        arith = {'fadd': '+', 'fsub': '-', 'fmul': '*', 'fdiv': '/'}
        rev = {'fsubr': 'fsub', 'fdivr': 'fdiv'}
        b0 = base.rstrip('p')
        if b0 in arith or b0 in rev:
            opch = arith[rev.get(b0, b0)]
            reverse = b0 in rev
            if ops and ops[-1].type == X.X86_OP_MEM:
                v = memval(ops[-1])
                return f'{{ {decl}double m = {v}; ST(0) = {"m " + opch + " ST(0)" if reverse else "ST(0) " + opch + " m"}; }}'
            return self.fpu_arith_reg(ins)
        if base == 'fchs':
            return 'ST(0) = -ST(0);'
        if base == 'fabs':
            return 'ST(0) = fabs(ST(0));'
        if base == 'fsqrt':
            return 'ST(0) = sqrt(ST(0));'
        if base == 'fprem':
            return 'fpu_fprem();'
        if base == 'fptan':
            return 'ST(0) = tan(ST(0)); fpu_push(1.0); fpu_clear_c2();'
        if base == 'fyl2x':
            return 'ST(1) = ST(1) * log2(ST(0)); fpu_pop();'
        if base == 'frndint':
            return 'ST(0) = fpu_round(ST(0));'
        if base == 'ftst':
            return 'fpu_compare(ST(0), 0.0);'
        if base in ('fcom', 'fcomp', 'fcompp', 'fucom', 'fucomp', 'fucompp'):
            if base.endswith('pp'):
                return 'fpu_compare(ST(0), ST(1)); fpu_pop(); fpu_pop();'
            if not ops:
                other = 'ST(1)'
            elif ops[0].type == X.X86_OP_MEM:
                other = memval(ops[0])
            else:
                other = f'ST({st(ops[0])})'
            pop = ' fpu_pop();' if base.endswith('p') else ''
            return f'{{ {decl}fpu_compare(ST(0), {other});{pop} }}'
        if base in ('fnstsw', 'fstsw'):
            op = ops[0]
            if op.type == X.X86_OP_REG:
                return 'AX = fpu_status();'
            return f'{{ {decl}WR16(ea, fpu_status()); }}'
        if base in ('fnstcw', 'fstcw'):
            return f'{{ {decl}WR16(ea, cpu.fpu_cw); }}'
        if base == 'fldcw':
            return f'{{ {decl}cpu.fpu_cw = RD16(ea); }}'
        if base in ('fninit', 'finit'):
            return 'fpu_init();'
        if base in ('fnsave', 'fsave'):
            return f'{{ {decl}fpu_save(ea); fpu_init(); }}'
        if base == 'frstor':
            return f'{{ {decl}fpu_restore(ea); }}'
        if base == 'fxch':
            i = st(ops[0]) if ops else 1
            return f'{{ double t = ST(0); ST(0) = ST({i}); ST({i}) = t; }}'
        if base in ('fnclex', 'fclex'):
            return 'cpu.fpu_sw &= 0x7f00;'
        raise Unsupported(base)


# ---- modules -----------------------------------------------------------------------
def assign_modules(p, entries):
    """Guess each function's original source file. Each module's assert/error calls reference
    its own file name string, and the linker laid modules out in order, so the functions that
    reference "foo.cpp" anchor the ranges; functions between anchors are attributed to the
    nearer anchor. Code after the last game module is the Watcom C runtime."""
    im = p.im
    anchors = []          # (function entry, module)
    data = bytes(im.data)
    targets = {}
    for src, tgt in im.fixups.items():
        targets.setdefault(tgt, []).append(src)
    for m in re.finditer(rb'([a-z0-9_]+)\.cpp\x00', data):
        a = im.base + m.start()
        mod = m.group(1).decode()
        for src in targets.get(a, []):
            if im.is_code(src) and src in p.owner:
                anchors.append((p.owner[src], mod))
    func_of = {}
    for e in entries:
        func_of[e] = e
    starts = sorted(entries)

    def containing(addr):
        import bisect
        i = bisect.bisect_right(starts, addr) - 1
        return starts[max(i, 0)]

    first = {}
    last = {}
    for ins_addr, mod in anchors:
        f = containing(ins_addr)
        first[mod] = min(first.get(mod, f), f)
        last[mod] = max(last.get(mod, f), f)
    spans = sorted((first[m], last[m], m) for m in first)
    clib_start = max(last.values())
    clib_start = next((e for e in starts if e > clib_start), clib_start)
    # The Watcom runtime begins at the first function after the last game module that the
    # runtime's own startup code reaches; approximate with the first function after scramble.cpp.
    callers = defaultdict(set)
    callees = defaultdict(set)
    for a, ins in p.insns.items():
        if ins.mnemonic in ('call', 'jmp') and ins.operands and ins.operands[0].type == X.X86_OP_IMM:
            t = ins.operands[0].imm & 0xFFFFFFFF
            if t in p.func_entries:
                c = containing(a)
                callers[t].add(c)
                callees[c].add(t)
    module = {}
    gaps = {}            # function -> (module before the gap, module after it)
    for e in starts:
        if e >= clib_start:
            module[e] = 'clib'
            continue
        inside = [m for lo, hi, m in spans if lo <= e <= hi]
        if inside:
            module[e] = inside[0]
            continue
        before = [(hi, m) for lo, hi, m in spans if hi < e]
        after = [(lo, m) for lo, hi, m in spans if lo > e]
        gaps[e] = (max(before)[1] if before else None, min(after)[1] if after else None)
    # A gap between two anchored modules belongs to one of them (the linker keeps each module's
    # code together). Decide by what the function calls (a module calls its own helpers), then by
    # who calls it, then by distance.
    for _ in range(4):
        for e, (mb, ma) in gaps.items():
            votes = defaultdict(int)
            for c in callees[e]:
                if module.get(c) is not None and module.get(c) in (mb, ma):
                    votes[module[c]] += 2
            for c in callers[e]:
                if c != e and module.get(c) is not None and module.get(c) in (mb, ma):
                    votes[module[c]] += 1
            if votes:
                module[e] = max(votes.items(), key=lambda kv: kv[1])[0]
    for e, (mb, ma) in gaps.items():
        if e in module:
            continue
        if mb is None or ma is None:
            module[e] = mb or ma or 'misc'
            continue
        hb = max(hi for lo, hi, m in spans if hi < e)
        la = min(lo for lo, hi, m in spans if lo > e)
        module[e] = mb if e - hb <= la - e else ma
    for mod, lo, hi in SYMS.modules:
        module.update({e: mod for e in starts if lo <= e <= hi})
    return module


def main():
    global SYMS
    args = [x for x in sys.argv[1:] if not x.startswith('--')]
    asm = '--asm' in sys.argv
    src, out = args[0], args[1]
    os.makedirs(out, exist_ok=True)
    SYMS = Symbols(os.path.join(HERE, 'symbols.txt'))
    im = Image(src)
    p = Program(im).run(extra_seeds=[a for a in SYMS.func if im.is_code(a)])
    p.unsupported = defaultdict(int)
    p.func_entries -= SYMS.dead
    entries = sorted(p.func_entries & set(p.insns))
    for e in entries:                       # int386x stubs: "int N; ret"
        b = im.data[e - im.base:e - im.base + 3]
        if b[0] == 0xCD and b[2] == 0xC3 and e not in SYMS.func:
            SYMS.func[e] = f'w_int_{b[1]:02x}'
        elif bytes(b) == b'\xcc\x90\xc3' and e not in SYMS.func:
            SYMS.func[e] = 'w_int_03'
    for a in SYMS.func:
        if a not in p.func_entries:
            print(f'warning: symbols.txt names 0x{a:x} ({SYMS.func[a]}), which is not a function entry')
    module = assign_modules(p, entries)

    for f in os.listdir(out):
        if f.endswith('.c'):
            os.remove(os.path.join(out, f))
    by_module = defaultdict(list)
    for e in entries:
        by_module[module[e]].append(e)
    files = []
    total_lines = 0
    for mod, funcs in sorted(by_module.items(), key=lambda kv: kv[1][0]):
        name = f'{mod}.c'
        with open(os.path.join(out, name), 'w') as f:
            src_name = 'Watcom C/C++ runtime library' if mod == 'clib' else f'{mod}.cpp'
            f.write(f'/* Generated by tools/recomp/translate.py - do not edit.\n'
                    f' * Recompiled from {src_name} (0x{funcs[0]:x}-0x{funcs[-1]:x}; module boundaries are\n'
                    f' * inferred). Each line ends with the address of the instruction it came from. */\n'
                    f'#include "cpu.h"\n#include "funcs.h"\n#include "symbols.h"\n\n')
            for e in funcs:
                text = FuncGen(p, e, asm).gen()
                total_lines += text.count('\n')
                f.write(text + '\n')
        files.append(name)
    with open(os.path.join(out, 'funcs.h'), 'w') as f:
        f.write('/* Generated - do not edit. */\n#pragma once\n#include <stdint.h>\n'
                'typedef uint32_t gptr;   /* a guest (32-bit linear) address */\n\n')
        for e in entries:
            f.write(f'void {fname(e)}(void);\n')
            if e in SYMS.hooked or e in SYMS.replaced:
                f.write(f'void guest_{SYMS.func[e]}(void);\n')
            if e in SYMS.hooked and e in SYMS.replaced:
                f.write(f'void hook_{SYMS.func[e]}(void);\n')
        f.write('\n/* Hand-written replacements (src/) */\n')
        for e, (ret, params) in sorted(SYMS.replaced.items()):
            plist = ', '.join(f'{t} {n}' for t, n in params) or 'void'
            f.write(f'{"void" if ret == "isr" else ret} {SYMS.func[e]}({plist});\n')
    with open(os.path.join(out, 'adapters.c'), 'w') as f:
        f.write('/* Generated - do not edit. Register-ABI entry points for the hand-written functions in src/. */\n'
                '#include "cpu.h"\n#include "funcs.h"\n\n')
        for e in sorted(SYMS.replaced):
            f.write(adapter(e) + '\n')
    with open(os.path.join(out, 'replaced.txt'), 'w') as f:
        for e, (ret, _) in sorted(SYMS.replaced.items()):
            f.write(f'{e:06x} {0 if ret == "isr" else RET_BITS.get(ret, 32)}\n')
    with open(os.path.join(out, 'symbols.h'), 'w') as f:
        f.write('/* Generated from tools/recomp/symbols.txt - do not edit. Guest addresses of named globals. */\n'
                '#pragma once\n')
        for addr, size, name in SYMS.data:
            f.write(f'#define {name} 0x{addr:x}u   /* {size} bytes */\n')
    with open(os.path.join(out, 'dispatch.c'), 'w') as f:
        f.write('/* Generated - do not edit. */\n#include "cpu.h"\n#include "funcs.h"\n\n')
        f.write('const struct guest_fn guest_fns[] = {\n')
        for e in entries:
            f.write(f'  {{0x{e:x}u, {fname(e)}}},\n')
        f.write('};\n')
        f.write(f'const unsigned guest_fn_count = {len(entries)};\n')
        f.write('\n/* Replaced functions: original and hand-written version (selftest.c). */\n')
        f.write('const struct replaced_fn replaced_fns[] = {\n')
        for e, (ret, params) in sorted(SYMS.replaced.items()):
            if ret != 'isr':
                f.write(f'  {{0x{e:x}u, {original(e)}, {fname(e)}, {RET_BITS.get(ret, 32)}, "{SYMS.func[e]}", {int(e in SYMS.stack_only)}}},\n')
        f.write('};\n')
        f.write(f'const unsigned replaced_fn_count = {sum(1 for r, _ in SYMS.replaced.values() if r != "isr")};\n')
        f.write('const struct replaced_fn replaced_isrs[] = {    /* interrupt handlers */\n')
        for e, (ret, _) in sorted(SYMS.replaced.items()):
            if ret == 'isr':
                f.write(f'  {{0x{e:x}u, guest_{SYMS.func[e]}, {SYMS.func[e]}_abi, 0, "{SYMS.func[e]}", 0}},\n')
        f.write('  {0}\n};\n')
        f.write(f'const uint32_t guest_entry = 0x{im.entry:x}u;\n')
        f.write(f'const uint32_t guest_initial_esp = 0x{im.initial_esp:x}u;\n')
        h = 1469598103934665603
        for b in im.data[im.code_lo - im.base:im.code_hi - im.base]:
            h = ((h ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
        f.write(f'const uint64_t guest_code_hash = 0x{h:016x}ull;\n')
    with open(os.path.join(out, 'sources.mk'), 'w') as f:
        f.write('GEN_SRCS = ' + ' '.join(files + ['dispatch.c', 'adapters.c']) + '\n')
    print(f'{len(entries)} functions, {len(files)} files, {total_lines} lines')
    for k, v in sorted(p.unsupported.items(), key=lambda kv: -kv[1]):
        print(f'  unsupported {k}: {v}')


if __name__ == '__main__':
    main()
