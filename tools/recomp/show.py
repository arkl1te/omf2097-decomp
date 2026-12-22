#!/usr/bin/env python3
"""Print generated functions compactly, for reading while rewriting them by hand.

Usage: show.py ADDR_OR_NAME ...   (e.g. show.py 05cd48 lang_string)
Flag-computation blocks are abbreviated to the operation they perform.
"""
import glob
import os
import re
import sys

GEN = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'recomp', 'gen')
FLAGS_RE = re.compile(r'\{ uint\d+_t a = (.*?), b = (.*?); (?:uint32_t c = cpu\.cf; )?uint\d+_t r = \(uint\d+_t\)\((.*?)\); .*?\}')


def compact(line):
    m = FLAGS_RE.search(line)
    if m:
        a, b, expr = m.groups()
        dest = re.search(r'(\S+) = r; \}', line)
        op = {'a - b': 'cmp', 'a & b': 'test'}.get(expr, expr)
        line = line[:m.start()] + (f'{dest.group(1)} = {expr.replace("a", a, 1).replace("b", b, 1)}'
                                   if dest else f'[flags: {op} {a}, {b}]') + ';  [sets flags]' + line[m.end():]
    line = re.sub(r'\s{2,}// ', '  // ', line)
    return line


def main():
    want = sys.argv[1:]
    text = ''.join(open(f).read() for f in sorted(glob.glob(os.path.join(GEN, '*.c'))))
    for m in re.finditer(r'/\* (\S+) @ 0x([0-9a-f]+)([^\n]*)\*/\nvoid [^\n]*\n(.*?)\n\}\n', text, re.S):
        name, addr = m.group(1), m.group(2)
        if not any(w.lower().lstrip('0x').lstrip('0') == addr.lstrip('0') or w == name for w in want):
            continue
        print(f'/* {name} @ 0x{addr}{m.group(3)}*/')
        for line in m.group(4).split('\n'):
            if 'ICOUNT(' in line or 'FN_ENTER(' in line:
                continue
            print(compact(line))
        print()


if __name__ == '__main__':
    main()
