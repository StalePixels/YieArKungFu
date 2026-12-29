#!/usr/bin/env python3
"""Fits the time of a pass of the original to the logs of rules.py. It needs numpy.

The work of a pass goes from the interrupt that its picture waited for to the moment when
the next picture is ready. src/game/fighters.c has the numbers in pass_time.
"""
import glob
import os
import sys

import numpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(os.path.dirname(HERE)), 'tools', 'map')]
import rules  # noqa: E402
from orig import MEM, word  # noqa: E402

FRAME = 69888


def rows(who, level, frame):
    record = word(0xB8F4 + 4 * level) if who else 0x772E
    a = word(word(record) + 2 * frame)
    return MEM[a], MEM[a + 1]


def main():
    X, y = [], []
    for path in glob.glob(os.path.join(rules.OUT, '*.log')):
        if os.path.basename(path)[:-4] not in rules.SCENARIOS:
            continue
        clean, last = False, None
        for l in open(path):
            if l[0] == 'D':
                s = rules.theirs(l)
                work = int(l.split()[2])
                named = dict(zip(rules.NAMES, s))
                if clean and not last['hit']:
                    line = [1]
                    for who, name in ((0, 'player '), (1, 'enemy ')):
                        h, w = rows(who, named['1 level'] if not named['turn'] else named['2 level'], named[name + 'frame'])
                        left, shift = named[name + 'flags'] & 1, named[name + 'x'] & 7 != 0
                        line += [h, h * (w - 5), h * left, h * shift, left]
                    line += [last['thing spin'] != 0]
                    apart = abs((named['player x'] >> 3) - (named['enemy x'] >> 3))
                    both = 64 - abs(named['player y'] - named['enemy y']) if apart < 8 else 0
                    line += [both, both * (8 - apart)]
                    line += [last['enemy busy'] == 0 and last['mind wait'] == 1]
                    X.append(line)
                    y.append(work)
                clean, last = True, named
            elif l[0] in 'NTLM':
                clean = False
    X, y = numpy.array(X, float), numpy.array(y, float)
    numpy.seterr(all='ignore')      # Accelerate warns about nothing
    k, *_ = numpy.linalg.lstsq(X, y, rcond=None)
    off = y - X @ k
    names = ['pass'] + [w + n for w in ('player ', 'enemy ') for n in ('rows', 'rows of a wide one', 'rows, left', 'rows, shifted', 'left')] + ['thing', 'rows of both', 'bytes of both', 'a decision']
    for n, v in zip(names, k):
        print(f'{n:28} {v:10.1f}')
    same = numpy.floor(y / FRAME) == numpy.floor(X @ k / FRAME)
    print(f'{len(y)} passes, mean {y.mean() / 3500:.1f} ms, error {off.std():.0f} T-states, {100 * same.mean():.1f}% have the same number of frames')


if __name__ == '__main__':
    main()
