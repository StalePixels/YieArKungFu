#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original file, with its place.

Code is found by following it from the start and from the tables of moves. The rest comes from
the tables that the code reads.
"""
import json
import os

import dis
from orig import BLOCK, MEM, ROOT, word
from shapes import COLOURS_1, COLOURS_2, FRAMES, MAP_2, SCENE_1, TILES_2, frame_address, record, unpack, unpack_1

items = []


def add(name, kind, address, length, **more):
    """An item that is in memory from `address` on."""
    items.append(dict(id=name, kind=kind, pieces=[{'file': 1, 'offset': BLOCK[0] + address - BLOCK[2], 'length': length}],
                      address=f'0x{address:04X}', **more))


def tape(name, offset, length, **more):
    items.append(dict(id=name, kind='tape', pieces=[{'file': 1, 'offset': offset, 'length': length}], **more))


def texts(name, table, count, used_by):
    a = table + 1
    for n in range(count):
        first = a
        while not MEM[a] & 128:
            a += 1
        a += 1
        add(f'{name}/{n:02}', 'text', first, a - first, used_by=used_by)


def names(table, count):
    """The names of the fighters, from the original's own table."""
    a, out = table + 1, ['']
    while len(out) <= count:
        out[-1] += chr(MEM[a] & 127).lower()
        if MEM[a] & 128:
            out.append('')
        a += 1
    return [n.strip() for n in out[:count]]


NAMES = names(0x6A40, 10)
MOVES = [0xEC0C, 0xECA4, 0xEAA4, 0xEADE, 0xEAF2, 0xEB3D, 0xEB6F, 0xEB8F, 0xEB88, 0xEB51, 0xF0D4, 0xF139, 0xF241, 0xF25D]
# routines that others put in a variable, and the noises, which are found by a sum
LATER = [0xE5DD, 0xE628, 0xE63A, 0xE64C, 0xE664, 0xEB1C, 0xEB2C, 0xEB5B, 0xEBD2, 0xEC1C, 0xEC55, 0xECE5, 0xF109, 0xF3C2, 0xF3CA, 0xF3D2]


