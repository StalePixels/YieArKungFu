#!/usr/bin/env python3
"""The rules of src/rules beside the original, at every picture.

usage: rules.py [-k] [NAME ...]

Each scenario runs the original in MAME, with keys and changes of memory, and logs its
random numbers and its state. The rules, compiled for this computer, get the same numbers
and keys, and must have the same state. -k uses the logs that are there. YAK_ROMS is the
folder of MAME's ROM sets.
"""
import os
import random
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
TAPE = os.path.join(ROOT, 'original', 'Yie Ar Kung Fu.tzx')

# The keys of the original: up left, up right, down left, down right, up, left, right, down,
# the button. Each is a half row and a bit.
KEYS = [(4, 0), (4, 2), (1, 1), (1, 3), (4, 1), (2, 0), (2, 2), (1, 2), (2, 1)]
SPACE = (128, 0)
ENERGY_1, ENERGY_2, STAGE, LEVEL, LIVES, SCORE = 0xEDC3, 0xEDC4, 0xF300, 0xF301, 0xF303, 0xF306


def play(seed, end=1500, swaps=True):
    """Random moves, held for some passes, with a change of the button now and then."""
    r, keys, at = random.Random(seed), [], 3
    while at < end:
        n = r.choice((1, 2, 3, 5, 8))
        keys.append((at, at + n) + KEYS[r.randrange(8)])
        if r.random() < .6:
            keys.append((at, at + n) + KEYS[8])
        if swaps and r.random() < .15:
            keys.append((at, at + 1) + SPACE)
        at += n + r.choice((0, 0, 1, 3))
    return keys


def level(n, stage=None):
    """Starts at a level: the first fight is won at once, and the next is this one."""
    return [(2, ENERGY_2, 1), (2, LEVEL, n - 1), (2, STAGE, (stage or n) - 1)]


def alive(end, start=20):
    return [(p, ENERGY_1, 8) for p in range(start, end, 4)]


# keys, changes of memory, players, pictures
SCENARIOS = {f'level{n}': (play(n), (level(n) if n > 1 else []) + alive(1500, 60), 1, 1200) for n in range(1, 10)}
SCENARIOS |= {
    'first': (play(20), [], 1, 900),
    'idle': ([], [], 1, 900),
    'fast3': (play(21), level(3, 12) + alive(1500, 60), 1, 1200),
    'fast9': (play(22), level(9, 18), 1, 1200),
    'two': (play(23, 3000), [(5, LIVES, 2)], 2, 2500),
    # the wrap of the levels, and a life for 20000
    'score': (play(24), level(9, 9) + [(60, SCORE, 1), (60, SCORE + 1, 9)] + [(p, ENERGY_2, 1) for p in range(100, 1400, 90)], 1, 1200),
}

F, T, G = 0, 40, 230            # places in a line of the log: 0x792C, 0xED66, 0xF0CE


def theirs(line):
    """The original's state, in the order of host.c."""
    b = bytes.fromhex(''.join(line.split()[3:]))
    f, t, g = b[:20], b[20:20 + 0x5F], b[20 + 0x5F:]
    out = []
    for who in (0, 1):
        p = f[10 * who:]
        out += [p[0], p[1], p[4], p[5], p[3], t[0x10] >> (1 - who) & 1, t[0x1B + who], t[0x5D + who]]
    out += list(t[:5]) + [t[7], t[8], t[9], t[0x0F], t[0x10] >> 2 & 1, t[0x12], t[0x1D], t[0x57], g[4], g[5], g[6]]
    v = g[7:]                   # 0xF2FD
    out += [v[1], v[2] - 1]
    for n in (3, 14):
        out += list(v[n:n + 11])
    return out + [v[32], v[33]]


