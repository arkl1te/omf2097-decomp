#!/usr/bin/env python3
"""Find hand-written functions (src/) that don't count their original instruction cost.

The speed limit (runtime/io.c, cpu_throttle) counts guest instructions; generated code adds them
with ICOUNT, hand-written code only where it calls ICOUNT itself. Uncounted hot code makes the
game run fast. This builds two profiling copies of recomp/ in WORK: one calling the hand-written
functions, one calling the originals (guest_NAME), both wrapping every replaced function to
record its instruction count, callees included (hand-written functions call each other directly,
so a function's own share can't be told apart). Both run the same scripted scenario; the report
lists, per function, the original and the counted cost per call and the instructions missing (or,
negative, extra) at the original's call count. A callee's difference shows up in its callers too.

  speedcheck.py WORK [--scenario fight] [--ms 40000] [--runs 1] [--game recomp/work/game_ref]

Calls from C to C don't go through the adapters, so a function that the hand-written side called less
than half as often per frame is left out: its remaining calls come from other places. Check it through
its callers, or with the self-test, which prints both costs for equal inputs.
Sessions differ between runs (the game seeds its random numbers from the clock), so judge per-call
costs, and use --runs to compare the average number of frames presented. Functions that wait (delay_ticks) cost whatever the wait lasts.
"""
import argparse, json, os, re, shutil, statistics, subprocess, sys, time

import children
from coverage import set_sound

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RECOMP = os.path.join(ROOT, 'recomp')


def instrument(adapters, dispatch):
    names = re.findall(r'\{0x[0-9a-f]+u, guest_(\w+), (\w+), ', dispatch)    # (original, adapter)
    out = ['#include "cpu.h"', '#include "funcs.h"', '#include <stdio.h>', '#include <stdlib.h>',
           f'static uint64_t cost_[{len(names)}], calls_[{len(names)}];',
           'static const char *nm[] = {' + ','.join(f'"{a}"' for _, a in names) + '};',
           'int prof_frames;', 'static void prof_dump(void) {',
           '    FILE *f = fopen(getenv("PROF_OUT"), "w");',
           '    if (!f) return;',
           '    fprintf(f, "TOTAL %llu 0\\n", (unsigned long long)icount);',
           '    fprintf(f, "FRAMES 0 %d\\n", prof_frames);',
           f'    for (int i = 0; i < {len(names)}; i++)',
           '        if (calls_[i]) fprintf(f, "%s %llu %llu\\n", nm[i], (unsigned long long)cost_[i], (unsigned long long)calls_[i]);',
           '    fclose(f);', '}',
           '__attribute__((constructor)) static void prof_init(void) { atexit(prof_dump); }']
    body = adapters.split('#include "funcs.h"\n', 1)[1]
    for i, (orig, ad) in enumerate(names):
        body, n = re.subn(rf'\bvoid {ad}\(void\) \{{', f'static void hw_{ad}(void) {{', body)
        assert n == 1, ad
        body += (f'void {ad}(void) {{\n    uint64_t s = icount;\n'
                 f'#ifdef USE_ORIG\n    guest_{orig}();\n#else\n    hw_{ad}();\n#endif\n'
                 f'    cost_[{i}] += icount - s;\n    calls_[{i}]++;\n}}\n')
    return '\n'.join(out) + '\n' + body


def count_frames(tree):
    """Count every frame_present call, also the direct ones from C, in both variants."""
    found = 0
    for d in ('gen', 'src'):
        for f in os.listdir(os.path.join(tree, d)):
            path = os.path.join(tree, d, f)
            if not f.endswith('.c'):
                continue
            text, n = re.subn(r'^(void (?:guest_)?frame_present\([^;{]*\) \{)', r'extern int prof_frames;\n\1 prof_frames++;',
                              open(path).read(), flags=re.M)
            if n:
                open(path, 'w').write(text)
                found += n
    assert found == 2, 'frame_present not found'


