#!/usr/bin/env python3
"""Regression test of the recompiled build against the Unicorn reference CPU.

For every guest function listed in a coverage file (OMF_COVERAGE output of an OMF_TRACE build),
snapshot one call during a scripted headless session and replay it with difftest.py.

Usage: regress.py omf_binary game_dir COVERAGE out_dir [--keys KEYS] [--ms N] [--jobs N] [--only ADDR,...] [--sound]

COVERAGE is a coverage file (used with --keys/--ms) or a directory written by coverage.py, in which
case each function is tested in the shortest scenario from scenarios.json that calls it.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor, as_completed

import children
import linecover
from coverage import set_sound

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_KEYS = ('3000:ESC,5000:ESC,6000:UP,6500:UP,7000:UP,7500:UP,8000:UP,8500:UP,9000:UP,9500:UP,10000:UP,'
                '11000:ENTER,13000:ENTER,15000:ENTER,17000:ENTER,19000:ENTER,21000:ENTER,23000:ENTER')

emulators = threading.Semaphore(max(1, (os.cpu_count() or 2) // 2))    # each keeps a core busy; games mostly wait


def run_one(args, addr, count, keys, ms):
    """Check several calls of the function (args.nths, those it reaches); all must match."""
    worst = None
    for nth in sorted({min(n, count) for n in args.nths}):
        result = run_call(args, addr, nth, keys, ms)
        if result[1] == 'NOT-REACHED' and worst:      # call counts vary between runs
            break
        if result[1] != 'MATCH':
            return result
        worst = result
    return worst


def run_call(args, addr, nth, keys, ms):
    d = os.path.join(args.out, f'{addr:06x}')
    os.makedirs(d, exist_ok=True)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    env = dict(os.environ, OMF_HEADLESS='1', OMF_RUN_MS=str(ms), OMF_KEYS=keys,
               OMF_SNAP=f'{addr:x}:{nth}', OMF_SNAP_DIR=d, OMF_SNAP_EXIT='15')
    set_sound(env, args.sound)
    if args.lines:
        env.update(linecover.environment(os.path.join(d, 'gcov')))
    with children.temporary_folder(d) as tmp:           # a private copy: runs write to the game folder
        game = os.path.join(tmp, 'game')
        shutil.copytree(args.game, game)
        children.run([args.omf, '--dir', game], ms / 1000 + 60, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    before = os.path.join(d, f'snap_{addr:06x}_before.bin')
    if not os.path.exists(before):
        return addr, 'NOT-REACHED', ''
    if not os.path.exists(os.path.join(d, f'snap_{addr:06x}_after.bin')):
        return addr, 'NO-RETURN', ''
    extra = list(args.difftest_args)
    if addr in args.replaced:
        extra += ['--abi', '--ret-bits', str(args.replaced[addr])]
    try:
        with emulators:
            out = ''.join(children.run([sys.executable, os.path.join(HERE, 'difftest.py'), before] + extra, 600,
                                    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True))
    except subprocess.TimeoutExpired:
        return addr, 'TIMEOUT', ''

    last = out.strip().split()[-1] if out.strip() else ''
    status = last if last in ('MATCH', 'MISMATCH', 'INCOMPLETE') else 'ERROR'
    if 'Traceback' in out:
        status = 'ERROR'
    if args.lines and status == 'MATCH':
        lines = linecover.collect(os.path.join(d, 'gcov'))
        with args.lock:
            linecover.merge(args.total_lines, lines)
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
    ap.add_argument('--nths', default='3', help='which calls of each function to check, e.g. 1,3,20,200')
    ap.add_argument('--sound', action='store_true', help='run with sound (silent output); the default is without')
    ap.add_argument('--lines', help='with the build from linecover.py: write the hand-written lines run in matching calls')
    args = ap.parse_args()
    children.clean_up_when_stopped()
    args.lock, args.total_lines = threading.Lock(), {}
    args.omf, args.game, args.out = map(os.path.abspath, (args.omf, args.game, args.out))
    args.difftest_args = args.difftest_args.split()
    args.nths = [int(x) for x in args.nths.split(',')]
    args.replaced = {}
    rp = os.path.join(HERE, '..', '..', 'recomp', 'gen', 'replaced.txt')
    if os.path.exists(rp):
        for line in open(rp):
            a, bits = line.split()
            args.replaced[int(a, 16)] = int(bits)
    funcs = {}
    if os.path.isdir(args.coverage):
        scen = json.load(open(os.path.join(HERE, 'scenarios.json')))
        for name, sc in sorted(((k, v) for k, v in scen.items() if not k.startswith('_')), key=lambda kv: -kv[1]['ms']):
            path = os.path.join(args.coverage, f'coverage_{name}.txt')
            if os.path.exists(path):
                for line in open(path):
                    a, c = line.split()
                    funcs[int(a, 16)] = (int(c), sc['keys'], sc['ms'])     # shorter scenarios win
    else:
        for line in open(args.coverage):
            a, c = line.split()
            funcs[int(a, 16)] = (int(c), args.keys, args.ms)
    funcs = [(a,) + v for a, v in sorted(funcs.items())]
    if args.only:
        keep = {int(x, 16) for x in args.only.split(',')}
        funcs = [f for f in funcs if f[0] in keep]
    results = {}
    with ThreadPoolExecutor(args.jobs) as ex:
        # the functions called late in long scenarios first, so that they don't end up last
        jobs = [ex.submit(run_one, args, *f) for f in sorted(funcs, key=lambda f: -f[3])]
        for job in as_completed(jobs):
            addr, status, out = job.result()
            results[addr] = status
            if status in ('MISMATCH', 'ERROR'):
                with open(os.path.join(args.out, f'{addr:06x}', 'difftest.txt'), 'w') as f:
                    f.write(out)
            print(f'{addr:06x} {status}', flush=True)
    if args.lines:
        json.dump(args.total_lines, open(args.lines, 'w'))
    summary = {}
    for s in results.values():
        summary[s] = summary.get(s, 0) + 1
    print('summary:', summary)
    with open(os.path.join(args.out, 'results.txt'), 'w') as f:
        for a in sorted(results):
            f.write(f'{a:06x} {results[a]}\n')


if __name__ == '__main__':
    main()
