#!/usr/bin/env python3
"""Differential test of one recompiled function against the Unicorn reference CPU.

Replays snap_<addr>_before.bin (written by an OMF_TRACE build with OMF_SNAP=addr) in Unicorn
until the function returns, then compares registers, flags and memory with snap_<addr>_after.bin.

Usage: difftest.py snap_XXXXXX_before.bin [snap_XXXXXX_after.bin]
"""
import struct
import sys

from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_INTR, UC_HOOK_CODE
from unicorn import x86_const as R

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
    before = load(sys.argv[1])
    after_path = sys.argv[2] if len(sys.argv) > 2 else sys.argv[1].replace('_before', '_after')
    after = load(after_path)

    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    for (start, data), (_, data2) in zip(before['regions'], after['regions']):
        size = (max(len(data), len(data2)) + 0xFFF) & ~0xFFF
        if size:
            uc.mem_map(start, size)
            uc.mem_write(start, data)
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
    for reg, sel in zip([R.UC_X86_REG_ES, None, R.UC_X86_REG_SS, R.UC_X86_REG_DS, R.UC_X86_REG_FS, R.UC_X86_REG_GS],
                        before['sels']):
        if reg is not None and sel >> 3:
            uc.reg_write(reg, sel)

    # Results of the DOS/BIOS/DPMI services the recompiled run executed, in order.
    ints = []
    try:
        d = open(sys.argv[1].replace('_before', '_ints'), 'rb').read()
        off = 0
        while off < len(d):
            rec = struct.unpack_from('<16I', d, off)
            wr_addr = struct.unpack_from('<I', d, off + 64)[0]
            off += 68
            ints.append((rec, wr_addr, d[off:off + rec[15]]))
            off += rec[15]
    except FileNotFoundError:
        pass
    stop = {}

    def on_intr(uc, intno, _):
        if not ints:
            stop['int'] = (intno, uc.reg_read(R.UC_X86_REG_EIP))
            uc.emu_stop()
            return
        rec, wr_addr, wr = ints.pop(0)
        if rec[1] != intno:
            stop['int'] = (intno, uc.reg_read(R.UC_X86_REG_EIP))
            print(f'interrupt sequence diverged: reference int {intno:#x}, recorded int {rec[1]:#x}')
            uc.emu_stop()
            return
        for r, v in zip([R.UC_X86_REG_EAX, R.UC_X86_REG_ECX, R.UC_X86_REG_EDX, R.UC_X86_REG_EBX,
                         R.UC_X86_REG_ESP, R.UC_X86_REG_EBP, R.UC_X86_REG_ESI, R.UC_X86_REG_EDI], rec[2:10]):
            uc.reg_write(r, v)
        uc.reg_write(R.UC_X86_REG_EFLAGS, rec[10] & ~0x200)
        for reg, sel in zip([R.UC_X86_REG_ES, R.UC_X86_REG_DS, R.UC_X86_REG_FS, R.UC_X86_REG_GS], rec[11:15]):
            uc.reg_write(reg, sel)
        if wr:
            uc.mem_write(wr_addr, wr)

    uc.hook_add(UC_HOOK_INTR, on_intr)
    try:
        uc.emu_start(before['addr'], before['ra'], count=200_000_000)
    except UcError as e:
        print('unicorn stopped:', e, 'at', hex(uc.reg_read(R.UC_X86_REG_EIP)))
    if 'int' in stop:
        print(f"stopped at software interrupt {stop['int'][0]:#x} at {stop['int'][1]:#x}: "
              f"comparison only meaningful for code before it")
    eip = uc.reg_read(R.UC_X86_REG_EIP)
    if eip != before['ra']:
        print(f'warning: reference stopped at {eip:#x}, not at return address {before["ra"]:#x}')

    bad = 0
    for name, r, ours in zip(REGS, UREG, after['regs']):
        ref = uc.reg_read(r)
        if ref != ours:
            print(f'  {name}: reference {ref:08x}  recompiled {ours:08x}')
            bad += 1
    ref_fl = uc.reg_read(R.UC_X86_REG_EFLAGS)
    for name, bit in FLAGS.items():
        a, b = (ref_fl >> bit) & 1, (after['eflags'] >> bit) & 1
        if a != b:
            print(f'  flag {name}: reference {a}  recompiled {b}')
    for (start, data), (s2, data2) in zip(before['regions'], after['regions']):
        ref = uc.mem_read(start, len(data2)) if data2 else b''
        diffs = [i for i in range(min(len(ref), len(data2))) if ref[i] != data2[i]]
        if diffs:
            bad += 1
            print(f'  memory region {start:#x}: {len(diffs)} differing bytes')
            for i in diffs[:24]:
                print(f'    {start + i:08x}: reference {ref[i]:02x}  recompiled {data2[i]:02x}')
    print('MATCH' if not bad else 'MISMATCH')


if __name__ == '__main__':
    main()
