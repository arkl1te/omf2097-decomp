#!/usr/bin/env python3
"""Regression test of the recompiled build against the Unicorn reference CPU.

For every guest function listed in a coverage file (OMF_COVERAGE output of an OMF_TRACE build),
snapshot one call during a scripted headless session and replay it with difftest.py.

Usage: regress.py omf_binary game_dir coverage.txt out_dir [--keys KEYS] [--ms N] [--jobs N] [--only ADDR,...]
"""
import argparse
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_KEYS = ('3000:ESC,5000:ESC,6000:UP,6500:UP,7000:UP,7500:UP,8000:UP,8500:UP,9000:UP,9500:UP,10000:UP,'
                '11000:ENTER,13000:ENTER,15000:ENTER,17000:ENTER,19000:ENTER,21000:ENTER,23000:ENTER')


def run_one(args, addr, count):
    nth = min(count, 3)
    d = os.path.join(args.out, f'{addr:06x}')
    os.makedirs(d, exist_ok=True)
    for f in os.listdir(d):
        os.remove(os.path.join(d, f))
    env = dict(os.environ, OMF_HEADLESS='1', OMF_RUN_MS=str(args.ms), OMF_KEYS=args.keys,
               OMF_SNAP=f'{addr:x}:{nth}', OMF_SNAP_DIR=d)
    env.pop('SDL_AUDIO_DRIVER', None)
    subprocess.run([args.omf, '--dir', args.game], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                   timeout=args.ms / 1000 + 60)
    before = os.path.join(d, f'snap_{addr:06x}_before.bin')
    if not os.path.exists(os.path.join(d, f'snap_{addr:06x}_after.bin')):
        return addr, 'NO-RETURN', ''
    extra = list(args.difftest_args)
    if addr in args.replaced:
        extra += ['--abi', '--ret-bits', str(args.replaced[addr])]
    try:
        r = subprocess.run([sys.executable, os.path.join(HERE, 'difftest.py'), before] + extra,
                           capture_output=True, text=True, timeout=600)
    except subprocess.TimeoutExpired:
        return addr, 'TIMEOUT', ''

    out = r.stdout + r.stderr
    last = out.strip().split()[-1] if out.strip() else ''
    status = last if last in ('MATCH', 'MISMATCH', 'INCOMPLETE') else 'ERROR'
    if 'Traceback' in out:
        status = 'ERROR'
    for f in os.listdir(d):
        if f.endswith('.bin') and status == 'MATCH':
            os.remove(os.path.join(d, f))
    return addr, status, out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('omf')
    ap.add_argument('game')
    ap.add_argument('coverage')
    ap.add_argument('out')
    ap.add_argument('--keys', default=DEFAULT_KEYS)
    ap.add_argument('--ms', type=int, default=26000)
    ap.add_argument('--jobs', type=int, default=16)
    ap.add_argument('--only', default='')
    ap.add_argument('--difftest-args', default='', help='extra arguments for difftest.py')
    args = ap.parse_args()
    args.omf, args.game, args.out = map(os.path.abspath, (args.omf, args.game, args.out))
    args.difftest_args = args.difftest_args.split()
    args.replaced = {}
    rp = os.path.join(HERE, '..', '..', 'recomp', 'gen', 'replaced.txt')
    if os.path.exists(rp):
        for line in open(rp):
            a, bits = line.split()
            args.replaced[int(a, 16)] = int(bits)
    funcs = []
    for line in open(args.coverage):
        a, c = line.split()
        funcs.append((int(a, 16), int(c)))
    if args.only:
        keep = {int(x, 16) for x in args.only.split(',')}
        funcs = [f for f in funcs if f[0] in keep]
    results = {}
    with ThreadPoolExecutor(args.jobs) as ex:
        for addr, status, out in ex.map(lambda f: run_one(args, *f), funcs):
            results[addr] = status
            if status in ('MISMATCH', 'ERROR'):
                with open(os.path.join(args.out, f'{addr:06x}', 'difftest.txt'), 'w') as f:
                    f.write(out)
            print(f'{addr:06x} {status}', flush=True)
    summary = {}
    for s in results.values():
        summary[s] = summary.get(s, 0) + 1
    print('summary:', summary)
    with open(os.path.join(args.out, 'results.txt'), 'w') as f:
        for a in sorted(results):
            f.write(f'{a:06x} {results[a]}\n')


if __name__ == '__main__':
    main()
