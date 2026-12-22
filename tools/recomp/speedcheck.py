#!/usr/bin/env python3
"""Find hand-written functions (src/) that don't count their original instruction cost.

The speed limit (runtime/io.c, cpu_throttle) counts guest instructions; generated code adds them
with ICOUNT, hand-written code only where it calls ICOUNT itself. Uncounted hot code makes the
game run fast. This builds two profiling copies of recomp/ in WORK: one calling the hand-written
functions, one calling the originals (guest_NAME), both wrapping every replaced function to
record its own instruction count (callees reached through other wrappers excluded). Both run
the same scripted scenario; the report lists, per function, the original and the counted cost
per call and the instructions missing (or extra) at the original's call count.

  speedcheck.py WORK [--scenario fight] [--ms 40000] [--runs 1] [--game recomp/work/game_ref]

A function the hand-written side calls directly from C (not through its adapter) shows up as
"direct": its cost is then part of its caller's. Sessions differ slightly between runs, so judge
per-call costs rather than totals, and use --runs to average the frame counts.
"""
import argparse, json, os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RECOMP = os.path.join(ROOT, 'recomp')


def instrument(adapters, dispatch):
    names = re.findall(r'\{0x[0-9a-f]+u, guest_(\w+), (\w+), ', dispatch)    # (original, adapter)
    out = ['#include "cpu.h"', '#include "funcs.h"', '#include <stdio.h>', '#include <stdlib.h>',
           f'static uint64_t child, self_[{len(names)}], calls_[{len(names)}];',
           'static const char *nm[] = {' + ','.join(f'"{a}"' for _, a in names) + '};',
           'static void prof_dump(void) {',
           '    FILE *f = fopen(getenv("PROF_OUT"), "w");',
           '    if (!f) return;',
           '    fprintf(f, "TOTAL %llu 0\\n", (unsigned long long)icount);',
           f'    for (int i = 0; i < {len(names)}; i++)',
           '        if (calls_[i]) fprintf(f, "%s %llu %llu\\n", nm[i], (unsigned long long)self_[i], (unsigned long long)calls_[i]);',
           '    fclose(f);', '}',
           '__attribute__((constructor)) static void prof_init(void) { atexit(prof_dump); }']
    body = adapters.split('#include "funcs.h"\n', 1)[1]
    for i, (orig, ad) in enumerate(names):
        body, n = re.subn(rf'\bvoid {ad}\(void\) \{{', f'static void hw_{ad}(void) {{', body)
        assert n == 1, ad
        body += (f'void {ad}(void) {{\n    uint64_t s = icount, saved = child;\n    child = 0;\n'
                 f'#ifdef USE_ORIG\n    guest_{orig}();\n#else\n    hw_{ad}();\n#endif\n'
                 f'    uint64_t d = icount - s;\n    self_[{i}] += d - child;\n    calls_[{i}]++;\n'
                 f'    child = saved + d;\n}}\n')
    return '\n'.join(out) + '\n' + body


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
    a = ap.parse_args()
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
    for variant, flags in (('hand', ''), ('orig', '-DUSE_ORIG')):
        r = subprocess.run(['make', '-j', str(os.cpu_count()), f'B=b_{variant}', f'OUT=omf_{variant}',
                            f'EXTRA_CFLAGS={flags}'], cwd=src, capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stdout[-3000:] + r.stderr[-3000:])

    procs = []
    for run in range(a.runs):
        for variant in ('hand', 'orig'):
            game = os.path.join(a.work, f'game_{variant}_{run}')
            shutil.rmtree(game, ignore_errors=True)
            shutil.copytree(a.game, game)
            env = dict(os.environ, OMF_HEADLESS='1', OMF_RUN_MS=str(a.ms), OMF_KEYS=keys,
                       PROF_OUT=os.path.join(a.work, f'prof_{variant}_{run}.txt'))
            procs.append(subprocess.Popen([os.path.join(src, f'omf_{variant}'), '--dir', game], env=env,
                                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
    for p in procs:
        p.wait()

    frames = {v: [load(os.path.join(a.work, f'prof_{v}_{r}.txt')).get('frame_present_abi', (0, 0))[1]
                  for r in range(a.runs)] for v in ('orig', 'hand')}
    o, h = load(os.path.join(a.work, 'prof_orig_0.txt')), load(os.path.join(a.work, 'prof_hand_0.txt'))
    rows = []
    for name, (cost, calls) in o.items():
        if name == 'TOTAL':
            continue
        if name in h:
            per = h[name][0] / h[name][1]
            rows.append((cost - per * calls, name, calls, cost / calls, f'{per:10.1f}'))
        else:
            rows.append((cost, name, calls, cost / calls, '    direct'))   # counted in its caller
    rows.sort(key=lambda r: -abs(r[0]))
    total = o['TOTAL'][0]
    print(f'frames presented: original {frames["orig"]}, hand-written {frames["hand"]}')
    missing = sum(r[0] for r in rows)
    print(f'instructions missing: {missing / 1e6:.1f}M of {total / 1e6:.1f}M ({100 * missing / total:.1f}%)')
    print(f'{"function":34} {"calls":>9} {"orig/call":>10} {"hand/call":>10} {"missing":>9}')
    for miss, name, calls, per_o, per_h in rows[:a.top]:
        print(f'{name:34} {calls:9} {per_o:10.1f} {per_h} {miss / 1e6:8.2f}M')


if __name__ == '__main__':
    main()
