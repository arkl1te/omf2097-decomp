#!/usr/bin/env python3
"""Differential test of one recompiled function against the Unicorn reference CPU.

Replays snap_<addr>_before.bin (written by an OMF_TRACE build with OMF_SNAP=addr) in Unicorn
until the function returns, then compares registers, flags and memory with snap_<addr>_after.bin.

Usage: difftest.py snap_XXXXXX_before.bin [snap_XXXXXX_after.bin] [--abi] [--ret-bits N]

--abi compares only what a Watcom caller can observe: the callee-saved registers (everything but
EAX), the low --ret-bits of EAX (default 32, 0 for void), and memory; flags are ignored. Used
for hand-written replacements of guest functions. Memory below the final stack pointer (dead
stack) is never compared.
"""
import struct
import sys

from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_INTR, UC_HOOK_CODE, UC_HOOK_INSN
from unicorn import x86_const as R
from unicorn.x86_const import UC_X86_INS_IN, UC_X86_INS_OUT

REGS = ['eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']
UREG = [R.UC_X86_REG_EAX, R.UC_X86_REG_ECX, R.UC_X86_REG_EDX, R.UC_X86_REG_EBX,
        R.UC_X86_REG_ESP, R.UC_X86_REG_EBP, R.UC_X86_REG_ESI, R.UC_X86_REG_EDI]
FLAGS = {'CF': 0, 'ZF': 6, 'SF': 7, 'DF': 10, 'OF': 11}


def load(path):
    d = open(path, 'rb').read()
    hdr = struct.unpack_from('<32I', d, 0)
    assert hdr[0] == 0x50414e53, 'not a snapshot'
    off = 128
    regions = []
    for _ in range(hdr[24]):
        start, length = struct.unpack_from('<II', d, off)
        off += 8
        regions.append((start, d[off:off + length]))
        off += length
    ldt = [struct.unpack_from('<3I', d, off + 12 * i) for i in range(1024)]
    return dict(ldt=ldt, addr=hdr[1], ra=hdr[2], regs=list(hdr[3:11]), eflags=hdr[11], sels=hdr[12:18],
                bases=hdr[18:24], regions=regions)


