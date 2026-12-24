#!/usr/bin/env python3
"""Which lines of the hand-written code (src/) have run in a verified comparison with the original?

A function can "match" without its interesting lines ever running. This builds the game with gcov
counters in src/ that count only inside verified calls (runtime/cpu.c, lines_reset), and reports the
lines no matching self-test or replay has run.

  linecover.py build                          build recomp/work/cover/omf
  linecover.py selftests [--n 300] [--part 2/4]   run all saved self-tests, or every fourth from the second on
                                              -> recomp/work/cover/selftests*.json
  regress.py recomp/work/cover/omf GAME COV OUT --lines recomp/work/cover/regress.json ...   the same for replays
  linecover.py report [--all]                 lines neither has run, by function (--all: with their text)
"""
import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import children

HERE = os.path.dirname(os.path.abspath(__file__))
RECOMP = os.path.join(HERE, '..', '..', 'recomp')
COVER = os.path.abspath(os.path.join(RECOMP, 'work', 'cover'))
NOTES = os.path.join(COVER, 'build', 'src')


def environment(where):
    """Environment that makes the game write its counters into the folder `where`."""
    os.makedirs(where, exist_ok=True)
    return dict(GCOV_PREFIX=where, GCOV_PREFIX_STRIP='99')


def collect(where):
    """{file: {line: runs}} from the counters in `where`."""
    lines = {}
    data = glob.glob(os.path.join(where, '*.gcda'))
    for f in data:
        note = os.path.basename(f)[:-5] + '.gcno'
        if not os.path.exists(os.path.join(where, note)):
            os.symlink(os.path.join(NOTES, note), os.path.join(where, note))
    if not data:
        return lines
    out = subprocess.run(['gcov', '-t', '-j'] + [os.path.basename(f) for f in data], cwd=where, capture_output=True, text=True).stdout
    for doc in out.splitlines():
        if not doc.startswith('{'):
            continue
        for f in json.loads(doc)['files']:
            if not f['file'].startswith('src/') or not f['file'].endswith('.c'):
                continue
            d = lines.setdefault(f['file'], {})
            for l in f['lines']:
                d[l['line_number']] = d.get(l['line_number'], 0) + l['count']
    return lines


def merge(total, lines):
    for f, d in lines.items():
        t = total.setdefault(f, {})
        for line, n in d.items():
            t[int(line)] = t.get(int(line), 0) + n


def selftests(n, part):
    children.clean_up_when_stopped()
    game = os.environ.get('GAME', os.path.join(RECOMP, 'work', 'game_ref'))
    specs = [l.strip() for l in open(os.path.join(HERE, 'selftests.txt')) if l.strip() and l[0] != '#']
    number, parts = map(int, part.split('/'))
    specs = specs[number - 1::parts]
    keys = json.load(open(os.path.join(HERE, 'scenarios.json')))['fight']['keys']
    places = {'fight': dict(OMF_KEYS=keys, OMF_SELFTEST_MS='23000', OMF_SELFTEST_IN='0x1e5c8'),      # as in selftest.sh
              'lab': dict(OMF_KEYS=keys[:keys.index(',9500')] + ',11000:ENTER', OMF_SELFTEST_MS='16000', OMF_SELFTEST_IN='0x3bdbc'),
              'melee': dict(OMF_KEYS=keys[:keys.index(',13000')], OMF_SELFTEST_MS='13500', OMF_SELFTEST_IN='0x1e5e0')}

    def one(spec):
        with children.temporary_folder() as tmp:
            g = os.path.join(tmp, 'game')
            shutil.copytree(game, g)
            env = dict(os.environ, OMF_HEADLESS='1', OMF_RUN_MS='300000', OMF_SELFTEST=spec.split('/')[-1],
                       OMF_SELFTEST_N=str(n), **environment(os.path.join(tmp, 'gcov')),
                       **(places[spec.split('/')[0]] if '/' in spec else {}))
            text, _ = children.run([os.path.join(COVER, 'omf'), '--dir', g], env=env, stdout=subprocess.PIPE,
                                   stderr=subprocess.DEVNULL, text=True, errors='replace')
            ok = re.search(r'^selftest .*: MATCH', text, re.M)
            return spec, bool(ok), collect(os.path.join(tmp, 'gcov')) if ok else {}

    total, bad = {}, 0
    with ThreadPoolExecutor(14) as ex:
        for spec, ok, lines in ex.map(one, specs):
            merge(total, lines)
            if not ok:
                bad += 1
                print('does not match:', spec)
    json.dump(total, open(os.path.join(COVER, f'selftests{number if parts > 1 else ""}.json'), 'w'))
    print(f'{len(specs)} self-tests, {bad} without a match')


def functions(path):
    """[(first line, last line, name)] of the functions defined in a C file (they start in column 0)."""
    found, name, start = [], None, 0
    for i, line in enumerate(open(path), 1):
        m = re.match(r'[A-Za-z_][\w \t*]*?\b(\w+)\(.*\{\s*(\}.*)?$', line)
        if m and name is None:
            name, start = m[1], i
            if m[2]:
                found.append((start, i, name))
                name = None
        elif line.startswith('}') and name:
            found.append((start, i, name))
            name = None
    return found


def report(show_all):
    total = {}
    for f in glob.glob(os.path.join(COVER, '*.json')):
        merge(total, json.load(open(f)))
    run = lines_all = 0
    missing = []
    for f in sorted(os.path.relpath(p, RECOMP) for p in glob.glob(os.path.join(RECOMP, 'src', '*.c'))):
        d = total.get(f, {})
        text = open(os.path.join(RECOMP, f)).read().split('\n')
        for first, last, name in functions(os.path.join(RECOMP, f)):
            mine = {l: n for l, n in d.items() if first <= l <= last}
            miss = sorted(l for l, n in mine.items() if not n)
            lines_all += len(mine)
            run += len(mine) - len(miss)
            if miss or not mine:
                missing.append((f, name, len(mine), miss, text))
    print(f'{run} of {lines_all} hand-written lines have run in a verified comparison')
    for f, name, n, miss, text in missing:
        print(f'{f} {name}: ' + ('never' if len(miss) == n else f'{len(miss)} of {n} lines not run: ' + ' '.join(map(str, miss))))
        if show_all and len(miss) != n:
            for l in miss:
                print(f'    {l:4} {text[l - 1].strip()[:130]}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('what', choices=['build', 'selftests', 'report'])
    ap.add_argument('--n', type=int, default=300)
    ap.add_argument('--part', default='1/1')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    if a.what == 'build':
        shutil.rmtree(COVER, ignore_errors=True)
        os.makedirs(COVER)
        sys.exit(subprocess.run(['make', '-j16', 'B=work/cover/build', 'OUT=work/cover/omf', 'EXTRA_CFLAGS=-DOMF_TRACE -DOMF_LINES',
                                 'SRC_CFLAGS=--coverage -O0'], cwd=RECOMP, stdout=subprocess.DEVNULL).returncode)
    if a.what == 'selftests':
        selftests(a.n, a.part)
    else:
        report(a.all)


if __name__ == '__main__':
    main()
