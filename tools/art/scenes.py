#!/usr/bin/env python3
"""Paints the two scenes: art/scenes/1.png and 2.png, from the player's file.

The colour of each pixel of the original says what it is of. The amount of ink around it
says how dark it is. The top 40 lines are the panel: its colours are drawn here, and the
program draws the texts and the bars over them. Indexes 0 to 31 are the common colours, and
a scene has 32 to 226.

usage: scenes.py
"""
import math
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from shapes import scene  # noqa: E402

BLACK, BLUE, RED, MAGENTA, GREEN, CYAN, YELLOW, WHITE = range(8)
PANEL = 40
FIRST, LAST = 32, 226

# The common colours: src/view/view.c has the same numbers.
COMMON = [(0, 0, 0), (0, 0, 1),                                                      # 0 black, 1 shadow of a text
          (7, 7, 7), (7, 7, 7), (7, 7, 6), (7, 7, 5), (7, 6, 4), (7, 6, 3), (7, 5, 2), (6, 4, 1),     # 2 to 9 text, by row
          (0, 0, 1), (1, 0, 1), (2, 0, 0),                                           # 10 page, 11, 12 its bands
          (7, 6, 3), (6, 4, 0), (3, 2, 0),                                           # 13 to 15 gold, light to dark
          (7, 6, 5), (7, 3, 2), (6, 0, 0), (4, 0, 0),                                # 16 to 19 energy
          (2, 1, 1), (1, 0, 0),                                                      # 20, 21 energy that is gone
          (7, 7, 2), (7, 5, 0), (7, 2, 0), (4, 1, 0),                                # 22 to 25 lives
          (3, 6, 7), (1, 4, 6), (4, 7, 4), (1, 5, 2), (5, 5, 6), (3, 3, 4)]          # 26 to 31 menu


def mix(ramp, t):
    return ramp[max(0, min(len(ramp) - 1, int(t * len(ramp))))]


