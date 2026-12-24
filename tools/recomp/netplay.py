#!/usr/bin/env python3
"""Network matches between two copies of the game on this computer, played by random keys, to test the network code.

  netplay.py recomp/omf-trace GAME OUT [--seconds 400] [--speed 8] [--seeds 1] [--code ON NO ..] [--jobs 8]

Every 60 frames of a fight both copies compare a checksum of where the robots are and what they do, and stop with "OUT OF
SYNC ERROR" if it differs, so a pair of the original code (O) and the hand-written code (N, for new) compares the two while
they play. Each pair plays with a good and with a bad connection, which loses and delays packets. In some runs the players also write to each other (Alt-C), open the
GAMEPLAY menu (Alt-G), or one of them quits; the other game has to notice that. The original needs omf-trace.

SECONDS are game time, SPEED times faster than real time. Exit status 1 = problems found; OUT/RUN/1 and 2 keep the logs.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import children

HERE = os.path.dirname(os.path.abspath(__file__))
FIGHT = 'ENTER ENTER ENTER ENTER ENTER LEFT RIGHT LEFT RIGHT UP DOWN RSHIFT RSHIFT RSHIFT 3B'      # and F1 for the help
START = '6000:ENTER,9000:ENTER,12000:ENTER,15000:ENTER,18000:ENTER,21000:ENTER,24000:ENTER'
ALT = '38'
PLANS = {        # keys of player 1 and of player 2, random keys
    'fights': (START, START, FIGHT),
    'talk': (START + f',40000:{ALT}:600,40300:2E,42000:14,42500:12,43000:1F,43500:14,44000:39,44500:0E,45000:0E,45500:0E,46000:52,46500:ENTER',
             START, 'ENTER 12 13 14 15 1E 1F 20 21 39 39 39 39 0E LEFT ENTER 1E 1F 17 18 16 31 32 30 2E 23 24 25'),
    'options': (START + f',35000:{ALT}:600,35300:22', START, 'ENTER ENTER UP DOWN DOWN LEFT RIGHT LEFT RIGHT ESC 3B'),
    'quit': (START + ',60000:ESC,61000:ESC,62000:ESC,63000:ESC,64000:15,65000:ESC,66000:15,67000:44', START, FIGHT),
}
CONNECTIONS = {'good': ('0', {}), 'bad': ('2', {'OMF_NET_LOSS': '10', 'OMF_NET_DELAY': '40'})}
BAD = re.compile(r'game error: *\S|memory overrun|FATAL|unhandled (int|port|function)|Sanitizer', re.I)
EXPECTED = re.compile(r'stopped responding|has left')


def play(job):
    number, plan, code, connection, seed, a = job
    name = f'{plan}_{code}_{connection}_{seed}'
    top = os.path.join(a.out, name)
    lag, extra = CONNECTIONS[connection]
    games = []
    for p in (1, 2):
        folder = os.path.join(top, str(p))
        shutil.copytree(a.game, os.path.join(folder, 'game'))
        env = dict(os.environ, OMF_HEADLESS='1', OMF_NET=f'{p},127.0.0.1:{a.port + 2 * number},NAME{p},{lag}', OMF_KEYS=PLANS[plan][p - 1],
                   OMF_RANDOM_KEYS=f'{seed * 2 + p}:{PLANS[plan][2]}', OMF_RUN_MS=str(a.seconds * 1000 + 2000 * p), OMF_GUARD='1', OMF_NO_SOUND='1',
                   LD_PRELOAD=a.shim, FASTTIME=str(a.speed), OMF_LOG_DOS='1', OMF_LOG_NET='1', **extra)
        env.pop('OMF_ORIGINAL', None)
        if code[p - 1] == 'O':
            env['OMF_ORIGINAL'] = '1'
        env['OMF_KEEP_MISTAKES'] = '1' if 'O' in code else '0'      # or the two would play different games
        games.append(children.start([a.omf, '--dir', os.path.join(folder, 'game')], env=env, stdout=open(os.path.join(folder, 'log'), 'w'),
                                      stderr=subprocess.STDOUT))
    problems, notes = [], []
    for p, g in enumerate(games, 1):
        try:
            g.wait(timeout=a.seconds / a.speed + 40)
        except subprocess.TimeoutExpired:
            g.kill()
            g.wait()
            problems.append(f'{p}: did not end')
        log = open(os.path.join(top, str(p), 'log'), errors='replace').read()
        # the original writes past a block in every two-player match, see "Bugs fixed" in the README
        problems += [f'{p}: {l.strip()[:200]}' for l in log.splitlines()
                     if BAD.search(l) and not EXPECTED.search(l) and not (code[p - 1] == 'O' and 'overrun' in l)][:3]
        if g.returncode not in (0, 10):
            problems.append(f'{p}: exit status {g.returncode}')
        fights = len(re.findall(r'open\(arena\d\.bk', log, re.I))
        packets = re.search(r'(\d+) packets sent, (\d+) received, (\d+) lost', log)
        notes.append(f'{fights:3} fights {packets[1] if packets else "?":>6} packets {packets[3] if packets else "?":>5} lost')
    for p in (1, 2):
        shutil.rmtree(os.path.join(top, str(p), 'game'))
    print(f'{name:24} {" | ".join(notes)}  {"PROBLEM " + "; ".join(problems) if problems else "ok"}', flush=True)
    return bool(problems)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('omf')
    ap.add_argument('game')
    ap.add_argument('out')
    ap.add_argument('--seconds', type=int, default=400)
    ap.add_argument('--speed', type=int, default=8)
    ap.add_argument('--seeds', type=int, default=1)
    ap.add_argument('--code', nargs='+', default=['OO', 'NN', 'ON', 'NO'])
    ap.add_argument('--plan', nargs='+', default=list(PLANS))
    ap.add_argument('--jobs', type=int, default=8)
    ap.add_argument('--port', type=int, default=21000)
    a = ap.parse_args()
    children.clean_up_when_stopped()
    a.omf, a.game, a.out = (os.path.abspath(x) for x in (a.omf, a.game, a.out))
    shutil.rmtree(a.out, ignore_errors=True)
    os.makedirs(a.out)
    a.shim = os.path.join(a.out, 'fasttime.so')
    subprocess.run(['cc', '-O2', '-shared', '-fPIC', '-o', a.shim, os.path.join(HERE, 'fasttime.c')], check=True)
    jobs = [(p, c, k, s) for s in range(1, a.seeds + 1) for p in a.plan for c in a.code for k in CONNECTIONS]
    with ThreadPoolExecutor(a.jobs) as pool:
        bad = sum(pool.map(play, [(i, *j, a) for i, j in enumerate(jobs)]))
    print(f'{bad} of {len(jobs)} pairs with problems')
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
