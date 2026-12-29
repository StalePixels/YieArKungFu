#!/usr/bin/env python3
"""Paints the frames of the fighters: art/fighters/W-NN.png, from the player's file.

W is 0 for the player and 1 to 8 for the opponent of that level. The opponent of level 9 has
the player's frames with a palette of his own. A picture has 16 colours: the same 16 parts
for all, in the colours of PALETTES.

The original has thin dark lines, light skin, a checkerboard for the clothes of opponents,
and thick ink for hair and for the player's trousers. This program finds those by rule. The
tables below say what no rule can tell: which light areas are shoes, belts, shields and
blades, and which ink is a weapon.

usage: fighters.py     and a sheet in build/art/fighters.png
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from shapes import CLEAR as NOTHING, FRAMES, H, INK, LIGHT, W, frame  # noqa: E402

LINE, HAIR, HAIR2, CLEAR, SKIN0, SKIN1, SKIN2, CLOTH0, CLOTH1, CLOTH2, CLOTH3, SHOE0, SHOE1, ARM0, ARM1, ARM2 = range(16)
SKIN, CLOTH, SHOE, ARM, SHIELD = 'skin', 'cloth', 'shoe', 'arm', 'shield'

BLACK = (0, 0, 0)
NONE = (7, 0, 7)
PALE = [(4, 2, 1), (6, 4, 3), (7, 6, 4)]
TAN = [(4, 2, 1), (6, 4, 2), (7, 5, 3)]
BROWN = [(3, 1, 0), (5, 3, 1), (7, 5, 2)]
STEEL = [(3, 3, 4), (5, 5, 6), (7, 7, 7)]
GOLD = [(3, 1, 0), (6, 4, 0), (7, 6, 2)]

# line, hair twice, nothing, skin, cloth from dark to light, shoes and belts, weapon: 0 to 7 each
PALETTES = [
    [BLACK, (1, 0, 0), (3, 2, 1), NONE] + TAN + [(0, 0, 3), (0, 1, 5), (1, 3, 7), (3, 5, 7)] + [(4, 4, 5), (7, 7, 7)] + BROWN,     # Oolong
    [BLACK, (1, 0, 0), (3, 2, 1), NONE] + PALE + [(3, 1, 0), (5, 1, 0), (7, 3, 0), (7, 5, 1)] + [(2, 0, 0), (4, 1, 0)] + BROWN,    # Buchu
    [BLACK, (1, 0, 1), (3, 1, 2), NONE] + PALE + [(3, 0, 2), (5, 0, 3), (7, 2, 5), (7, 4, 6)] + [(4, 4, 5), (7, 7, 7)] + STEEL,    # Star
    [BLACK, (1, 0, 0), (3, 2, 1), NONE] + TAN + [(4, 2, 0), (6, 4, 0), (7, 6, 0), (7, 7, 3)] + [(2, 0, 0), (5, 1, 0)] + BROWN,     # Nuncha
    [BLACK, (1, 0, 0), (3, 1, 0), NONE] + TAN + [(3, 0, 0), (5, 0, 0), (7, 1, 1), (7, 4, 3)] + [(4, 4, 5), (7, 7, 7)] + BROWN,     # Pole
    [BLACK, (1, 0, 0), (3, 2, 1), NONE] + PALE + [(0, 2, 1), (0, 3, 1), (1, 5, 2), (3, 7, 3)] + [(5, 3, 0), (7, 6, 1)] + GOLD,     # Club
    [BLACK, (1, 0, 1), (3, 1, 3), NONE] + PALE + [(4, 0, 0), (6, 0, 1), (7, 2, 2), (7, 5, 4)] + [(5, 3, 0), (7, 6, 1)]
    + [(5, 5, 6), (6, 6, 7), (7, 7, 7)],                                                                                           # Fan
    [BLACK, (1, 0, 0), (3, 2, 1), NONE] + TAN + [(0, 2, 2), (0, 4, 3), (1, 6, 5), (4, 7, 6)] + [(2, 1, 0), (5, 3, 1)] + STEEL,     # Sword
    [BLACK, (1, 0, 0), (3, 2, 1), NONE] + TAN + [(2, 0, 3), (3, 1, 5), (5, 2, 7), (6, 4, 7)] + [(1, 1, 2), (3, 3, 4)] + BROWN,     # Tonfun
    [BLACK, (0, 0, 1), (1, 1, 4), NONE] + PALE + [(3, 3, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)] + [(4, 0, 0), (7, 1, 0)] + BROWN,    # Blues
]

LYING = {(0, 2), (0, 3)} | {(w, 2) for w in (1, 3, 4, 5, 7, 8)}     # the feet are up, the hands are down

# A point of a light area, and what the area is. Low areas are shoes and the others skin without this.
AREAS = {
    (0, 4): [(16, 23, SHOE), (26, 24, SHOE)], (0, 5): [(36, 16, SHOE), (15, 27, SHOE)], (0, 6): [(23, 30, SHOE)],
    (0, 7): [(36, 16, SHOE)], (0, 9): [(36, 25, SHOE)], (0, 11): [(36, 41, SHOE)], (0, 15): [(27, 18, SHOE), (29, 36, CLOTH)],
    (0, 17): [(36, 18, SHOE)], (0, 19): [(36, 16, SHOE), (26, 28, SHOE), (20, 26, CLOTH)], (0, 20): [(27, 33, SHOE), (20, 33, SHOE)],
    (1, 3): [(36, 17, SHOE)], (1, 5): [(2, 6, SHOE)],
    (2, 3): [(37, 16, SHOE)], (2, 4): [(37, 26, SHOE)],
    (5, 0): [(30, 20, SHIELD), (24, 30, SHOE), (14, 30, SHOE), (19, 31, SHOE)],
    (5, 1): [(30, 20, SHIELD), (22, 30, SHOE), (14, 30, SHOE)],
    (5, 3): [(5, 18, SHIELD), (19, 34, SHOE), (13, 34, SHOE)],
    (5, 4): [(33, 20, SHIELD), (17, 35, SHOE), (10, 36, SHOE)],
    (5, 5): [(34, 25, SHIELD), (20, 35, SHOE)],
    (6, 0): [(26, 18, SHIELD)], (6, 1): [(28, 29, SHIELD)], (6, 2): [(15, 45, SKIN)], (6, 3): [(21, 34, SHIELD)],
    (7, 0): [(28, 15, SHIELD)], (7, 1): [(28, 15, SHIELD)], (7, 3): [(41, 20, SHIELD)], (7, 4): [(40, 27, SHIELD)], (7, 5): [(41, 41, SHIELD)],
    (8, 3): [(37, 16, SHOE)],
}

# Ink that is a weapon: near a line from one point to another.
WEAPONS = {
    (3, 0): [(33, 12, 36, 24, 1.5)], (3, 1): [(33, 12, 36, 24, 1.5)],
    (3, 3): [(37, 18, 47, 14, 3)], (3, 4): [(28, 29, 40, 25, 2.2)], (3, 5): [(12, 14, 11, 28, 1.5)],
    (4, 0): [(0, 20, 7, 20, 1.6), (33, 20, 40, 20, 1.6)], (4, 1): [(0, 20, 7, 20, 1.6), (33, 20, 40, 20, 1.6)],
    (4, 3): [(39, 11, 9, 41, 1.7)], (4, 4): [(33, 26, 47, 26, 1.7)], (4, 5): [(14, 11, 47, 45, 1.7)],
    (5, 0): [(9, 14, 14, 22, 4.6)], (5, 1): [(9, 14, 14, 22, 4.6)], (5, 3): [(38, 26, 47, 26, 4)], (5, 4): [(6, 18, 6, 28, 3.2)],
    (5, 5): [(12, 22, 17, 30, 4.6)],
    (8, 0): [(4, 12, 4, 24, 1.5), (36, 15, 36, 27, 1.5)], (8, 1): [(3, 14, 3, 27, 1.5)], (8, 3): [(3, 18, 8, 10, 1.8)],
    (8, 4): [(4, 14, 16, 14, 1.2), (37, 25, 47, 26, 1.6)], (8, 5): [(4, 16, 16, 16, 1.2), (40, 39, 47, 47, 2)],
}


def near(x, y):
    return ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))


def around(x, y):
    return [(x + i, y + j) for j in (-1, 0, 1) for i in (-1, 0, 1) if i or j]


def areas(points):
    points, out = set(points), []
    while points:
        todo, area = [points.pop()], set()
        while todo:
            p = todo.pop()
            area.add(p)
            for q in near(*p):
                if q in points:
                    points.discard(q)
                    todo.append(q)
        out.append(area)
    return out


def checkered(g):
    found = set()
    for phase in (0, 1):
        for wide, high in ((3, 2), (2, 3)):
            for y in range(H - high + 1):
                for x in range(W - wide + 1):
                    cells = [(x + i, y + j) for i in range(wide) for j in range(high)]
                    if all(g[b][a] == (INK if (a + b + phase) & 1 else LIGHT) for a, b in cells):
                        found |= set(cells)
    return found


def thick(ink):
    found = set()
    for x, y in ink:
        block = {(x + i, y + j) for i in range(3) for j in range(3)}
        if block <= ink:
            found |= block
    return found


def off_line(x, y, line):
    x0, y0, x1, y1, _ = line
    dx, dy = x1 - x0, y1 - y0
    t = max(0, min(1, ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy)))
    return ((x - x0 - t * dx) ** 2 + (y - y0 - t * dy) ** 2) ** .5


def depth(part, x, y, dx, dy, most=5):
    n = 0
    while n < most and (x + dx * (n + 1), y + dy * (n + 1)) in part:
        n += 1
    return n


def shade(part, x, y):
    """0 to 3: how much light falls on a pixel of a round thing. The light is up and left."""
    lit = min(depth(part, x, y, -1, -1), depth(part, x, y, -1, 0), depth(part, x, y, 0, -1) + 1)
    dark = min(depth(part, x, y, 1, 1), depth(part, x, y, 1, 0), depth(part, x, y, 0, 1) + 1)
    if dark == 0 and lit > 1:
        return 0
    if dark <= 1 and lit > 1:
        return 1
    if lit <= 1:
        return 3
    return 2


def paint(who, n):
    g = frame(who, n)
    out = [[CLEAR] * W for _ in range(H)]
    every = {(x, y): g[y][x] for y in range(H) for x in range(W)}
    # A few crossed lines on bare skin can look like clothes.
    cloth = {p for area in areas(checkered(g)) if len(area) >= 14 for p in area} if who else set()
    ink = {p for p, v in every.items() if v == INK} - cloth
    light = {p for p, v in every.items() if v == LIGHT} - cloth

    weapon = {p for p in ink for line in WEAPONS.get((who, n), []) if off_line(*p, line) <= line[4]}
    solid = thick(ink - weapon)
    hair = set()
    for area in areas(solid):
        # The player's trousers are the largest solid thing. In frame 4 a leg is apart.
        if not who and (len(area) > 90 or (n == 4 and min(y for _, y in area) > 12)):
            cloth |= area
        else:
            hair |= area

    kind = {}
    for area in areas(light):
        what = None
        for x, y, name in AREAS.get((who, n), []):
            if (x, y) in area:
                what = name
        if not what:
            low = min(y for _, y in area) >= 42 and len(area) <= 24
            what = SHOE if low != ((who, n) in LYING) else SKIN
            if len(area) <= 3:
                what = CLOTH if any(q in cloth for p in area for q in around(*p)) else SKIN
        for p in area:
            kind[p] = what
        if what == CLOTH:
            cloth |= area

    def outside(p):
        return any(every.get(q, NOTHING) == NOTHING for q in near(*p))

    # Ink between two parts of the clothes is a fold, and ink inside skin a crease.
    thin = ink - weapon - hair - cloth
    skin = {p for p, k in kind.items() if k == SKIN}
    dots = {p for area in areas(thin) if len(area) <= 2 for p in area}
    fold, crease = set(), set()
    for p in thin:
        if outside(p) or p in dots:
            continue
        beside = [q for q in around(*p) if q in kind or q in cloth or q in hair]
        if beside and all(q in cloth for q in beside):
            fold.add(p)
        elif beside and all(kind.get(q) == SKIN for q in beside):
            crease.add(p)

    for p in ink:
        x, y = p
        out[y][x] = LINE
    whole = cloth | fold
    for x, y in whole:
        if (x, y) in fold:
            c = CLOTH0
        elif every[x, y] == INK and not who and outside((x, y)):
            c = LINE
        else:
            c = CLOTH0 + shade(whole, x, y)
        out[y][x] = c
    for x, y in crease:
        out[y][x] = SKIN0
    for x, y in hair:
        out[y][x] = LINE if outside((x, y)) else HAIR2 if depth(hair, x, y, -1, -1) in (1, 2) and depth(hair, x, y, 1, 1) > 1 else HAIR
    body = skin | crease
    for (x, y), what in kind.items():
        if what == SKIN:
            s = shade(body, x, y)
            out[y][x] = SKIN1 if s <= 1 else SKIN2
        elif what == SHOE:
            out[y][x] = SHOE0 if depth(kind, x, y, 0, 1, 2) == 0 else SHOE1
        elif what == SHIELD:
            part = {p for p, k in kind.items() if k == SHIELD}
            s = shade(part, x, y)
            out[y][x] = (ARM0, ARM1, ARM1, ARM2)[s] if who == 5 else (ARM1, ARM1, ARM2, ARM2)[s]
    for x, y in weapon:
        up = depth(weapon, x, y, 0, -1, 3) + depth(weapon, x, y, -1, 0, 3)
        down = depth(weapon, x, y, 0, 1, 3)
        out[y][x] = ARM2 if up == 0 else ARM0 if down == 0 else ARM1
    return out


def save(path, rows, colours):
    image = Image.new('P', (len(rows[0]), len(rows)))
    image.putpalette([v * 255 // 7 for c in colours for v in c] + [0] * (768 - 3 * len(colours)))
    image.putdata([v for row in rows for v in row])
    os.makedirs(os.path.dirname(path), exist_ok=True)
    image.save(path)


def main():
    pictures = []
    for who, n in FRAMES:
        rows = paint(who, n)
        save(os.path.join(ROOT, 'art', 'fighters', f'{who}-{n:02}.png'), rows, PALETTES[who])
        pictures.append((who, rows))
    pictures += [(9, rows) for who, rows in pictures if not who]
    across, scale = 11, 3
    down = (len(pictures) + across - 1) // across
    sheet = Image.new('RGB', (across * W, down * (H - 14)), (108, 182, 200))
    for i, (who, rows) in enumerate(pictures):
        for y, row in enumerate(rows[:H - 15]):
            for x, v in enumerate(row):
                if v != CLEAR:
                    sheet.putpixel((i % across * W + x, i // across * (H - 14) + y), tuple(k * 255 // 7 for k in PALETTES[who][v]))
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    sheet.resize((sheet.width * scale, sheet.height * scale), 0).save(os.path.join(ROOT, 'build', 'art', 'fighters.png'))


if __name__ == '__main__':
    main()
