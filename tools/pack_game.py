#!/usr/bin/env python3
"""The game's own data, data/game.bin: the masks of the scenes, the fighters and the marks.

The original has its scenes packed and its fighters in rows with a mask beside them, so
gfx/pictures.json cannot describe them. The game brings each to a plain form in RAM and
puts a mask over it. This program makes the same plain form here, and writes the masks. A
mask alone shows nothing of the original.

  a scene     one byte for each pixel, the PNG's index XOR 0xFF where the original has ink
  a fighter   tiles of 16x16 pixels, 4 bits each, the index XOR 15 where the original has ink
  a mark      such a tile, with the 8x8 pixels of the original in its middle

The layout of the file, in this order:

  the scenes      2 x 49152 bytes
  the tiles       128 bytes each: those of the marks, then those of the frames in their order
  the colours     2 x 390 bytes: indexes 32 to 226, 2 bytes each as in an .nxp
                  10 x 32 bytes: the fighters, 16 colours each
                  32 bytes: the marks
  the frames      71 x 24 bytes: see FRAME below
  the size        how many tiles there are, 2 bytes, low byte first

FRAME: the number of the first tile, 2 bytes; how many tiles; the rows and the bytes in a row
of the original, for its time; a free byte; then 2 bytes for each tile, x and y from the place
of the frame, 9 at most. The order of the frames is FRAMES in tools/map/shapes.py.

usage: pack_game.py [--check]     --check compares data/game.bin with the PNGs
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools', 'map'), os.path.join(ROOT, 'tools', 'art')]
import fighters  # noqa: E402
import marks  # noqa: E402
from orig import MEM  # noqa: E402
from shapes import FRAMES, H, W, frame_address, ink, scene  # noqa: E402

FRAME_SIZE, MOST = 24, 9
MARKS = 0x7BE0
FIRST, COUNT = 32, 195
FILE = os.path.join(ROOT, 'data', 'game.bin')


def entry(c):
    """RRRGGGBB, then the low bit of blue."""
    r, g, b = c
    return bytes([r << 5 | g << 2 | b >> 1, b & 1])


def levels(image, i):
    p = (image.getpalette() + [0] * 768)[3 * i:3 * i + 3]
    return tuple(round(v * 7 / 255) for v in p)


def cut(rows):
    """The fewest tiles over a picture: (x, y) of each."""
    dots = {(x, y) for y, row in enumerate(rows) for x, v in enumerate(row) if v != fighters.CLEAR}
    best = None
    left, top = min(x for x, _ in dots), min(y for _, y in dots)
    for dy in range(16):
        for dx in range(16):
            tiles = {((x - left + dx) >> 4, (y - top + dy) >> 4) for x, y in dots}
            if best is None or len(tiles) < len(best[2]):
                best = dx, dy, tiles
    dx, dy, tiles = best
    return sorted((left - dx + 16 * i, top - dy + 16 * j) for i, j in tiles)


def tile_mask(rows, plain, x, y):
    out = bytearray()
    for b in range(y, y + 16):
        for a in range(x, x + 16, 2):
            v = 0
            for k in (a, a + 1):
                inside = 0 <= k < len(rows[0]) and 0 <= b < len(rows)
                v = v << 4 | (rows[b][k] ^ (15 if plain[b][k] else 0) if inside else fighters.CLEAR)
            out.append(v)
    return bytes(out)


def make():
    scenes, colours = b'', b''
    for n in range(2):
        image = Image.open(os.path.join(ROOT, 'art', 'scenes', f'{n + 1}.png'))
        plain, data = scene(n)[0], image.tobytes()
        scenes += bytes(data[256 * y + x] ^ (0xFF if plain[y][x] else 0) for y in range(192) for x in range(256))
        colours += b''.join(entry(levels(image, i)) for i in range(FIRST, FIRST + COUNT))
    tiles, frames, first = b'', b'', 0
    for n, rows in enumerate(marks.PICTURES):
        plain = [[0] * 16 for _ in range(16)]
        for y in range(8):
            for x in range(8):
                plain[4 + y][4 + x] = MEM[MARKS + 8 * n + y] >> (7 - x) & 1
        tiles += tile_mask(rows, plain, 0, 0)
        first += 1
    most = 0
    for who, n in FRAMES:
        image = Image.open(os.path.join(ROOT, 'art', 'fighters', f'{who}-{n:02}.png')).tobytes()
        rows = [image[W * y:W * (y + 1)] for y in range(H)]
        plain, places = ink(who, n), cut(rows)
        most = max(most, len(places))
        if len(places) > MOST:
            sys.exit(f'frame {who}-{n}: {len(places)} tiles')
        tiles += b''.join(tile_mask(rows, plain, x, y) for x, y in places)
        a = frame_address(who, n)
        record = bytes([first & 255, first >> 8, len(places), MEM[a], MEM[a + 1], 0]) + b''.join(bytes([x & 255, y & 255]) for x, y in places)
        frames += record.ljust(FRAME_SIZE, b'\0')
        first += len(places)
    colours += b''.join(entry(c) for p in fighters.PALETTES for c in p) + b''.join(entry(c) for c in marks.COLOURS)
    print(f'{first} tiles, {most} at most in a frame')
    return scenes + tiles + colours + frames + bytes([first & 255, first >> 8])


def main():
    data = make()
    if '--check' in sys.argv:
        same = open(FILE, 'rb').read() == data
        print('equal' if same else 'data/game.bin is not of these PNGs')
        sys.exit(not same)
    os.makedirs(os.path.dirname(FILE), exist_ok=True)
    with open(FILE, 'wb') as f:
        f.write(data)
    print(len(data), 'bytes')


if __name__ == '__main__':
    main()
