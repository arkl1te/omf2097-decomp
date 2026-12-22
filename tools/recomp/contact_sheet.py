#!/usr/bin/env python3
"""Tile PPM frame dumps into one PNG: one row per frames_* directory. Usage: contact_sheet.py dir out.png [per_row]"""
import glob
import os
import sys

from PIL import Image, ImageDraw

d, out = sys.argv[1], sys.argv[2]
per = int(sys.argv[3]) if len(sys.argv) > 3 else 6
rows = sorted(glob.glob(os.path.join(d, 'frames_*')))
W, H = 160, 100
sheet = Image.new('RGB', (W * per + 90, H * len(rows)), 'black')
draw = ImageDraw.Draw(sheet)
for r, fd in enumerate(rows):
    frames = sorted(glob.glob(os.path.join(fd, '*.ppm')))
    if len(frames) > per:
        step = len(frames) / per
        frames = [frames[int(i * step)] for i in range(per - 1)] + [frames[-1]]
    draw.text((2, r * H + 40), os.path.basename(fd)[7:][:14], fill='white')
    for c, f in enumerate(frames):
        sheet.paste(Image.open(f).convert('RGB').resize((W, H)), (90 + c * W, r * H))
sheet.save(out)
