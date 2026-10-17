#!/usr/bin/env python3
"""Flatten a Watcom LE (Linear Executable) into a raw flat-model memory image.

Ghidra (and therefore REA) has no LE loader, so this applies every fixup and
lays each object out at its linked base address. The result loads as a raw
32-bit x86 binary at the base of the lowest object.

A one-page stub holding `jmp <EIP>` is prepended (at base - 0x1000) so tools
whose raw-binary mode ties the load address to the entry point (e.g. REA's
--entry-point) still start disassembly at the real entry. Pass --no-stub to omit.

Usage: le_flatten.py [--no-stub] MASTER.DAT out.bin [out.json]
"""
import json
import struct
import sys


def flatten(data):
    le = struct.unpack_from('<I', data, 0x3C)[0]
    if data[le:le + 2] != b'LE':
        raise SystemExit('no LE header')
    h = lambda off: struct.unpack_from('<I', data, le + off)[0]
    num_pages, page_size, last_page = h(0x14), h(0x28), h(0x2C)
    objtab, nobj, pagemap = le + h(0x40), h(0x44), le + h(0x48)
    fixpage, fixrec, data_pages = le + h(0x68), le + h(0x6C), h(0x80)

    objs = []
    for i in range(nobj):
        vsize, base, flags, pidx, npages, _ = struct.unpack_from('<6I', data, objtab + 24 * i)
        objs.append(dict(index=i + 1, vsize=vsize, base=base, flags=flags, page_index=pidx, page_count=npages))

    lo = min(o['base'] for o in objs)
    hi = max(o['base'] + o['vsize'] for o in objs)
    img = bytearray(hi - lo)

    # Page map: physical page number (big-endian 24-bit) + flags byte.
    def page_file_range(logical):
        e = data[pagemap + 4 * (logical - 1):pagemap + 4 * logical]
        phys = (e[0] << 16) | (e[1] << 8) | e[2]
        if e[3] != 0:
            raise SystemExit(f'unsupported page flags {e[3]:#x} on page {logical}')
        size = last_page if phys == num_pages else page_size
        start = data_pages + (phys - 1) * page_size
        return start, size

    page_linear = {}
    for o in objs:
        for k in range(o['page_count']):
            logical = o['page_index'] + k
            lin = o['base'] + k * page_size
            page_linear[logical] = lin
            start, size = page_file_range(logical)
            size = min(size, o['base'] + o['vsize'] - lin)
            img[lin - lo:lin - lo + size] = data[start:start + size]

    stats = {}
    fixups = []  # (source linear address, target linear address) for 32-bit offsets

    def put(lin, fmt, value):
        off = lin - lo
        n = struct.calcsize(fmt)
        if 0 <= off and off + n <= len(img):
            struct.pack_into(fmt, img, off, value & ((1 << (8 * n)) - 1))
        else:
            # Fixups straddling a page edge are repeated on both pages; write what fits.
            raw = struct.pack(fmt, value & ((1 << (8 * n)) - 1))
            for b in range(n):
                if 0 <= off + b < len(img):
                    img[off + b] = raw[b]

    for logical in range(1, num_pages + 1):
        p = fixrec + struct.unpack_from('<I', data, fixpage + 4 * (logical - 1))[0]
        end = fixrec + struct.unpack_from('<I', data, fixpage + 4 * logical)[0]
        page_base = page_linear[logical]
        while p < end:
            src, flg = data[p], data[p + 1]
            p += 2
            stype = src & 0x0F
            if src & 0x10:
                count = data[p]; p += 1
            else:
                srcoffs = [struct.unpack_from('<h', data, p)[0]]; p += 2
            if flg & 0x03 != 0:
                raise SystemExit(f'import/entry fixup (flags {flg:#x}) not supported')
            if flg & 0x40:
                tobj = struct.unpack_from('<H', data, p)[0]; p += 2
            else:
                tobj = data[p]; p += 1
            toff = 0
            if stype != 0x02:
                if flg & 0x10:
                    toff = struct.unpack_from('<I', data, p)[0]; p += 4
                else:
                    toff = struct.unpack_from('<H', data, p)[0]; p += 2
            if flg & 0x04:
                if flg & 0x20:
                    toff += struct.unpack_from('<I', data, p)[0]; p += 4
                else:
                    toff += struct.unpack_from('<H', data, p)[0]; p += 2
            if src & 0x10:
                srcoffs = list(struct.unpack_from(f'<{count}h', data, p)); p += 2 * count
            target = objs[tobj - 1]['base'] + toff
            for so in srcoffs:
                lin = page_base + so
                if stype == 0x07:      # 32-bit offset
                    put(lin, '<I', target)
                    fixups.append((lin, target))
                elif stype == 0x08:    # 32-bit self-relative
                    put(lin, '<I', target - (lin + 4))
                elif stype == 0x05:    # 16-bit offset
                    put(lin, '<H', target)
                elif stype == 0x02:    # 16-bit selector: flat model, leave as-is
                    pass
                elif stype == 0x06:    # 16:32 far pointer: patch the offset only
                    put(lin, '<I', target)
                elif stype == 0x00:    # byte
                    put(lin, '<B', target)
                else:
                    raise SystemExit(f'unsupported fixup source type {stype:#x}')
                stats[stype] = stats.get(stype, 0) + 1

    eip = objs[h(0x18) - 1]['base'] + h(0x1C)
    esp = objs[h(0x20) - 1]['base'] + h(0x24)
    meta = dict(load_base=lo, entry=eip, initial_esp=esp, objects=objs, fixups=sorted(set(fixups)),
                fixups_by_source_type={f'{k:#x}': v for k, v in sorted(stats.items())})
    return bytes(img), meta


STUB_SIZE = 0x1000


def add_entry_stub(img, meta):
    stub = bytearray(STUB_SIZE)
    stub_base = meta['load_base'] - STUB_SIZE
    stub[0] = 0xE9  # jmp rel32
    struct.pack_into('<i', stub, 1, meta['entry'] - (stub_base + 5))
    stub[5:] = b'\xCC' * (STUB_SIZE - 5)
    meta = dict(meta, load_base=stub_base, entry_stub=stub_base)
    return bytes(stub) + img, meta


def main():
    args = [a for a in sys.argv[1:] if a != '--no-stub']
    if len(args) < 2:
        raise SystemExit(__doc__)
    img, meta = flatten(open(args[0], 'rb').read())
    if '--no-stub' not in sys.argv:
        img, meta = add_entry_stub(img, meta)
    open(args[1], 'wb').write(img)
    if len(args) > 2:
        with open(args[2], 'w') as f:
            json.dump({k: v for k, v in meta.items() if k != 'fixups'}, f, indent=2)
    print(f"load_base={meta['load_base']:#x} entry={meta['entry']:#x} size={len(img):#x} "
          f"fixups={meta['fixups_by_source_type']}")


if __name__ == '__main__':
    main()
