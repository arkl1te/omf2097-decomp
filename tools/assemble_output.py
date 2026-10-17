#!/usr/bin/env python3
"""Combine REA batch_decompile results into one address-ordered C file plus an index.

Usage: assemble_output.py decompiled/
"""
import json
import os
import sys

out = sys.argv[1]
items = []
for line in open(os.path.join(out, 'batches.jsonl')):
    items += json.loads(line)['normalized_result']['items']
items.sort(key=lambda it: int(it['address'], 16))

ok = [it for it in items if it['status'] == 'ok' and it.get('pseudocode')]
failed = [it for it in items if it not in ok]

with open(os.path.join(out, 'master.c'), 'w') as f:
    f.write('/*\n * One Must Fall 2097 - MASTER.DAT (Watcom C/C++32 LE, PMODE/W stub)\n'
            ' * Decompiled with REA + Ghidra 12.1.4 from build/master_flat.bin\n'
            ' * (LE flattened by tools/le_flatten.py: code obj @ 0x10000, data obj @ 0x80000,\n'
            ' *  entry 0x6c5bc; 0xf000 is a synthetic jmp stub, not game code).\n'
            ' * Watcom passes args in EAX, EDX, EBX, ECX; Ghidra assumed cdecl, so\n'
            ' * parameter lists are unreliable.\n'
            f' * {len(ok)} procedures decompiled, {len(failed)} failed.\n */\n')
    for it in ok:
        f.write(f"\n// ===== {it['address']} {it['procedure'].get('name', '')} =====\n")
        f.write(it['pseudocode'].strip('\n') + '\n')

with open(os.path.join(out, 'index.tsv'), 'w') as f:
    f.write('address\tname\tstatus\n')
    for it in items:
        f.write(f"{it['address']}\t{it.get('procedure', {}).get('name', '')}\t{it['status']}\n")

print(f'{len(ok)} ok, {len(failed)} failed')
for it in failed[:20]:
    print('  failed', it['address'], json.dumps(it.get('error', it))[:200])