def main():
    argv = sys.argv[1:]
    abi = '--abi' in argv
    ret_bits = 32
    if '--ret-bits' in argv:
        ret_bits = int(argv[argv.index('--ret-bits') + 1])
        del argv[argv.index('--ret-bits'):argv.index('--ret-bits') + 2]
    argv = [a for a in argv if a != '--abi']
    sys.argv = [sys.argv[0]] + argv
    before = load(sys.argv[1])
    after_path = sys.argv[2] if len(sys.argv) > 2 else sys.argv[1].replace('_before', '_after')
    after = load(after_path)

    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    for (start, data), (_, data2) in zip(before['regions'], after['regions']):
        size = (max(len(data), len(data2)) + 0xFFF) & ~0xFFF
        if size:
            uc.mem_map(start, size)
            uc.mem_write(start, data)
    # A call made from hand-written code returns to an address that stands for it: give it a page.
    try:
        uc.mem_map(before['ra'] & ~0xFFF, 0x1000)
    except UcError:
        pass                                 # an address in the game's own code
    # Descriptor table shared by GDT and LDT so every selector the runtime knows resolves the same way.
    TABLE = 0x7F000000
    uc.mem_map(TABLE, 1024 * 8)
    for i, (base, limit, used) in enumerate(before['ldt']):
        if not used or i == 0:
            continue
        lim = limit >> 12 if limit > 0xFFFFF else limit
        g = 0x80 if limit > 0xFFFFF else 0
        code = i == (before['sels'][1] >> 3)
        dpl = 3 if i >= 16 else 0                # runtime-allocated selectors carry RPL 3
        access = (0x9A if code else 0x92) | dpl << 5
        desc = (lim & 0xFFFF) | (base & 0xFFFF) << 16
        desc |= ((base >> 16) & 0xFF) << 32 | access << 40 | ((lim >> 16) & 0xF) << 48 | (g | 0x40) << 48
        desc |= ((base >> 24) & 0xFF) << 56
        uc.mem_write(TABLE + 8 * i, struct.pack('<Q', desc))
    uc.reg_write(R.UC_X86_REG_GDTR, (0, TABLE, 1024 * 8 - 1, 0))
    # LDTR: a GDT entry (index 1023) describing the same table as an LDT.
    ldt_desc = (1024 * 8 - 1) | (TABLE & 0xFFFF) << 16 | ((TABLE >> 16) & 0xFF) << 32 | 0x82 << 40 | ((TABLE >> 24) & 0xFF) << 56
    uc.mem_write(TABLE + 8 * 1023, struct.pack('<Q', ldt_desc))
    uc.reg_write(R.UC_X86_REG_LDTR, (1023 << 3, TABLE, 1024 * 8 - 1, 0x82))
    for r, v in zip(UREG, before['regs']):
        uc.reg_write(r, v)
    uc.reg_write(R.UC_X86_REG_EFLAGS, before['eflags'] & ~0x200)
    for reg, sel in zip([R.UC_X86_REG_ES, R.UC_X86_REG_CS, R.UC_X86_REG_SS, R.UC_X86_REG_DS, R.UC_X86_REG_FS,
                         R.UC_X86_REG_GS], before['sels']):
        if sel >> 3:
            try:
                uc.reg_write(reg, sel)
            except UcError:
                print(f'note: could not load selector {sel:#x} into the reference CPU')

    # Results of the DOS/BIOS/DPMI services and the port reads the recompiled run executed, in order.
    events = []
    try:
        d = open(sys.argv[1].replace('_before', '_ints'), 'rb').read()
        off = 0
        while off < len(d):
            tag = struct.unpack_from('<I', d, off)[0]
            if tag == 0x4f4950:
                _, port, size, value = struct.unpack_from('<4I', d, off)
                events.append(('in', port, size, value))
                off += 16
                continue
            rec = struct.unpack_from('<16I', d, off)
            pre = struct.unpack_from('<8I', d, off + 64)
            off += 96
            writes = []
            for _ in range(rec[15]):
                wa, wl, reg = struct.unpack_from('<III', d, off)
                writes.append((wa, reg, d[off + 12:off + 12 + wl]))
                off += 12 + wl
            events.append(('int', rec, writes, pre))
    except FileNotFoundError:
        pass
    stop = {}

    def diverged(what):
        stop['int'] = (what, uc.reg_read(R.UC_X86_REG_EIP))
        esp = uc.reg_read(R.UC_X86_REG_ESP)
        words = struct.unpack('<16I', bytes(uc.mem_read(esp, 64)))
        print('  reference stack:', ' '.join(f'{w:x}' for w in words if 0x10000 <= w < 0x80000))
        print(f'event sequence diverged at {uc.reg_read(R.UC_X86_REG_EIP):#x}: reference {what}, '
              f'recorded {events[0][:2] if events else "nothing"}')
        uc.emu_stop()

    def on_in(uc, port, size, _):
        if not events or events[0][0] != 'in' or events[0][1] != port:
            diverged(f'in {port:#x}')
            return 0
        return events.pop(0)[3]

    def on_out(uc, port, size, value, _):
        pass

    def on_intr(uc, intno, _):
        if not events or events[0][0] != 'int' or events[0][1][1] != intno:
            diverged(f'int {intno:#x}')
            return
        _, rec, writes, pre = events.pop(0)
        pre_ref = [uc.reg_read(r) for r in (R.UC_X86_REG_EAX, R.UC_X86_REG_ECX, R.UC_X86_REG_EDX, R.UC_X86_REG_EBX,
                                            R.UC_X86_REG_ESP, R.UC_X86_REG_EBP, R.UC_X86_REG_ESI, R.UC_X86_REG_EDI)]
        # Apply only what the service changed: the caller's other registers may legitimately differ.
        for r, v, p in zip([R.UC_X86_REG_EAX, R.UC_X86_REG_ECX, R.UC_X86_REG_EDX, R.UC_X86_REG_EBX,
                            R.UC_X86_REG_ESP, R.UC_X86_REG_EBP, R.UC_X86_REG_ESI, R.UC_X86_REG_EDI], rec[2:10], pre):
            if v != p:
                uc.reg_write(r, v)
        fl = uc.reg_read(R.UC_X86_REG_EFLAGS)
        uc.reg_write(R.UC_X86_REG_EFLAGS, (fl & ~0x8C1) | (rec[10] & 0x8C1))     # CF ZF SF OF from the service
        for reg, sel in zip([R.UC_X86_REG_ES, R.UC_X86_REG_DS, R.UC_X86_REG_FS, R.UC_X86_REG_GS], rec[11:15]):
            uc.reg_write(reg, sel)
        regs_before = [R.UC_X86_REG_EAX, R.UC_X86_REG_ECX, R.UC_X86_REG_EDX, R.UC_X86_REG_EBX,
                       R.UC_X86_REG_ESP, R.UC_X86_REG_EBP, R.UC_X86_REG_ESI, R.UC_X86_REG_EDI]
        for wa, reg, wb in writes:
            if reg < 8:     # the buffer the reference passed in that register
                wa = (wa - pre[reg] + pre_ref[reg]) & 0xFFFFFFFF
            uc.mem_write(wa, wb)

    # Stop at the return address only once the call has really returned (it can be reached
    # earlier from a deeper frame, e.g. when the function recurses through the same call site).
    def on_ra(uc, address, size, _):
        if uc.reg_read(R.UC_X86_REG_ESP) > before['regs'][4]:
            stop['returned'] = True
            uc.emu_stop()

    uc.hook_add(UC_HOOK_INSN, on_in, None, 1, 0, UC_X86_INS_IN)
    uc.hook_add(UC_HOOK_INSN, on_out, None, 1, 0, UC_X86_INS_OUT)
    uc.hook_add(UC_HOOK_CODE, on_ra, None, before['ra'], before['ra'])
    uc.hook_add(UC_HOOK_INTR, on_intr)
    try:
        uc.emu_start(before['addr'], 0xFFFFFFFF, count=200_000_000)
    except UcError as e:
        print('unicorn stopped:', e, 'at', hex(uc.reg_read(R.UC_X86_REG_EIP)))
    eip = uc.reg_read(R.UC_X86_REG_EIP)
    if not stop.get('returned'):
        print(f'warning: reference stopped at {eip:#x} without returning to {before["ra"]:#x}')

    bad = 0
    for name, r, ours in zip(REGS, UREG, after['regs']):
        ref = uc.reg_read(r)
        if abi and name == 'eax':
            mask = (1 << ret_bits) - 1
            ref, ours = ref & mask, ours & mask
        elif abi and ref != before['regs'][REGS.index(name)]:
            continue        # the original does not preserve this register: callers cannot rely on it
        if ref != ours:
            print(f'  {name}: reference {ref:08x}  recompiled {ours:08x}')
            bad += 1
    ref_fl = uc.reg_read(R.UC_X86_REG_EFLAGS)
    for name, bit in ({} if abi else FLAGS).items():
        a, b = (ref_fl >> bit) & 1, (after['eflags'] >> bit) & 1
        if a != b:
            print(f'  flag {name}: reference {a}  recompiled {b}')
    for (start, data), (s2, data2) in zip(before['regions'], after['regions']):
        ref = uc.mem_read(start, len(data2)) if data2 else b''
        stack_lo, stack_hi = after['regs'][4] - 0x10000, after['regs'][4]      # dead stack
        diffs = [i for i in range(min(len(ref), len(data2)))
                 if ref[i] != data2[i] and not stack_lo <= start + i < stack_hi]
        if diffs:
            bad += 1
            print(f'  memory region {start:#x}: {len(diffs)} differing bytes')
            for i in diffs[:24]:
                print(f'    {start + i:08x}: reference {ref[i]:02x}  recompiled {data2[i]:02x}')
    print('INCOMPLETE' if not stop.get('returned') else 'MATCH' if not bad else 'MISMATCH')


if __name__ == '__main__':
    main()
