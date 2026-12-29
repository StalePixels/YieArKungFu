#!/usr/bin/env python3
"""Paints the loading screen: art/loading/screen.png, from the player's file.

The letters and the marks are the original's. The sky, the sun and the hills are new.
"""
import math
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import MEM  # noqa: E402

SKY = [(0, 0, 1), (1, 0, 2), (2, 0, 2), (3, 0, 2), (4, 0, 2), (5, 1, 1), (6, 2, 1), (7, 3, 1), (7, 5, 2)]
SUN = [(7, 7, 4), (7, 7, 2), (7, 6, 1), (7, 5, 0), (7, 4, 0), (7, 3, 0)]
FAR, HILL, EARTH = (3, 0, 1), (1, 0, 1), [(1, 0, 1), (0, 0, 1), (0, 0, 0)]
TITLE = [(7, 7, 6), (7, 7, 4), (7, 6, 2), (7, 5, 1), (7, 3, 0), (7, 1, 0), (6, 0, 0), (4, 0, 0)]
EDGE, FALLS = (0, 0, 0), (2, 0, 0)
LOGO = [(6, 7, 7), (4, 7, 7), (2, 6, 7), (1, 5, 6), (0, 4, 6), (0, 3, 5)]
MAKER = [(7, 7, 7), (6, 6, 7), (5, 5, 6)]

BITS = [[MEM[0x4000 + ((y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3)] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(192)]


def ink(x, y):
    return 0 <= x < 256 and 0 <= y < 192 and BITS[y][x]


def mix(ramp, t):
    return ramp[max(0, min(len(ramp) - 1, int(t * len(ramp))))]


def far(x):
    return 98 + 7 * math.sin(x / 19) + 5 * math.sin(x / 7.3 + 2) + 3 * math.sin(x / 3.1)


def hill(x):
    return 110 - 9 * math.sin(x / 41 + .6) + 2.5 * math.sin(x / 6 + 1)


def behind(x, y):
    if y > hill(x):
        return mix(EARTH, (y - 112) / 60)
    if y > far(x):
        return FAR
    r = math.hypot(x - 128, y - 62)
    if r < 54:
        return mix(SUN, (y - 8) / 92)
    return mix(SKY, y / 112)


def main():
    out = [[behind(x, y) for x in range(256)] for y in range(192)]
    for y in range(192):
        for x in range(256):
            if y < 96:
                top = 14 if y < 52 else 55
                if ink(x, y):
                    out[y][x] = mix(TITLE, (y - top) / 34)
                elif any(ink(x + i, y + j) for i in range(-2, 3) for j in range(-2, 3) if abs(i) + abs(j) < 4):
                    out[y][x] = EDGE
                elif any(ink(x - 4 + i, y - 4 + j) for i in (-1, 0, 1) for j in (-1, 0, 1)):
                    out[y][x] = FALLS
            elif ink(x, y):
                out[y][x] = mix(LOGO, (y - 122) / 56) if x < 150 else mix(MAKER, (y - 150) / 20)
    colours = {}
    rows = [colours.setdefault(c, len(colours)) for row in out for c in row]
    image = Image.new('P', (256, 192))
    image.putpalette([v * 255 // 7 for c in colours for v in c] + [0] * (768 - 3 * len(colours)))
    image.putdata(rows)
    os.makedirs(os.path.join(ROOT, 'art', 'loading'), exist_ok=True)
    image.save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    image.convert('RGB').resize((1024, 768), 0).save(os.path.join(ROOT, 'build', 'art', 'loading.png'))


if __name__ == '__main__':
    main()
