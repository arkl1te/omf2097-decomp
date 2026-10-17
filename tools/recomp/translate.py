#!/usr/bin/env python3
"""Static recompiler: x86-32 (Watcom flat model) -> C.

Every guest function becomes `void f_XXXXXX(void)` operating on the global CPU
state `cpu` and the flat guest memory. See runtime/cpu.h for the macros used.

Usage: translate.py MASTER.DAT out_dir
"""
import os
import sys
from collections import defaultdict

from capstone import x86 as X

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyze import Image, Program, JCC  # noqa: E402

CF, ZF, SF, OF = 1, 2, 4, 8
ALL = CF | ZF | SF | OF
EXIT_LIVE = CF | ZF | SF | OF        # flags assumed live when control leaves a function

COND = {  # suffix -> (C expression, flags used)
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
UT = {1: 'uint8_t', 2: 'uint16_t', 4: 'uint32_t', 8: 'uint64_t'}
ST = {1: 'int8_t', 2: 'int16_t', 4: 'int32_t', 8: 'int64_t'}
SIGN = {1: '0x80u', 2: '0x8000u', 4: '0x80000000u'}


class Unsupported(Exception):
    pass


# Guest functions with a host-side wrapper/replacement in runtime/hooks.c. The generated
# body is renamed guest_XXXXXX and the runtime defines f_XXXXXX.
HOOKED = {
    0x57370,    # elapsed-ticks query in the frame loop: sleep when no tick has passed
}


def fname(a):
    return f'f_{a:06x}'


def lab(a):
    return f'L_{a:06x}'


class FuncGen:
    def __init__(self, prog, entry):
        self.p = prog
        self.im = prog.im
        self.entry = entry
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
                return [t for t in ts if self.inside(t)], any(not self.inside(t) for t in ts) or True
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
    def regname(self, r):
        n = self.p.md.reg_name(r) if hasattr(self.p.md, 'reg_name') else None
        return n

    def ea(self, ins, op, with_seg=True):
        mem = op.mem
        parts = []
        if with_seg:
            seg = ins.reg_name(mem.segment) if mem.segment else None
            if seg is None:
                b = ins.reg_name(mem.base) if mem.base else None
                seg = 'ss' if b in ('esp', 'ebp') else 'ds'
            if seg not in ('cs', 'ss'):
                parts.append(f'SEGBASE_{seg.upper()}')
        if mem.base:
            parts.append(REG[ins.reg_name(mem.base)])
        if mem.index:
            idx = REG[ins.reg_name(mem.index)]
            parts.append(idx if mem.scale == 1 else f'{idx}*{mem.scale}')
        if mem.disp or not parts:
            parts.append(f'0x{mem.disp & 0xFFFFFFFF:x}u')
        return f'(uint32_t)({" + ".join(parts)})'

    def rd(self, ins, op, size=None, ea='ea'):
        size = size or op.size
        if op.type == X.X86_OP_REG:
            n = ins.reg_name(op.reg)
            if n in SEGS:
                return f'(uint16_t){REG[n]}'
            return REG[n]
        if op.type == X.X86_OP_IMM:
            return f'(({UT[size]})0x{op.imm & ((1 << (8 * size)) - 1):x}u)'
        if op.type == X.X86_OP_MEM:
            return f'RD{8 * size}({ea})'
        raise Unsupported('operand')

    def wr(self, ins, op, val, size=None, ea='ea'):
        size = size or op.size
        if op.type == X.X86_OP_REG:
            n = ins.reg_name(op.reg)
            if n in SEGS:
                return f'seg_load(SEG_{n.upper()}, (uint16_t)({val}));'
            return f'{REG[n]} = ({UT[size]})({val});'
        if op.type == X.X86_OP_MEM:
            return f'WR{8 * size}({ea}, ({UT[size]})({val}));'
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

    # ---- emission -----------------------------------------------------------
    def gen(self):
        live = self.liveness()
        name = f'guest_{self.entry:06x}' if self.entry in HOOKED else fname(self.entry)
        lines = [f'void {name}(void) {{', f'  FN_ENTER(0x{self.entry:x}u);']
        if self.body[0] != self.entry:
            lines.append(f'  goto {lab(self.entry)};')
        labels = set()
        for a in self.body:
            s, _ = self.succ(a)
            for t in s:
                if t != a + self.p.insns[a].size or self.is_jump(self.p.insns[a]):
                    labels.add(t)
        prev_falls_to = None
        for a in self.body:
            ins = self.p.insns[a]
            if a == self.entry and self.entry != self.body[0]:
                labels.add(a)
            if a in labels or (prev_falls_to is not None and prev_falls_to != a):
                labels.add(a)
            if prev_falls_to is not None and prev_falls_to != a:
                lines.append(f'  goto {lab(prev_falls_to)};')
                labels.add(prev_falls_to)
            if a in labels:
                lines.append(f'{lab(a)}:')
            try:
                code = self.insn(ins, live[a])
            except Unsupported as e:
                code = f'UNIMPL(0x{a:x}, "{ins.mnemonic} {ins.op_str}");'
                self.p.unsupported[f'{ins.mnemonic} ({e})'] += 1
            lines.append(f'  /* {a:06x} {ins.mnemonic} {ins.op_str} */ {code}')
            s, ex = self.succ(a)
            nxt = a + ins.size
            falls = nxt in s and not self.is_jump(ins)
            if self.falls_through(ins) and not falls and not self.handled_exit(ins):
                # Falls through into another function's entry: tail call.
                lines.append(f'  {fname(nxt) if nxt in self.p.func_entries else "jump_indirect"}'
                             f'({"" if nxt in self.p.func_entries else f"0x{nxt:x}u"}); return;')
                prev_falls_to = None
            else:
                prev_falls_to = nxt if falls else None
        if prev_falls_to is not None:
            lines.append(f'  goto {lab(prev_falls_to)};')
            labels.add(prev_falls_to)
        lines.append('}')
        # Insert labels that were only discovered as goto targets above.
        out = []
        have = {ln[:-1] for ln in lines if ln.startswith('L_') and ln.endswith(':')}
        for ln in lines:
            if ln.startswith('  /* '):
                a = int(ln[5:11], 16)
                if lab(a) in {lab(x) for x in labels} and lab(a) not in have:
                    out.append(f'{lab(a)}:')
                    have.add(lab(a))
            out.append(ln)
        return '\n'.join(self.count_blocks(out)) + '\n'

    @staticmethod
    def count_blocks(lines):
        """Put ICOUNT(n) before each straight-line run of n guest instructions. A run ends at a
        label, a bare goto, or an instruction that can jump or return."""
        out, start, n = [], None, 0
        for ln in lines:
            if ln.startswith('  /* '):
                if start is None:
                    start, n = len(out), 0
                    out.append(None)
                out.append(ln)
                n += 1
                code = ln[ln.index('*/') + 2:]
                if 'goto ' in code or 'return' in code:
                    out[start], start = f'  ICOUNT({n});', None
            else:
                if start is not None:
                    out[start], start = f'  ICOUNT({n});', None
                out.append(ln)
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
        m = self.mn(ins)
        return m == 'jmp'

    def falls_through(self, ins):
        m = self.mn(ins)
        if m in ('ret', 'retf', 'iretd', 'jmp', 'hlt'):
            return False
        if m == 'call' and ins.address in self.p.getpc_calls:
            return False
        return True

    def handled_exit(self, ins):
        return False

    def goto(self, a, t):
        """Statement transferring control to t (label, or tail call to another function)."""
        poll = f'IRQ_POLL_AT(0x{a:x}u); ' if t <= a else ''
        if t in self.bodyset and (t != self.entry or True):
            if t == self.entry and self.entry not in self.bodyset:
                return f'{{ {fname(t)}(); return; }}'
            return f'{{ {poll}goto {lab(t)}; }}'
        if t in self.p.func_entries:
            return f'{{ {fname(t)}(); return; }}'
        return f'{{ jump_indirect(0x{t:x}u); return; }}'

    def insn(self, ins, live):
        m = self.mn(ins)
        ops = ins.operands
        a = ins.address
        nxt = a + ins.size
        parts = m.split()
        prefix, base = (parts[0], parts[1]) if len(parts) == 2 else ('', parts[0])

        # ---- control flow ----
        if base == 'jmp' and not self.is_far(ins):
            op = ops[0]
            if op.type == X.X86_OP_IMM:
                return self.goto(a, op.imm & 0xFFFFFFFF)
            tgt = self.rd(ins, op, 4)
            decl = self.ea_decl(ins)
            if a in self.p.jump_tables:
                cases = ' '.join(f'case 0x{t:x}u: {self.goto(a, t)}' for t in sorted(set(self.p.jump_tables[a])))
                return f'{{ {decl}switch ({tgt}) {{ {cases} default: jump_indirect({tgt}); return; }} }}'
            return f'{{ {decl}uint32_t t = {tgt}; jump_indirect(t); return; }}'
        if base in JCC:
            t = ops[0].imm & 0xFFFFFFFF
            if base in ('loop', 'loope', 'loopne'):
                cond = {'loop': '', 'loope': ' && cpu.zf', 'loopne': ' && !cpu.zf'}[base]
                return f'if (--ECX != 0{cond}) {self.goto(a, t)}'
            if base == 'jecxz':
                return f'if (ECX == 0) {self.goto(a, t)}'
            if base == 'jcxz':
                return f'if (CX == 0) {self.goto(a, t)}'
            return f'if ({COND[base[1:]][0]}) {self.goto(a, t)}'
        if base in ('call', 'jmp') and self.is_far(ins):
            decl = self.ea_decl(ins)
            if base == 'call':
                return (f'{{ {decl}uint32_t t = RD32(ea); uint16_t sel = RD16(ea + 4); PUSH32(cpu.cs); '
                        f'seg_load(SEG_CS, sel); CALL_INDIRECT(t, 0x{nxt:x}u); }}')
            return f'{{ {decl}uint32_t t = RD32(ea); seg_load(SEG_CS, RD16(ea + 4)); jump_indirect(t); return; }}'
        if base == 'retf':
            n = ops[0].imm if ops else 0
            return f'cpu.ret = POP32(); seg_load(SEG_CS, (uint16_t)POP32()); ESP += {n}; return;'
        if base == 'call':
            op = ops[0]
            if op.type == X.X86_OP_IMM:
                t = op.imm & 0xFFFFFFFF
                if t in self.p.func_entries:
                    call = f'CALL({fname(t)}, 0x{nxt:x}u);'
                else:
                    call = f'CALL_INDIRECT(0x{t:x}u, 0x{nxt:x}u);'
                if a in self.p.getpc_calls:
                    call += ' return;'
                return call
            decl = self.ea_decl(ins)
            return f'{{ {decl}uint32_t t = {self.rd(ins, op, 4)}; CALL_INDIRECT(t, 0x{nxt:x}u); }}'
        if base == 'ret':
            n = ops[0].imm if ops else 0
            return f'cpu.ret = POP32(); ESP += {n}; return;' if n else 'cpu.ret = POP32(); return;'
        if base == 'iretd':
            return 'cpu.ret = POP32(); cpu.cs = (uint16_t)POP32(); set_eflags(POP32()); return;'
        if base in ('int', 'int3', 'int1'):
            n = ops[0].imm if ops else 3
            return f'cpu_int(0x{n:x}, 0x{nxt:x}u);'
        if base == 'hlt':
            return 'UNIMPL(0x%x, "hlt"); return;' % a

        # ---- data movement ----
        if base == 'mov':
            d, s = ops
            if d.type == X.X86_OP_MEM or s.type == X.X86_OP_MEM:
                return f'{{ {self.ea_decl(ins)}{self.wr(ins, d, self.rd(ins, s, d.size if s.type != X.X86_OP_REG else None))} }}'
            dn = ins.reg_name(d.reg)
            if dn in SEGS:
                return self.wr(ins, d, self.rd(ins, s))
            return self.wr(ins, d, self.rd(ins, s))
        if base in ('movzx', 'movsx'):
            d, s = ops
            v = self.rd(ins, s)
            if base == 'movsx':
                v = f'({UT[d.size]})({ST[d.size]})({ST[s.size]}){v}'
            return f'{{ {self.ea_decl(ins)}{self.wr(ins, d, v)} }}'
        if base == 'lea':
            d, s = ops
            return self.wr(ins, d, self.ea(ins, s, with_seg=False))
        if base == 'xchg':
            d, s = ops
            n = d.size
            return (f'{{ {self.ea_decl(ins)}{UT[n]} x = {self.rd(ins, d)}, y = {self.rd(ins, s)}; '
                    f'{self.wr(ins, d, "y")} {self.wr(ins, s, "x")} }}')
        if base == 'push':
            op = ops[0]
            if op.type == X.X86_OP_REG and ins.reg_name(op.reg) in SEGS:
                return f'PUSH32({self.rd(ins, op)});'
            if op.type == X.X86_OP_IMM:
                return f'PUSH32(0x{op.imm & 0xFFFFFFFF:x}u);'
            if op.size == 2:
                return f'{{ {self.ea_decl(ins)}PUSH16({self.rd(ins, op)}); }}'
            return f'{{ {self.ea_decl(ins)}uint32_t v = {self.rd(ins, op)}; PUSH32(v); }}'
        if base == 'pop':
            op = ops[0]
            if op.type == X.X86_OP_REG and ins.reg_name(op.reg) in SEGS:
                return self.wr(ins, op, 'POP32()')
            if op.size == 2:
                return f'{{ uint16_t v = POP16(); {self.ea_decl(ins)}{self.wr(ins, op, "v")} }}'
            return f'{{ uint32_t v = POP32(); {self.ea_decl(ins)}{self.wr(ins, op, "v")} }}'
        if base == 'pushal':
            return ('{ uint32_t t = ESP; PUSH32(EAX); PUSH32(ECX); PUSH32(EDX); PUSH32(EBX); PUSH32(t); '
                    'PUSH32(EBP); PUSH32(ESI); PUSH32(EDI); }')
        if base == 'popal':
            return ('{ EDI = POP32(); ESI = POP32(); EBP = POP32(); ESP += 4; EBX = POP32(); EDX = POP32(); '
                    'ECX = POP32(); EAX = POP32(); }')
        if base == 'pushfd':
            return 'PUSH32(get_eflags());'
        if base == 'popfd':
            return 'set_eflags(POP32());'
        if base == 'lahf':
            return 'AH = (uint8_t)get_eflags();'
        if base == 'sahf':
            return 'cpu.cf = AH & 1; cpu.zf = (AH >> 6) & 1; cpu.sf = (AH >> 7) & 1;'
        if base == 'cwde':
            return 'EAX = (uint32_t)(int32_t)(int16_t)AX;'
        if base == 'cbw':
            return 'AX = (uint16_t)(int16_t)(int8_t)AL;'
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
            return (f'{{ {self.ea_decl(ins)}{self.wr(ins, d, self.rd(ins, s, d.size))} '
                    f'seg_load(SEG_{seg}, RD16(ea + {d.size})); }}')
        if base.startswith('set'):
            return f'{{ {self.ea_decl(ins)}{self.wr(ins, ops[0], COND[base[3:]][0])} }}'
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
        if base == 'stc':
            return 'cpu.cf = 1;'
        if base == 'clc':
            return 'cpu.cf = 0;'
        if base == 'cmc':
            return 'cpu.cf ^= 1;'
        if base == 'cld':
            return 'cpu.df = 0;'
        if base == 'std':
            return 'cpu.df = 1;'
        if base == 'cli':
            return 'cpu.iflag = 0;'
        if base == 'sti':
            return 'cpu.iflag = 1; IRQ_POLL();'

        # ---- ALU ----
        if base in ('add', 'sub', 'cmp', 'adc', 'sbb', 'and', 'or', 'xor', 'test'):
            d, s = ops
            n = d.size
            t = UT[n]
            decl = self.ea_decl(ins)
            av, bv = self.rd(ins, d), self.rd(ins, s, n)
            if base in ('xor', 'sub') and d.type == X.X86_OP_REG and s.type == X.X86_OP_REG and d.reg == s.reg:
                fl = ''
                if live & CF:
                    fl += 'cpu.cf = 0; '
                if live & OF:
                    fl += 'cpu.of = 0; '
                if live & ZF:
                    fl += 'cpu.zf = 1; '
                if live & SF:
                    fl += 'cpu.sf = 0; '
                return f'{self.wr(ins, d, "0")} {fl}'.strip()
            expr = {'add': 'a + b', 'sub': 'a - b', 'cmp': 'a - b', 'adc': 'a + b + c', 'sbb': 'a - b - c',
                    'and': 'a & b', 'or': 'a | b', 'xor': 'a ^ b', 'test': 'a & b'}[base]
            code = f'{{ {decl}{t} a = {av}, b = {bv}; '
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
            decl = self.ea_decl(ins)
            expr = {'inc': 'a + 1', 'dec': 'a - 1', 'neg': '0 - a', 'not': '~a'}[base]
            code = f'{{ {decl}{t} a = {self.rd(ins, d)}; {t} r = ({t})({expr}); '
            if base == 'inc' and live & OF:
                code += f'cpu.of = (r == {SIGN[n]}); '
            if base == 'dec' and live & OF:
                code += f'cpu.of = (a == {SIGN[n]}); '
            if base == 'neg':
                if live & CF:
                    code += 'cpu.cf = (a != 0); '
                if live & OF:
                    code += f'cpu.of = (a == {SIGN[n]}); '
            if base != 'not':
                code += self.zs(live, n)
            return code + self.wr(ins, d, 'r') + ' }'
        if base in ('shl', 'sal', 'shr', 'sar'):
            d, c = ops
            n = d.size
            t = UT[n]
            bits = 8 * n
            decl = self.ea_decl(ins)
            cnt = f'({c.imm & 31})' if c.type == X.X86_OP_IMM else '(CL & 31)'
            if c.type == X.X86_OP_IMM and (c.imm & 31) == 0:
                return ';'
            code = f'{{ {decl}unsigned k = {cnt}; '
            if c.type != X.X86_OP_IMM:
                code += 'if (k) { '
            code += f'{t} a = {self.rd(ins, d)}; {t} r; '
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
            n = d.size
            if n != 4:
                raise Unsupported('16-bit shld/shrd')
            decl = self.ea_decl(ins)
            cnt = f'({c.imm & 31})' if c.type == X.X86_OP_IMM else '(CL & 31)'
            if base == 'shld':
                body = ('uint32_t r = (uint32_t)((((uint64_t)a << 32 | b) << k) >> 32); '
                        'cpu.cf = (a >> (32 - k)) & 1; cpu.of = ((r ^ a) >> 31) & 1; ')
            else:
                body = ('uint32_t r = (uint32_t)((((uint64_t)b << 32) | a) >> k); '
                        'cpu.cf = (a >> (k - 1)) & 1; cpu.of = ((r ^ a) >> 31) & 1; ')
            return (f'{{ {decl}unsigned k = {cnt}; if (k) {{ uint32_t a = {self.rd(ins, d)}, b = {self.rd(ins, s)}; '
                    f'{body}{self.zs(live, 4)}{self.wr(ins, d, "r")} }} }}')
        if base in ('rol', 'ror', 'rcl', 'rcr'):
            d, c = ops
            n = d.size
            decl = self.ea_decl(ins)
            cnt = f'{c.imm & 31}' if c.type == X.X86_OP_IMM else '(CL & 31)'
            return f'{{ {decl}{self.wr(ins, d, f"op_{base}{8 * n}({self.rd(ins, d)}, {cnt})")} }}'
        if base == 'imul':
            if len(ops) == 1:
                s = ops[0]
                n = s.size
                decl = self.ea_decl(ins)
                if n == 4:
                    return (f'{{ {decl}int64_t r = (int64_t)(int32_t)EAX * (int32_t){self.rd(ins, s)}; '
                            f'EAX = (uint32_t)r; EDX = (uint32_t)((uint64_t)r >> 32); '
                            f'cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = (EAX >> 31) & 1; }}')
                if n == 2:
                    return (f'{{ {decl}int32_t r = (int32_t)(int16_t)AX * (int16_t){self.rd(ins, s)}; '
                            f'AX = (uint16_t)r; DX = (uint16_t)((uint32_t)r >> 16); '
                            f'cpu.cf = cpu.of = (r != (int16_t)r); cpu.zf = ((uint16_t)r == 0); cpu.sf = (AX >> 15) & 1; }}')
                return (f'{{ {decl}int16_t r = (int16_t)(int8_t)AL * (int8_t){self.rd(ins, s)}; AX = (uint16_t)r; '
                        f'cpu.cf = cpu.of = (r != (int8_t)r); cpu.zf = ((uint8_t)r == 0); cpu.sf = (AL >> 7) & 1; }}')
            d = ops[0]
            s1, s2 = (ops[0], ops[1]) if len(ops) == 2 else (ops[1], ops[2])
            n = d.size
            decl = self.ea_decl(ins)
            wide = 'int64_t' if n == 4 else 'int32_t'
            return (f'{{ {decl}{wide} r = ({wide})({ST[n]}){self.rd(ins, s1)} * ({wide})({ST[n]}){self.rd(ins, s2, n)}; '
                    f'cpu.cf = cpu.of = (r != ({ST[n]})r); cpu.zf = (({UT[n]})r == 0); '
                    f'cpu.sf = (({UT[n]})r >> {8 * n - 1}) & 1; {self.wr(ins, d, "r")} }}')
        if base == 'mul':
            s = ops[0]
            n = s.size
            decl = self.ea_decl(ins)
            if n == 4:
                return (f'{{ {decl}uint64_t r = (uint64_t)EAX * {self.rd(ins, s)}; EAX = (uint32_t)r; '
                        f'EDX = (uint32_t)(r >> 32); cpu.cf = cpu.of = (EDX != 0); cpu.zf = (EAX == 0); cpu.sf = EAX >> 31; }}')
            if n == 2:
                return (f'{{ {decl}uint32_t r = (uint32_t)AX * {self.rd(ins, s)}; AX = (uint16_t)r; '
                        f'DX = (uint16_t)(r >> 16); cpu.cf = cpu.of = (DX != 0); cpu.zf = (AX == 0); cpu.sf = AX >> 15; }}')
            return (f'{{ {decl}uint16_t r = (uint16_t)AL * {self.rd(ins, s)}; AX = r; '
                    f'cpu.cf = cpu.of = (AH != 0); cpu.zf = (AL == 0); cpu.sf = AL >> 7; }}')
        if base in ('div', 'idiv'):
            s = ops[0]
            n = s.size
            decl = self.ea_decl(ins)
            return f'{{ {decl}op_{base}{8 * n}({self.rd(ins, s)}, 0x{a:x}u); }}'
        if base == 'bsr':
            d, s = ops
            decl = self.ea_decl(ins)
            return (f'{{ {decl}uint32_t v = {self.rd(ins, s)}; if (v) {{ cpu.zf = 0; '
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
            return f'{self.wr(ins, d, f"io_in{8 * d.size}({port})")}'
        if base == 'out':
            p, s = ops
            port = self.rd(ins, p) if p.type == X.X86_OP_REG else f'0x{p.imm:x}'
            return f'io_out{8 * s.size}({port}, {self.rd(ins, s)});'

        # ---- system ----
        if base in ('lsl', 'lar', 'verr', 'verw'):
            decl = self.ea_decl(ins)
            if base in ('verr', 'verw'):
                return f'{{ {decl}cpu.zf = op_verr({self.rd(ins, ops[0])}); }}'
            d, s = ops
            return (f'{{ {decl}uint32_t v; cpu.zf = op_{base}({self.rd(ins, s)}, &v); '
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


def main():
    src, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    im = Image(src)
    p = Program(im).run()
    p.unsupported = defaultdict(int)
    entries = sorted(p.func_entries & set(p.insns))
    per_file = 40
    files = []
    total_lines = 0
    for i in range(0, len(entries), per_file):
        chunk = entries[i:i + per_file]
        name = f'code_{i // per_file:03d}.c'
        with open(os.path.join(out, name), 'w') as f:
            f.write('/* Generated by tools/recomp/translate.py - do not edit. */\n#include "cpu.h"\n#include "funcs.h"\n\n')
            for e in chunk:
                text = FuncGen(p, e).gen()
                total_lines += text.count('\n')
                f.write(text + '\n')
        files.append(name)
    with open(os.path.join(out, 'funcs.h'), 'w') as f:
        f.write('/* Generated - do not edit. */\n#pragma once\n')
        for e in entries:
            f.write(f'void {fname(e)}(void);\n')
            if e in HOOKED:
                f.write(f'void guest_{e:06x}(void);\n')
    with open(os.path.join(out, 'dispatch.c'), 'w') as f:
        f.write('/* Generated - do not edit. */\n#include "cpu.h"\n#include "funcs.h"\n\n')
        f.write('const struct guest_fn guest_fns[] = {\n')
        for e in entries:
            f.write(f'  {{0x{e:x}u, {fname(e)}}},\n')
        f.write('};\n')
        f.write(f'const unsigned guest_fn_count = {len(entries)};\n')
        f.write(f'const uint32_t guest_entry = 0x{im.entry:x}u;\n')
        f.write(f'const uint32_t guest_initial_esp = 0x{im.initial_esp:x}u;\n')
        h = 1469598103934665603
        for b in im.data[im.code_lo - im.base:im.code_hi - im.base]:
            h = ((h ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
        f.write(f'const uint64_t guest_code_hash = 0x{h:016x}ull;\n')
    with open(os.path.join(out, 'sources.mk'), 'w') as f:
        f.write('GEN_SRCS = ' + ' '.join(files + ['dispatch.c']) + '\n')
    print(f'{len(entries)} functions, {len(files)} files, {total_lines} lines')
    for k, v in sorted(p.unsupported.items(), key=lambda kv: -kv[1]):
        print(f'  unsupported {k}: {v}')


if __name__ == '__main__':
    main()