def load(path):
    d = {}
    for line in open(path):
        name, cost, calls = line.split()
        d[name] = (int(cost), int(calls))
    return d


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('work')
    ap.add_argument('--scenario', default='fight')
    ap.add_argument('--ms', type=int, default=40000)
    ap.add_argument('--runs', type=int, default=1)
    ap.add_argument('--game', default=os.path.join(RECOMP, 'work', 'game_ref'))
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--sound', action='store_true', help='run with sound (silent output); the default is without')
    a = ap.parse_args()
    children.clean_up_when_stopped()
    keys = json.load(open(os.path.join(ROOT, 'tools', 'recomp', 'scenarios.json')))[a.scenario]['keys']

    src = os.path.join(a.work, 'src_tree')
    os.makedirs(src, exist_ok=True)
    for d in ('gen', 'src', 'runtime'):
        shutil.rmtree(os.path.join(src, d), ignore_errors=True)
        shutil.copytree(os.path.join(RECOMP, d), os.path.join(src, d))
    for f in ('Makefile', 'OMF.ICO'):
        shutil.copy(os.path.join(RECOMP, f), src)
    os.makedirs(os.path.join(src, 'build'), exist_ok=True)
    shutil.copy(os.path.join(RECOMP, 'build', 'omf_ico.h'), os.path.join(src, 'build'))
    gen = os.path.join(src, 'gen')
    text = instrument(open(os.path.join(gen, 'adapters.c')).read(), open(os.path.join(gen, 'dispatch.c')).read())
    open(os.path.join(gen, 'adapters.c'), 'w').write(text)
    count_frames(src)
    for variant, flags in (('hand', ''), ('orig', '-DUSE_ORIG')):
        make = children.start(['make', '-j', str(os.cpu_count()), f'B=b_{variant}', f'OUT=omf_{variant}',
                               f'EXTRA_CFLAGS={flags}'], cwd=src, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        out, errors = make.communicate()
        if make.returncode:
            sys.exit(out[-3000:] + errors[-3000:])

    procs = []
    for run in range(a.runs):
        if run:
            time.sleep(0.3)                 # another clock tick: another random seed
        for variant in ('hand', 'orig'):
            game = os.path.join(a.work, f'game_{variant}_{run}')
            shutil.rmtree(game, ignore_errors=True)
            shutil.copytree(a.game, game)
            env = dict(os.environ, OMF_HEADLESS='1', OMF_RUN_MS=str(a.ms), OMF_KEYS=keys, OMF_PARTICLE_COST='1', OMF_LOADING_COST='1',
                       PROF_OUT=os.path.join(a.work, f'prof_{variant}_{run}.txt'))
            set_sound(env, a.sound)
            procs.append(children.start([os.path.join(src, f'omf_{variant}'), '--dir', game], env=env,
                                        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
    for p in procs:
        p.wait()

    profs = {v: [load(os.path.join(a.work, f'prof_{v}_{r}.txt')) for r in range(a.runs)] for v in ('orig', 'hand')}
    frames = {v: [d['FRAMES'][1] for d in profs[v]] for v in profs}
    # everything per function is summed over the runs
    o, h = ({k: tuple(sum(d.get(k, (0, 0))[i] for d in profs[v]) for i in (0, 1)) for k in set().union(*profs[v])}
            for v in ('orig', 'hand'))
    rows = []
    for name, (cost, calls) in o.items():
        if name in ('TOTAL', 'FRAMES'):
            continue
        if name in h and h[name][1] * o['FRAMES'][1] > calls * h['FRAMES'][1] / 2:
            per = h[name][0] / h[name][1]
            rows.append((cost - per * calls, name, calls, cost / calls, f'{per:10.1f}'))
    rows.sort(key=lambda r: -abs(r[0]))
    total = o['TOTAL'][0]
    print(f'frames presented: original {frames["orig"]}, hand-written {frames["hand"]}')
    if a.runs > 1:
        m = {v: (statistics.mean(f), statistics.stdev(f) / a.runs ** 0.5) for v, f in frames.items()}
        print(f'on average: original {m["orig"][0]:.1f} +- {m["orig"][1]:.1f}, '
              f'hand-written {m["hand"][0]:.1f} +- {m["hand"][1]:.1f}')
    print(f'instructions counted: original {total / 1e6:.1f}M, hand-written {h["TOTAL"][0] / 1e6:.1f}M')
    print(f'{"function":34} {"calls":>9} {"orig/call":>10} {"hand/call":>10} {"missing":>9}')
    for miss, name, calls, per_o, per_h in rows[:a.top]:
        print(f'{name:34} {calls:9} {per_o:10.1f} {per_h} {miss / 1e6:8.2f}M')


if __name__ == '__main__':
    main()