def main():
    tape('tape/head', 0, 45, note='the TZX header and a text')
    tape('tape/loader-head', 45, 19)
    tape('tape/loader-block', 64, 5)
    tape('tape/loader', 69, 1564, note='BASIC and the code of Speedlock 1')
    tape('tape/tones', 1633, 294, note='two groups of tones and pulses, and the flag byte at 1915')
    tape('tape/checksum', 50055, 1)
    tape('tape/group-end', 50056, 1)

    add('loading/screen', 'screen', 0x4000, 6912)
    add('scene1/colours', 'packed', COLOURS_1, unpack(COLOURS_1, 768)[1] - COLOURS_1, size=768, used_by='0x7472')
    add('scene1/pixels', 'packed', SCENE_1, 0x800, size=6144, note='goes on at scene1/more: the start moves this part to 0x5D00', used_by='0x7461')
    add('scene1/more', 'packed', 0x6500, unpack_1()[1] - 0x6500)
    add('scene2/map', 'map', MAP_2, 19 * 32, used_by='0xB975')
    add('scene2/tiles', 'font', TILES_2, 128 * 8, width_bytes=1, height=8, count=128, used_by='0xB9B3')
    add('scene2/colours', 'packed', COLOURS_2, unpack(COLOURS_2, 768)[1] - COLOURS_2, size=768, used_by='0x747A')

    seen = {}
    for who, n in FRAMES:
        a = frame_address(who, n)
        high, wide, top = MEM[a:a + 3]
        assert a not in seen
        seen[a] = 1
        add(f'{NAMES[who]}/{n:02}', 'frame', a, 3 + 2 * high * wide, width_bytes=wide, height=high, top=top, masked='rows',
            used_by=f'the table at 0x{word(record(who)):04X}')
    for n, name in enumerate(('fan', 'star', 'star-turned', 'hit')):
        add(f'marks/{name}', 'bitmap', 0x7BE0 + 8 * n, 8, width_bytes=1, height=8, used_by='0xF19A' if n < 3 else '0xF000')
    add('panel/punch', 'bitmap', 0x7B90, 32, width_bytes=4, height=8, note='4 characters', used_by='0xED24')
    add('panel/kick', 'bitmap', 0x7BB0, 32, width_bytes=4, height=8, note='4 characters', used_by='0xED29')
    add('panel/bar', 'bitmap', 0x7BD0, 8, width_bytes=1, height=8, used_by='0x752F')
    add('panel/life', 'bitmap', 0x7BD8, 8, width_bytes=1, height=8, used_by='0x752F')

    add('records/oolong', 'record', 0x772E, 0x776A - 0x772E, used_by='a player, and level 9')
    for level in range(1, 9):
        a = record(level)
        end = record(level + 1) if level < 8 else 0x7814
        add(f'records/{NAMES[level]}', 'record', a, end - a, used_by='the table at 0xB8F8')
    add('records/levels', 'table', 0xB8F8, 36, width_bytes=4, count=9, used_by='0x74E2')
    for who in range(9):
        a, count = word(record(who)), sum(w == who for w, _ in FRAMES)
        end = word(record(who + 1)) if who < 8 else 0x792C
        add(f'frames/{NAMES[who]}', 'table', a, end - a, width_bytes=2, count=(end - a) // 2, used=count, used_by='0xE86C')
    for who in range(9):
        a = word(record(who) + 6)
        end = word(record(who + 1) + 6) if who < 8 else 0x7B90
        add(f'boxes/{NAMES[who]}', 'table', a, end - a, width_bytes=8, count=(end - a) // 8, used_by='0xEDD3')
    add('controls/sinclair', 'table', 0x7814, 44, used_by='0xE459')
    add('controls/kempston', 'table', 0x7840, 44, used_by='0xE459')
    add('controls/keys', 'table', 0x786C, 44, used_by='0xE459')
    add('rules/points', 'table', 0xAE6E, 32, width_bytes=2, count=16, used_by='0xF290')
    add('rules/jump', 'table', 0xEDC5, 14, used_by='0xEBD2')
    add('rules/fan', 'table', 0xF1FC, 37, used_by='0xF14A')
    texts('names', 0x6A40, 10, '0x75E3')
    texts('texts', 0xAD42, 24, '0xB8F0')
    add('names/mark', 'state', 0x6A40, 1)
    add('texts/mark', 'state', 0xAD42, 1)
    for name, a in (('start', 0x7274), ('won', 0x72AD), ('lost', 0x72E6)):
        add(f'tunes/{name}', 'tune', a, 1 + 4 * MEM[a], used_by='0xBA3C')

    add('state/lines', 'state', 0x765E, 0x772E - 0x765E, note='the address of each line of the screen, in pairs from the ground up. 0x7664 is a pointer too')
    add('state/best', 'state', 0x765D, 1, note='the best score, 7 digits. The rest is the start of state/lines')
    add('state/fighters', 'state', 0x792C, 20)
    add('state/buffers', 'state', 0x7C00, 0x400, note='two boxes of 8x64 bytes, and rubbish')
    add('state/rules', 'state', 0xED66, 0xEDC5 - 0xED66)
    add('state/hit', 'state', 0xF0CE, 6)
    add('state/fixed', 'state', 0xF138, 1)
    add('state/star', 'state', 0xF221, 32, note='the line of a star')
    add('state/games', 'state', 0xF2FD, 36)
    add('state/choice', 'state', 0xB8F6, 2)
    add('state/mirror', 'state', 0xB9E0, 1)

    code = dis.trace([0x6A80] + MOVES + LATER)[0]
    run = None
    for a in sorted(code):
        if run and a == run[1]:
            run[1] += code[a][0]
        else:
            if run:
                add(f'code/{run[0]:04x}', 'code', run[0], run[1] - run[0])
            run = [a, a + code[a][0]]
    add(f'code/{run[0]:04x}', 'code', run[0], run[1] - run[0])
    items.sort(key=lambda i: i['pieces'][0]['offset'])
    with open(os.path.join(ROOT, 'tools', 'map', 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


if __name__ == '__main__':
    main()