class Scene:
    def __init__(self, n):
        self.bits, self.colours = scene(n)
        self.out = [[BLACK3] * 256 for _ in range(192)]
        self.sums = [[0] * 257 for _ in range(193)]
        for y in range(192):
            for x in range(256):
                dark = self.seen(x, y) == BLACK
                self.sums[y + 1][x + 1] = self.sums[y][x + 1] + self.sums[y + 1][x] - self.sums[y][x] + dark

    def cell(self, x, y):
        c = self.colours[(y >> 3) * 32 + (x >> 3)]
        return c & 7, c >> 3 & 7

    def seen(self, x, y):
        x, y = max(0, min(255, x)), max(0, min(191, y))
        ink, paper = self.cell(x, y)
        return ink if self.bits[y][x] else paper

    def dark(self, x, y, r=2):
        """The part of black in the square around a pixel, 0 to 1."""
        x0, y0, x1, y1 = max(0, x - r), max(0, y - r), min(256, x + r + 1), min(192, y + r + 1)
        s = self.sums
        return (s[y1][x1] - s[y0][x1] - s[y1][x0] + s[y0][x0]) / ((x1 - x0) * (y1 - y0))

    def part(self, x, y, colour, r=2):
        return sum(self.seen(x + i, y + j) == colour for i in range(-r, r + 1) for j in range(-r, r + 1)) / (2 * r + 1) ** 2

    def lone(self, x, y):
        """A black pixel with no black beside it: one of a pattern of dots."""
        return all(self.seen(x + i, y + j) != BLACK for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))

    def edge(self, x, y, colour, dx, dy, most=6):
        """The steps to the end of a colour, over the black lines in it."""
        for n in range(1, most):
            if self.seen(x + dx * n, y + dy * n) not in (colour, BLACK):
                return n
        return most

    def save(self, n):
        colours = list(COMMON)
        index = {}
        rows = []
        for row in self.out:
            for c in row:
                if c not in index:
                    index[c] = FIRST + len(index)
            rows.append([index[c] for c in row])
        if FIRST + len(index) - 1 > LAST:
            sys.exit(f'scene {n}: {len(index)} colours')
        colours += list(index)
        image = Image.new('P', (256, 192))
        image.putpalette([v * 255 // 7 for c in colours for v in c] + [0] * (768 - 3 * len(colours)))
        image.putdata([v for row in rows for v in row])
        os.makedirs(os.path.join(ROOT, 'art', 'scenes'), exist_ok=True)
        image.save(os.path.join(ROOT, 'art', 'scenes', f'{n}.png'))
        os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
        image.convert('RGB').resize((1024, 768), 0).save(os.path.join(ROOT, 'build', 'art', f'scene{n}.png'))
        print(f'scene {n}: {len(index)} colours')


BLACK3 = (0, 0, 0)


# Marks of our own on flat ground: a list of points for each, from its place.
TUFTS = [((0, 0), (1, 1), (2, 0)), ((0, 0), (0, 1), (2, 1), (2, 0)), ((0, 1), (1, 0), (1, 1))]
STONES = [((0, 0), (1, 0)), ((0, 0),), ((0, 0), (1, 0), (2, 0))]


def strew(out, shapes, top, allowed, darker, step=5):
    """Puts marks on ground of the colours `allowed`, farther apart to the front."""
    n, y = 7, top
    while y < 190:
        x = (n * 37) % 23
        while x < 250:
            n = (n * 73 + 41) % 1009
            points = [(x + i, y + j) for i, j in shapes[n % len(shapes)]]
            if all(out[b][a] in allowed for a, b in points):
                for a, b in points:
                    out[b][a] = darker[allowed.index(out[b][a])]
            x += 13 + n % 29
        y += step + (y - top) // 14


def panel(out, top, bottom):
    """Lacquer with a gold rail, in the colours of the scene."""
    for y in range(PANEL):
        for x in range(256):
            out[y][x] = mix([top, bottom], y / PANEL)
    for x in range(256):
        out[PANEL - 1][x] = (1, 0, 0)


# ---- 1: the falls ----

DAWN = [(3, 4, 7), (4, 5, 7), (5, 5, 7), (6, 6, 7), (7, 6, 6), (7, 6, 5), (7, 7, 5)]
HILL = [(1, 0, 2), (1, 1, 3), (2, 1, 4), (2, 2, 5), (3, 3, 5), (4, 4, 6)]
FALL = [(1, 3, 5), (2, 4, 6), (3, 5, 7), (5, 6, 7), (7, 7, 7)]
ROCK = [(1, 1, 1), (2, 2, 1), (3, 3, 2), (4, 4, 3), (5, 5, 4), (6, 6, 5), (7, 7, 6)]
MEADOW = [(1, 3, 1), (1, 4, 1), (2, 4, 1), (2, 5, 1), (3, 5, 1), (3, 6, 1), (4, 6, 1), (4, 7, 2)]


def falls():
    s = Scene(0)
    for y in range(PANEL, 192):
        for x in range(256):
            c, pair = s.seen(x, y), set(s.cell(x, y))
            d = s.dark(x, y)
            if c == WHITE and y < 57:
                k = mix(DAWN, (y - PANEL) / 17)
            elif y >= 112 and (CYAN in pair or (c == BLACK and y > 124)):
                # The meadow. The strokes on it are tufts of grass.
                far = (y - 112) / 80
                if c == BLACK:
                    k = (0, 1, 1) if d > .55 else (0, 2, 1) if y < 136 else (1, 3, 2)
                elif y < 136:
                    k = mix(MEADOW[1:5], 1 - d * 1.6)
                else:
                    k = mix(MEADOW[2:], far + (.12 if s.seen(x, y - 1) == BLACK else 0))
            elif c == CYAN or (pair <= {CYAN, BLUE, WHITE} and CYAN in pair and (c == WHITE or s.part(x, y, CYAN, 3) > .05)):
                # Water that falls, in streaks. The dots of the original are its spray.
                white, blue = s.part(x, y, WHITE), s.part(x, y, BLUE)
                streak = .16 * math.sin(x * 2.1) + .1 * math.sin(x * .9 + 1)
                k = mix(FALL, .55 + .5 * white - .55 * blue + streak + (y - 60) / 260)
            elif c == BLUE or (c == BLACK and BLUE in pair):
                left, up = s.edge(x, y, BLUE, -1, 0), s.edge(x, y, BLUE, 0, -1)
                right = s.edge(x, y, BLUE, 1, 0)
                if c == BLACK and not s.lone(x, y):
                    k = HILL[0]
                else:
                    t = .62 - .75 * d - (y - 60) / 200
                    t += .3 if up <= 2 else .15 if left <= 2 else 0
                    t -= .15 if right <= 2 else 0
                    k = mix(HILL[1:], t)
            elif c == BLACK:
                k = ROCK[0] if d > .5 or y > 120 else ROCK[1]
            else:
                t = .9 - 1.1 * s.dark(x, y, 3) - (y - 64) / 260
                if s.seen(x - 1, y - 1) == BLACK:
                    t += .12
                if s.seen(x + 1, y + 1) == BLACK:
                    t -= .15
                k = mix(ROCK[2:], t)
            s.out[y][x] = k
    strew(s.out, TUFTS, 138, MEADOW[1:], MEADOW[:-1])
    panel(s.out, (1, 0, 2), (1, 0, 1))
    s.save(1)


# ---- 2: the temple ----

NOON = [(0, 1, 5), (0, 2, 6), (1, 3, 7), (2, 4, 7), (3, 5, 7), (5, 6, 7)]
WOOD = [(0, 1, 0), (0, 2, 1), (0, 3, 1), (1, 4, 1), (2, 5, 1), (3, 6, 2)]
ROOF = [(2, 0, 0), (3, 0, 0), (4, 1, 0), (5, 1, 0), (6, 2, 1), (7, 3, 1)]
GILD = [(5, 3, 0), (6, 4, 0), (7, 5, 1), (7, 6, 2)]
SAND = [(4, 2, 1), (5, 3, 1), (5, 3, 2), (6, 4, 2), (6, 5, 3), (7, 5, 3), (7, 6, 4)]
STONE = [(3, 3, 3), (5, 5, 4), (6, 6, 5), (7, 7, 6)]
SLAB = [(3, 2, 2), (4, 3, 3), (5, 4, 3)]


def temple():
    s = Scene(1)
    # The ground behind the fence comes down to its rail.
    behind, todo = set(), [(x, 103) for x in range(256) if s.seen(x, 103) == YELLOW]
    while todo:
        x, y = todo.pop()
        if (x, y) not in behind and 0 <= x < 256 and 103 <= y < 120 and s.seen(x, y) == YELLOW:
            behind.add((x, y))
            todo += [(x + 1, y), (x - 1, y), (x, y + 1)]
    for y in range(PANEL, 192):
        for x in range(256):
            c, pair = s.seen(x, y), set(s.cell(x, y))
            d = s.dark(x, y)
            above, left = s.seen(x, y - 1), s.seen(x - 1, y)
            if c == BLUE:
                k = mix(NOON, (y - PANEL) / 26)
            elif c == GREEN or (c in (BLACK, RED) and GREEN in pair and s.part(x, y, GREEN, 1) > .5):
                up, side = s.edge(x, y, GREEN, 0, -1), s.edge(x, y, GREEN, -1, 0)
                t = .55 - (y - 44) / 90
                t += .35 if up <= 1 else .18 if up <= 3 or side <= 2 else 0
                # each dot is the shadow of a tree, with its light side beside it
                if c != GREEN:
                    t = .1
                elif s.seen(x + 1, y) == BLACK or s.seen(x, y + 1) == BLACK:
                    t += .2
                elif left == BLACK or above == BLACK:
                    t -= .15
                k = mix(WOOD, t)
            elif c == RED:
                if y < 72:                      # the great roof, in courses of tiles
                    row = (y - 48) % 4
                    k = mix(ROOF, .75 - .16 * row - (.12 if x % 4 == 0 else 0) + (.2 if above == BLUE or above == GREEN else 0))
                elif 120 <= y < 136:            # bricks
                    k = mix(ROOF[1:5], .8 - .25 * ((y - 120) % 4 == 3) - .2 * ((y - 120) % 4) / 3)
                else:
                    k = mix(ROOF[2:], .55 + (.25 if left != RED or above != RED else 0) - (.3 if s.seen(x + 1, y) == BLACK else 0))
            elif c == YELLOW:
                if y < 96 and 68 <= x < 188:
                    k = mix(GILD, .6 + (.3 if above != YELLOW else 0) - (.3 if s.seen(x, y + 1) == RED else 0))
                elif 104 <= y < 120 and (x, y) not in behind and not s.path(x, y):     # the fence
                    k = mix(STONE, .95 - .9 * d)
                elif s.path(x, y):
                    k = mix(SAND[3:], .3 + (y - 96) / 240 + (.15 if above == BLACK else 0))
                elif y < 120:
                    k = mix(SAND[1:4], (y - 72) / 34)
                else:
                    k = mix(SAND[1:], (y - 132) / 68)
            elif c == WHITE:                    # steps
                k = mix(STONE, 1 if above == BLACK else .6)
            else:
                k = BLACK3
                if s.path(x, y) and y > 92:
                    # the dark slabs have lines across, which become one shade
                    hatch = s.part(x, y, YELLOW, 2)
                    k = SLAB[0]
                    if .25 < hatch < .75 and d > .3:
                        k = SLAB[1]
                elif 104 <= y < 120:
                    k = (2, 1, 1)
                elif 120 <= y < 136:
                    k = (2, 0, 0) if (y - 120) % 4 != 3 else (1, 0, 0)
                elif 72 <= y < 90 and 116 <= x < 140:
                    k = (1, 0, 0)
                elif y < 72:
                    k = (2, 0, 0)
                elif y < 96:
                    k = (2, 0, 0)
                elif y >= 136:
                    k = (3, 2, 1)
            if c == YELLOW and s.path(x, y) and y > 92 and s.part(x, y, BLACK, 2) > .3 and not s.rim(x, y):
                k = SLAB[2]
            s.out[y][x] = k
    strew(s.out, STONES, 138, SAND[1:], SAND[:-1])
    panel(s.out, (0, 1, 2), (0, 0, 1))
    s.save(2)


def path(self, x, y):
    """Between the two long lines that go down to the front."""
    if y < 96:
        return False
    half = 15 + (y - 96) * .345
    return abs(x - 128) < half


def rim(self, x, y):
    """Beside a line that has no pattern on it."""
    row = [self.seen(x + i, y) == BLACK for i in range(-4, 5)]
    return sum(a != b for a, b in zip(row, row[1:])) < 3


Scene.path, Scene.rim = path, rim

if __name__ == '__main__':
    falls()
    temple()
