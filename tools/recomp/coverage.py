#!/usr/bin/env python3
"""Run every scenario in scenarios.json with a tracing build and record which guest functions run.

Each scenario gets a fresh copy of the game folder. Writes out_dir/coverage_<scenario>.txt
("address calls"), log_<scenario>.txt and frames_<scenario>/ (every 5 s).

Usage: coverage.py omf-trace game_dir out_dir [--sound] [scenario ...]

--sound plays sound too (to a silent output). Without it the game makes the same sound driver calls,
but nothing is mixed or ever finishes playing.
"""
import json
import os
import shutil
import sys

import children

HERE = os.path.dirname(os.path.abspath(__file__))


def set_sound(env, on):
    """Headless runs have sound only when an SDL audio driver is chosen (runtime/masi.c)."""
    if on:
        env['SDL_AUDIO_DRIVER'] = 'dummy'
    else:
        env.pop('SDL_AUDIO_DRIVER', None)


def main():
    children.clean_up_when_stopped()
    args = [x for x in sys.argv[1:] if x != '--sound']
    omf, game, out = (os.path.abspath(x) for x in args[:3])
    only = set(args[3:])
    scenarios = {k: v for k, v in json.load(open(os.path.join(HERE, 'scenarios.json'))).items()
                 if not k.startswith('_') and (not only or k in only)}
    os.makedirs(out, exist_ok=True)
    procs = []
    for name, sc in scenarios.items():
        g = os.path.join(out, f'game_{name}')
        shutil.rmtree(g, ignore_errors=True)
        shutil.copytree(game, g)
        frames = os.path.join(out, f'frames_{name}')
        shutil.rmtree(frames, ignore_errors=True)
        os.makedirs(frames)
        env = dict(os.environ, OMF_HEADLESS='1', OMF_RUN_MS=str(sc['ms']), OMF_KEYS=sc['keys'],
                   OMF_COVERAGE=os.path.join(out, f'coverage_{name}.txt'), OMF_DUMP_DIR=frames, OMF_DUMP_EVERY='350')
        set_sound(env, '--sound' in sys.argv)
        log = open(os.path.join(out, f'log_{name}.txt'), 'w')
        procs.append((name, children.start([omf, '--dir', g], env=env, stdout=log, stderr=log)))
    total = set()
    for name, p in procs:
        rc = p.wait()
        path = os.path.join(out, f'coverage_{name}.txt')
        funcs = {l.split()[0] for l in open(path)} if os.path.exists(path) else set()
        total |= funcs
        print(f'{name:12s} exit {rc}  {len(funcs)} functions')
    print(f'all scenarios: {len(total)} functions')


if __name__ == '__main__':
    main()
