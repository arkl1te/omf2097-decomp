#!/usr/bin/env python3
"""Decompile every procedure of the flattened MASTER.DAT through REA (Ghidra provider).

Usage: decompile_all.py build/master_flat.bin out_dir [entry_point]
"""
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rea_mcp import Rea  # noqa: E402

CHUNK = 40


def main():
    target = os.path.abspath(sys.argv[1])
    out = sys.argv[2]
    entry = sys.argv[3] if len(sys.argv) > 3 else '0xf000'
    os.makedirs(out, exist_ok=True)

    r = Rea()
    r.call('open_binary', path=target, format='raw-binary', architecture='x86',
           entry_point=entry, provider_id='ghidra')
    procs = r.call('list_procedures')['normalized_result']
    json.dump(procs, open(os.path.join(out, 'procedures.json'), 'w'), indent=1)
    strings = r.call('list_strings')
    json.dump(strings.get('normalized_result', strings), open(os.path.join(out, 'strings.json'), 'w'), indent=1)

    addrs = [p['address'] for p in procs]
    results = []
    for i in range(0, len(addrs), CHUNK):
        batch = r.call('batch_decompile', addresses=addrs[i:i + CHUNK])
        results.append(batch)
        print(f'{min(i + CHUNK, len(addrs))}/{len(addrs)}', flush=True)
        with open(os.path.join(out, 'batches.jsonl'), 'a') as f:
            f.write(json.dumps(batch) + '\n')
    r.close()


def retry_singly(target, out, addrs, entry='0xf000', timeout=90):
    """Decompile addrs one at a time; restart REA when the native decompiler hangs."""
    import threading
    r = None
    for a in addrs:
        if r is None:
            r = Rea()
            r.call('open_binary', path=target, format='raw-binary', architecture='x86',
                   entry_point=entry, provider_id='ghidra')
            r.call('list_procedures')
        res = {}
        t = threading.Thread(target=lambda: res.update(v=r.call('batch_decompile', addresses=[a])), daemon=True)
        t.start()
        t.join(timeout)
        if 'v' in res:
            line = res['v']
        else:
            r.p.kill()
            subprocess.run(['pkill', '-f', 'ghidra_12.1.4_PUBLIC/Ghidra/Features/Decompiler/os'])
            r = None
            line = {'normalized_result': {'items': [{'address': a, 'procedure': {}, 'status': 'timeout',
                                                     'error': f'decompiler exceeded {timeout}s'}]}}
        print(a, line['normalized_result']['items'][0]['status'], flush=True)
        with open(os.path.join(out, 'batches.jsonl'), 'a') as f:
            f.write(json.dumps(line) + '\n')
    if r:
        r.close()


if __name__ == '__main__':
    main()
