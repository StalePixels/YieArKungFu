"""Compares snapshots of the Next with the art and the state that the log has for them."""
import glob
import os
import sys
import zipfile

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(ROOT, 'tools', 'art'), os.path.join(ROOT, 'tools', 'map'), os.path.join(ROOT, 'test', 'rules')]
import fighters  # noqa: E402
import rules  # noqa: E402
import scenes  # noqa: E402
from orig import MEM  # noqa: E402

LEFT = 96                       # of the 256x192 area in a snapshot, which has 2 pixels for each across
TOPS = 48, 24                   # its top at 50 Hz and at 60 Hz
PANEL = 40                      # the panel is above this line. Only the score and the button of it are compared
art = {}


def picture(name):
    if name not in art:
        image = Image.open(os.path.join(ROOT, 'art', name + '.png'))
        image.load()            # before another thread can see it
        art[name] = image
    return art[name]


def letters(out, x, y, rows, colour):
    """Pictures of 8 rows of bits, one beside the other, with the shadow under each row."""
    for n, bits in enumerate(rows):
        for r in range(8):
            above = bits[r - 1] >> 1 if r else 0
            for k in range(8):
                if bits[r] >> (7 - k) & 1:
                    out[y + r][x + 8 * n + k] = scenes.COMMON[colour(r)]
                elif above >> (7 - k) & 1:
                    out[y + r][x + 8 * n + k] = scenes.COMMON[1]


def panel(out, s):
    """The score of player 1 at line 8, and the button at line 16, as src/view/view.c has them."""
    rom = art.get('rom') or zipfile.ZipFile(os.path.join(os.environ['YAK_ROMS'], 'spectrum.zip')).read('spectrum.rom')
    art['rom'] = rom
    digits = [0x30 + s[f'1 score {i}'] for i in range(7)]
    letters(out, 8, 8, [rom[0x3C00 + 8 * c:0x3C08 + 8 * c] for c in digits], lambda r: 2 + r)
    a = 0x7BB0 if s['kicks'] else 0x7B90
    letters(out, 112, 16, [MEM[a + 8 * i:a + 8 * i + 8] for i in range(4)], lambda r: 22 + (r >> 1))


BOXES = [(8, 8, 64, 16), (112, 16, 144, 24), (0, PANEL, 256, 192)]


def want(s, slide):
    """The colours of the screen, as levels from 0 to 7. `slide` has the way that
    each fighter still has to go."""
    level = s['2 level' if s['turn'] else '1 level']
    image = picture(f'scenes/{2 if level > 4 else 1}')
    data, palette = image.tobytes(), image.getpalette() + [0] * 768
    out = [[tuple(round(v * 7 / 255) for v in palette[3 * i:3 * i + 3]) for i in data[256 * y:256 * y + 256]] for y in range(192)]
    panel(out, s)
    top = 1 if s['enemy flags'] & 128 and not s['player flags'] & 128 else 0
    for who in (1 - top, top):
        name = ('player ', 'enemy ')[who]
        own = level if who and level < 9 else 0
        rows = picture(f"fighters/{own}-{s[name + 'frame']:02}").tobytes()
        colours = fighters.PALETTES[level if who else 0]
        x0, y0 = s[name + 'x'] - slide[who][0], 128 + 0x3F - s[name + 'y'] - slide[who][1]
        for y in range(fighters.H):
            for x in range(fighters.W):
                v = rows[fighters.W * y + x]
                if v != fighters.CLEAR:
                    a, b = x0 + (47 - x if s[name + 'flags'] & 1 else x), y0 + y
                    if 0 <= a < 256 and 0 <= b < 192:
                        out[b][a] = colours[v]
    return out


def compare(log, folder, level_later):
    """The pictures that differ. Pictures with a thing in the air or a hit are left out. With
    level_later, the scenario has changed the level in the first fight, which goes on with the
    pictures of its own level, so that fight is left out too."""
    files = [f for f in sorted(glob.glob(os.path.join(folder, 'snap', '**', '*.png'), recursive=True)) if os.path.basename(f)[0] != 's']
    states, shown, n = {}, [], 0
    for l in open(log):
        if l[0] == 'D':
            n += 1
            h = l.split()[2]
            states[n] = {k: 0 if h[2 * i:2 * i + 2] == 'xx' else int(h[2 * i:2 * i + 2], 16) for i, k in enumerate(rules.NAMES)}
        elif l.startswith('SHOT'):
            shown.append([int(v) for v in l.split()[1:]])
    if len(files) < len(shown):
        return [f'{len(files)} snapshots of {len(shown)}'], 0
    wrong, top, looked = [], None, 0
    for path, (number, *slide) in zip(files, shown):
        s = states[number]
        if level_later and s['1 stage'] == states[3]['1 stage']:
            continue
        if s['thing spin'] or s['hit'] or not s['player energy'] or not s['enemy energy']:
            continue
        # the button changes as soon as the rules read it, before the next picture
        if s['kicks'] != states.get(number + 1, s)['kicks']:
            continue
        looked += 1
        image = Image.open(path).convert('RGB').load()
        slide = [[v - 256 if v > 127 else v for v in slide[i:i + 2]] for i in (0, 2)]
        rows = want(s, slide)

        def differ(top):
            return [(x, y) for x0, y0, x1, y1 in BOXES for y in range(y0, y1) for x in range(x0, x1)
                    if tuple(round(v * 7 / 255) for v in image[LEFT + 2 * x, top + y]) != rows[y][x]]
        if top is None:
            top = min(TOPS, key=lambda t: len(differ(t)))
        bad = differ(top)
        if bad:
            wrong.append(f'picture {number}, {os.path.basename(path)}: {len(bad)} pixels, the first at {bad[0]}')
    return wrong, looked
