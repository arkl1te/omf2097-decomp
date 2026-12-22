#!/usr/bin/env python3
"""Long-session test: a random player plays for hours of game time, looking for crashes, fatal
errors, hangs, writes past the end of a memory block (OMF_GUARD) and things that pile up (sounds,
songs, memory).

  soak.py recomp/omf GAME OUT [--minutes 30] [--runs 2] [--speed 30] [--jobs 14] [--plan NAME] [--seed N]

Each plan below starts on another part of the game, then random keys take over (OMF_RANDOM_KEYS).
Every run gets MINUTES of game time, played SPEED times faster than real time with sound on (a
silent output) in a private copy of GAME; when the player picks QUIT the game is started again.
With omf-trace, OUT/coverage.txt lists every guest function reached. Exit status 1 = problems found;
OUT/PLAN_SEED/ keeps each run's logs and game folder.
"""
import argparse
import os
import re
import shutil
import signal
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

import children

HERE = os.path.dirname(os.path.abspath(__file__))

# From the menu, ESC moves the cursor to QUIT; UP x9 from there reaches ONE PLAYER GAME.
MENU = '3000:ESC,5000:ESC,'


def ups(n):
    return ','.join(f'{6000 + 500 * i}:UP' for i in range(n))


# Player 1 plays with ENTER and the arrows, player 2 with W E D C X Z A Q, TAB (punch) and CTRL
# (kick), here as scancodes. Every plan needs a few of the second player's: a random choice may
# lead to a two-player match, which waits for both. E (12) in the mech lab shows the ending of a
# tournament already won.
FIGHT = 'ENTER ENTER ENTER ENTER LEFT RIGHT 0F 1E 20'
MENUS = 'ENTER ENTER ENTER ENTER UP DOWN DOWN LEFT RIGHT LEFT RIGHT 0F'
PLANS = {                                     # start keys, random keys, OMF_EASY_WINS
    'one_player': (MENU + ups(9) + ',11000:ENTER', FIGHT, False),
    'one_player_wins': (MENU + ups(9) + ',11000:ENTER', FIGHT + ' UP DOWN', True),
    'two_player': (MENU + ups(8) + ',11000:ENTER', FIGHT + ' 11 12 2E 2D 2C 10 0F 1D RSHIFT', False),
    'tournament': (MENU + ups(7) + ',11000:ENTER', FIGHT + ' UP DOWN', False),
    'tournament_wins': (MENU + ups(7) + ',11000:ENTER', FIGHT + ' ENTER UP DOWN Y 12', True),
    'mech_lab': (MENU + ups(7) + ',11000:ENTER', MENUS + ' ESC Y 12', True),
    'endings': (MENU + ups(7) + ',11000:ENTER,16000:12', '12 12 ENTER ENTER ENTER', False),    # see winners
    'menus': ('3000:ESC,5000:ESC', MENUS + ' UP UP UP ESC', False),
}
SCREENS = {'main.bk': 'menu', 'melee.bk': 'pilots', 'vs.bk': 'versus', 'newsroom.bk': 'news', 'credits.bk': 'credits',
           'mechlab.bk': 'mechlab', 'players.pic': 'new pilot', 'north_am.trn': 'N.America', 'katushai.trn': 'Katushai',
           'war.trn': 'WAR', 'world.trn': 'World', 'end.bk': 'story end', 'end1.bk': 'end1', 'end2.bk': 'end2',
           'north_am.bk': 'N.America won', 'katushai.bk': 'Katushai won', 'war.bk': 'WAR won', 'world.bk': 'World won'}

BAD = re.compile(r'game error:|memory overrun|FATAL|cannot load|unhandled (int|port|function)|audio disabled|Sanitizer', re.I)
STATS = re.compile(r'stats: (\d+) samples, (\d+) songs, (\d+) KB guest memory in use, (\d+) KB at most')
MAX_SAMPLES, MAX_SONGS, MAX_KB = 300, 3, 16 * 1024    # the game has 300 sounds and frees each song


TOURNAMENTS = 'NORTH_AM', 'KATUSHAI', 'WAR', 'WORLD'
PILOT_SIZE = 0x1AC                            # scrambled: each byte is xored with its position + the size


def winners(game, seed):
    """Turn the saved pilots, if they have won a tournament, into winners of another one, with another
    robot: E in the mech lab then shows that ending. 44 seeds in a row cover every one."""
    for name in os.listdir(game):
        if name.lower().endswith('.chr'):
            with open(os.path.join(game, name), 'r+b') as f:
                key = [(PILOT_SIZE + i) & 0xFF for i in range(PILOT_SIZE)]
                pilot = bytearray(b ^ k for b, k in zip(f.read(PILOT_SIZE), key))
                pilot[0x2F:0x3C] = (TOURNAMENTS[seed % 4] + '.trn').encode().ljust(13, b'\0')
                pilot[0x1B] = seed // 4 % 11
                f.seek(0)
                f.write(bytes(b ^ k for b, k in zip(pilot, key)))