NAMES = [w + n for w in ('player ', 'enemy ') for n in ('x', 'y', 'frame', 'flags', 'old x', 'busy', 'timer', 'energy')]
NAMES += ['thing ' + n for n in ('x', 'y', 'left', 'blow', 'spin')]
NAMES += ['mind wait', 'mind walk', 'mind pace', 'held', 'far', 'kicks', 'distance', 'hit', 'hit x', 'hit y', 'fixed', 'players', 'turn']
NAMES += [f'{g} {n}' for g in (1, 2) for n in ('stage', 'level', 'plays', 'lives') + tuple(f'score {i}' for i in range(7))]
NAMES += ['next life 1', 'next life 2']
TUNES = {'7274': '0', '72ad': '1', '72e6': '2'}


def text(lines):
    return ';'.join(' '.join(map(str, l)) for l in lines)


def differs(mine, his):
    pairs = zip(NAMES, [mine[i:i + 2] for i in range(0, len(mine), 2)], his)
    return [f'{n} {a} not {b:02x}' for n, a, b in pairs if a != 'xx' and int(a, 16) != b]


def compare(log, done):
    ours = [l for l in done if l[0] in 'DNTX']
    his = open(log).read()
    # the original goes on with a new game after the menu, and the rules here do not
    his = [l for l in his[:his.find('\nM ', 20) + 1 or None].splitlines() if l[0] in 'DNT']
    pictures = 0
    for a, b in zip(ours, his):
        if a[0] == 'X':
            break
        if a[0] != b[0]:
            return False, f'after picture {pictures}: {a[:14]} and not {b[:14].strip()}'
        if a[0] == 'D':
            pictures += 1
            bad = differs(a[2:], theirs(b))
            if bad:
                return False, f'picture {pictures}: ' + ', '.join(bad[:8])
        elif a[2:] != (TUNES[b.split()[1]] if a[0] == 'T' else b.split()[1]):
            return False, f'after picture {pictures}: {a} and not {b.strip()}'
    whole = sum(l[0] == 'D' for l in his)
    return pictures and pictures >= whole - 1, f'{pictures} of {whole} pictures'


def run(name, keep):
    keys, pokes, players, count = SCENARIOS[name]
    log = os.path.join(OUT, name + '.log')
    keys, pokes = text(keys), text(pokes)
    if not keep:
        env = dict(os.environ, YAK_TIME='50', YAK_KEYS=keys, YAK_POKES=pokes, YAK_PLAYERS=str(players))
        subprocess.run([os.path.join(HERE, 'original.sh'), log, str(count)], env=env, stdout=subprocess.DEVNULL)
    done = subprocess.run([os.path.join(OUT, 'host'), TAPE, log, keys, pokes, str(players)], capture_output=True, text=True, timeout=30)
    if done.returncode:
        return False, 'host: ' + done.stderr[:900]
    return compare(log, done.stdout.splitlines())


def build():
    """The rules for this computer: build/test/host."""
    os.makedirs(OUT, exist_ok=True)
    src = os.path.join(ROOT, 'src')
    subprocess.run(['cc', '-O1', '-g', '-Wall', '-Wextra', '-fsanitize=address,undefined', '-I' + src, '-o', os.path.join(OUT, 'host'),
                    os.path.join(HERE, 'host.c')] + [os.path.join(src, 'rules', f) for f in sorted(os.listdir(src + '/rules')) if f.endswith('.c')], check=True)


def main():
    keep = '-k' in sys.argv
    names = [a for a in sys.argv[1:] if a != '-k'] or list(SCENARIOS)
    if not keep and 'YAK_ROMS' not in os.environ:
        sys.exit('YAK_ROMS: the folder that has the spectrum ROM set of MAME')
    build()
    good = True
    with ThreadPoolExecutor(4) as pool:
        for name, (ok, text) in zip(names, pool.map(lambda n: run(n, keep), names)):
            print(f'{name}: {"equal" if ok else "DIFFERENT"}: {text}', flush=True)
            good &= bool(ok)
    sys.exit(not good)


if __name__ == '__main__':
    main()
