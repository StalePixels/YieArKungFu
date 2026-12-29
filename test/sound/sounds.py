#!/usr/bin/env python3
"""The tunes and the noises of the game beside the original's.

The original runs in MAME's 48K Spectrum and the game in its Next, both with every write to
the speaker in the log. A tune must have the same number of waves, and each half of a wave
the same time within 2%. A noise goes to the DACs here, so its samples are compared with
the mean of the original's speaker over the time of each. Half a wave across a rest is left out. Needs YAK_ROMS and YAK_HARNESS.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), 'rules')]
import rules  # noqa: E402

# Fights that are won after a hit or two, then fights that are lost.
KEYS = rules.play(20)
POKES = [(p, a, v) for p in range(2, 200, 3) for a, v in ((rules.ENERGY_2, 1), (rules.ENERGY_1, 8))]
POKES += [(p, rules.ENERGY_1, 1) for p in range(200, 480, 4)]
PICTURES = 480
SAMPLE = 224
LOW, HIGH = 0x50, 0xB0


def original():
    log = os.path.join(rules.OUT, 'sound.log')
    env = dict(os.environ, YAK_TIME='50', YAK_KEYS=rules.text(KEYS), YAK_POKES=rules.text(POKES), YAK_SPEAKER='1')
    subprocess.run([os.path.join(os.path.dirname(HERE), 'rules', 'original.sh'), log, str(PICTURES)], env=env, stdout=subprocess.DEVNULL)
    return log


def ours():
    log = os.path.join(rules.OUT, 'next-sound.log')
    env = dict(os.environ, YAK_KEYS=rules.text(KEYS), YAK_POKES=rules.text(POKES), YAK_SPEAKER='1', YAK_PICTURES=str(PICTURES), YAK_LOG=log)
    next_ = os.path.join(os.path.dirname(HERE), 'next')
    subprocess.run([os.path.join(next_, 'look.sh'), 'next-sound', '180', os.path.join(next_, 'next.lua')], env=env, stdout=subprocess.DEVNULL)
    return log


def groups(log, letter, bit, rest):
    """Runs of writes with no more than `rest` T-states between them: lists of (time, level)."""
    out, last = [], None
    for l in open(log):
        if l[0] == letter:
            _, t, v = l.split()
            t, v = int(t), int(v) & bit
            if last is None or t - last > rest:
                out.append([])
            if not out[-1] or out[-1][-1][1] != v or letter == 'S':
                out[-1].append((t, v))
            last = t
    return out


def main():
    with ThreadPoolExecutor(2) as pool:
        a, b = pool.submit(original), pool.submit(ours)
        a, b = a.result(), b.result()
    good = True
    # a tune is a run of many waves
    # The fights can end in different ways, so a tune is known by its number of waves.
    tunes = [{len(g) // 100: g for g in groups(log, 'O', 16, 90000) if len(g) > 1000} for log in (a, b)]
    for n in sorted(set(tunes[0]) | set(tunes[1])):
        if n not in tunes[0] or n not in tunes[1]:
            print(f'a tune of about {n}00 half waves: only one of the two has it')
            good = False
            continue
        x, y = tunes[0][n], tunes[1][n]
        p, q = ([v[1][0] - v[0][0] for v in zip(g, g[1:]) if v[1][0] - v[0][0] < 8000] for g in (x, y))
        same = abs(len(p) - len(q)) <= 8
        # the silences between the calls are not so exact
        p, q = (sorted(v for v in w if v > 1000) for w in (p, q))
        off = max(abs(i - j) / i for i, j in zip(p, q))
        long = [(g[-1][0] - g[0][0]) / 3500000 for g in (x, y)]
        ok = same and off < .02 and abs(long[0] - long[1]) < .02 * long[0]
        good &= ok
        print(f'tune: {"equal" if ok else "DIFFERENT"}: {len(p)} halves, {len(q)} here; {long[0]:.2f} s, {long[1]:.2f} s here; half a wave at most {100 * off:.2f}% off')
    good &= len(tunes[0]) == 3
    # the noises, each by its first samples
    samples = {len(g): g for g in groups(b, 'S', 255, 2000)}
    noises, now = {}, None
    for l in open(a):
        if l[0] == 'N':
            now = noises.setdefault(int(l.split()[1]), []) if int(l.split()[1]) not in noises else None
        elif l[0] == 'O' and now is not None:
            now.append((int(l.split()[1]), int(l.split()[2]) & 16))
        elif l[0] not in 'Od':
            now = None
    for n, writes in sorted(noises.items()):
        writes = writes[:{1: 100, 2: 200, 3: 100}[n]]
        # each byte has its own time, and the interrupts of the original are left out
        first, step = {1: (1, 2), 2: (1, 1), 3: (255, -2)}[n]
        edges, at = [], 0
        for k, (_, v) in enumerate(writes):
            edges.append((at, v))
            at += 72 + 16 * (first + k * step)
        edges.append((at, 0))
        length = (edges[-1][0] - edges[0][0]) // SAMPLE
        want, i = [], 0
        for k in range(length):
            start, end, on = edges[0][0] + k * SAMPLE, edges[0][0] + (k + 1) * SAMPLE, 0
            for (t, v), (u, _) in zip(edges, edges[1:]):
                if v:
                    on += max(0, min(end, u) - max(start, t))
            want.append(LOW + on * (HIGH - LOW) / SAMPLE)
        near = [g for size, g in samples.items() if abs(size - length) < 4]
        if not near:
            print(f'noise {n}: MISSING: {length} samples, here {sorted(samples)}')
            good = False
            continue
        got = [v for _, v in near[0]]
        off = sum(abs(p - q) for p, q in zip(want, got)) / length
        rate = (near[0][-1][0] - near[0][0][0]) / (len(got) - 1)
        ok = off < 8 and abs(rate - SAMPLE) < 2
        good &= ok
        print(f'noise {n}: {"equal" if ok else "DIFFERENT"}: {len(got)} samples of {rate:.1f} T-states, {off:.1f} of {HIGH - LOW} off on average')
    sys.exit(not good)


if __name__ == '__main__':
    main()
