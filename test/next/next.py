#!/usr/bin/env python3
"""The game on the Next: its rules, its time and its pictures.

usage: next.py [--60] [NAME ...]     a NAME is a scenario of test/rules/rules.py

The release runs in the pinesy harness and logs its random numbers and its state. The rules,
compiled for this computer, get the same numbers and must have the same state. The mean time
of a pass is there beside the original's, from its log of the same scenario. Then some
pictures are compared with the art, pixel for pixel: see shots.py. YAK_HARNESS is the folder
of pinesy-harness.
"""
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.path.dirname(HERE), 'rules'), HERE]
import rules  # noqa: E402
import shots  # noqa: E402

OUT = rules.OUT
NAMES = ['level1', 'level2', 'level5', 'level6', 'level9', 'two']
COUNT = 500


def pass_frames(log, most=COUNT):
    """The mean fiftieths of a second of the passes with nothing but the fight in them."""
    last, times, n = None, [], 0
    for l in open(log):
        if l[0] == 'D':
            n += 1
            now = int(l.split()[1])
            if last and now - last < 1000000:
                times.append((now - last) / 70000)
            last = now
        elif l[0] in 'TLM':
            last = None
        if n > most:
            break
    return sum(times) / len(times)


def page_time(log):
    """The most seconds from the page before a fight to the scene of the fight. 2 of them are
    a rest of the original."""
    begins = [int(l.split()[1]) for l in open(log) if l[0] == 'P']
    return max([(b - a) / 3500000 for a, b in zip(begins[::2], begins[1::2])] or [0])


def run(name, sixty):
    keys, pokes, players, count = rules.SCENARIOS[name]
    log = os.path.join(OUT, f'next-{name}.log')
    keys, pokes = rules.text(keys), rules.text(pokes)
    count = min(count, COUNT)
    if os.path.exists(log):
        os.remove(log)
    looks = range(12, count, 23)
    env = dict(os.environ, YAK_KEYS=keys, YAK_POKES=pokes, YAK_LOG=log, YAK_PICTURES=str(count), YAK_PLAYERS=str(players),
               YAK_60='1' if sixty else '', YAK_SHOTS=' '.join(map(str, looks)))
    done = subprocess.run([os.path.join(HERE, 'look.sh'), 'next-' + name, '180', os.path.join(HERE, 'next.lua')], env=env, capture_output=True, text=True)
    folder = done.stdout.strip()
    if not os.path.exists(log):
        return False, 'no log: ' + done.stdout + done.stderr
    host = subprocess.run([os.path.join(OUT, 'host'), rules.TAPE, log, keys, pokes, str(players)], capture_output=True, text=True, timeout=30)
    ours = [l.split()[1] for l in host.stdout.splitlines() if l[0] == 'D']
    his = [l.split()[2] for l in open(log) if l[0] == 'D']
    for n, (a, b) in enumerate(zip(ours, his), 1):
        if a != b:
            bad = [f'{k} {b[2 * i:2 * i + 2]} not {a[2 * i:2 * i + 2]}' for i, k in enumerate(rules.NAMES) if a[2 * i:2 * i + 2] != b[2 * i:2 * i + 2]]
            return False, f'picture {n}: ' + ', '.join(bad[:8])
    good = len(his) == count and len(ours) >= count - 1
    wrong, looked = shots.compare(log, folder, any(a == rules.LEVEL for _, a, *_ in rules.SCENARIOS[name][1]))
    if not wrong:
        shutil.rmtree(os.path.join(folder, 'snap'), ignore_errors=True)
    text = f'{len(his)} pictures, a pass {pass_frames(log):.2f} fiftieths'
    original = os.path.join(OUT, name + '.log')
    if os.path.exists(original):
        text += f' (original {pass_frames(original):.2f})'
    pages = page_time(log)
    if pages > 2.5:
        good, text = False, text + f', SLOW: {pages:.1f} s for a page'
    text += f', {looked} looked at' + (', WRONG: ' + '; '.join(wrong[:4]) if wrong else '')
    return good and not wrong, text


def main():
    sixty = '--60' in sys.argv
    names = [a for a in sys.argv[1:] if a[0] != '-'] or NAMES
    if 'YAK_HARNESS' not in os.environ:
        sys.exit('YAK_HARNESS: the folder of pinesy-harness')
    rules.build()
    good = True
    with ThreadPoolExecutor(3) as pool:
        for name, (ok, text) in zip(names, pool.map(lambda n: run(n, sixty), names)):
            print(f'{name}: {"equal" if ok else "DIFFERENT"}: {text}', flush=True)
            good &= ok
    sys.exit(not good)


if __name__ == '__main__':
    main()