def play(a, plan, seed):
    keys, random_keys, wins = PLANS[plan]
    out = os.path.join(a.out, f'{plan}_{seed}')
    shutil.rmtree(out, ignore_errors=True)
    game = os.path.join(out, 'game')
    shutil.copytree(a.game, game)
    if plan == 'endings':
        winners(game, seed)
    r = dict(name=f'{plan}_{seed}', problems=[], games=0, fights=0, seconds=0.0, samples=0, songs=0, kb=0, screens={}, funcs={})
    while r['seconds'] < a.minutes * 60 - 20 and not r['problems']:
        r['games'] += 1
        ms = int((a.minutes * 60 - r['seconds']) * 1000)
        log, cov = (os.path.join(out, f'{kind}{r["games"]}.txt') for kind in ('log', 'coverage'))
        env = dict(os.environ, OMF_HEADLESS='1', OMF_RUN_MS=str(ms), OMF_KEYS=keys, OMF_STATS='1', OMF_GUARD='1',
                   OMF_RANDOM_KEYS=f'{seed * 1000 + r["games"]}:{random_keys}', OMF_COVERAGE=cov,
                   SDL_AUDIO_DRIVER='dummy', LD_PRELOAD=a.shim, FASTTIME=str(a.speed))
        env.pop('OMF_EASY_WINS', None)
        if wins:
            env['OMF_EASY_WINS'] = '1'
        begin = time.monotonic()
        with open(log, 'w') as f:
            p = children.start([a.omf, '--dir', game], env=env, stdout=f, stderr=f)
            try:
                rc = p.wait(ms / 1000 / a.speed * 2 + 30)
            except subprocess.TimeoutExpired:
                p.send_signal(signal.SIGABRT)          # leaves a core dump to look at
                p.wait()
                rc = 'hang'
        r['seconds'] += (time.monotonic() - begin) * a.speed
        text = open(log, errors='replace').read()
        for name in re.findall(r'open\((\w+\.(?:bk|pic|trn)),', text, re.I):
            r['screens'][name.lower()] = r['screens'].get(name.lower(), 0) + 1
        r['fights'] += len(re.findall(r'open\(arena\d\.bk', text, re.I))
        if rc not in (0, 10):                          # 0 = time is up, 10 = QUIT
            r['problems'].append(f'{log}: ' + ('hangs' if rc == 'hang' else f'killed by {signal.Signals(-rc).name}' if rc < 0 else f'exit {rc}'))
        r['problems'] += [f'{log}: {line.strip()[:200]}' for line in text.splitlines() if BAD.search(line)][:5]
        m = STATS.search(text)
        if m:
            samples, songs, _, kb = map(int, m.groups())
            r['samples'], r['songs'], r['kb'] = max(r['samples'], samples), max(r['songs'], songs), max(r['kb'], kb)
            if samples > MAX_SAMPLES or songs > MAX_SONGS or kb > MAX_KB:
                r['problems'].append(f'{log}: piles up: {m.group(0)}')
        if plan == 'endings' and TOURNAMENTS[seed % 4].lower() + '.bk' not in r['screens']:
            r['problems'].append(f'{log}: the ending never opened (is there a saved pilot who won a tournament?)')
        if os.path.exists(cov):
            for line in open(cov):
                addr, n = line.split()
                r['funcs'][addr] = r['funcs'].get(addr, 0) + int(n)
    return r


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('omf')
    ap.add_argument('game')
    ap.add_argument('out')
    ap.add_argument('--minutes', type=float, default=30)
    ap.add_argument('--runs', type=int, default=2, help='runs per plan')
    ap.add_argument('--speed', type=int, default=30)
    ap.add_argument('--jobs', type=int, default=14)
    ap.add_argument('--plan', action='append', choices=PLANS)
    ap.add_argument('--seed', type=int, default=1)
    a = ap.parse_args()
    children.clean_up_when_stopped()
    a.omf, a.game, a.out = map(os.path.abspath, (a.omf, a.game, a.out))
    os.makedirs(a.out, exist_ok=True)
    a.shim = os.path.join(a.out, 'fasttime.so')
    subprocess.run(['cc', '-O2', '-shared', '-fPIC', '-o', a.shim, os.path.join(HERE, 'fasttime.c')], check=True)
    todo = [(plan, a.seed + i) for i in range(a.runs) for plan in a.plan or PLANS]
    funcs, screens, failed = {}, {}, 0
    print(f'{"run":20} {"minutes":>7} {"games":>5} {"fights":>6} {"sounds":>6} {"songs":>5} {"memory":>8}')
    with ThreadPoolExecutor(a.jobs) as ex:
        for r in ex.map(lambda t: play(a, *t), todo):
            print(f'{r["name"]:20} {r["seconds"] / 60:7.1f} {r["games"]:5} {r["fights"]:6} {r["samples"]:6} {r["songs"]:5} '
                  f'{r["kb"]:6}KB  {"PROBLEM" if r["problems"] else "ok"}', flush=True)
            for p in r['problems']:
                print('   ', p)
            failed += bool(r['problems'])
            for name, n in r['screens'].items():
                screens[name] = screens.get(name, 0) + n
            for addr, n in r['funcs'].items():
                funcs[addr] = funcs.get(addr, 0) + n
    print('screens opened:', ', '.join(f'{label} {screens.get(name, 0)}' for name, label in SCREENS.items()))
    if funcs:
        with open(os.path.join(a.out, 'coverage.txt'), 'w') as f:
            f.writelines(f'{addr} {funcs[addr]}\n' for addr in sorted(funcs))
        print(f'{len(funcs)} guest functions reached')
    print(f'{failed} of {len(todo)} runs with problems')
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
