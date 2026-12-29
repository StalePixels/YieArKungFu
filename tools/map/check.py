#!/usr/bin/env python3
"""Decodes every item of tools/map/map.json from the player's file to build/map/.

It stops when an item is outside the file or over another one, when a pointer leads to
something that is not an item, or when a packed stream does not end where its item ends. Then
it names every range of the file that is in no item.
"""
import json
import os
import sys

from orig import BLOCK, MEM, OUT, ROOT, TAPE, png, screen_rows, word
from shapes import CLEAR, FRAMES, INK, frame, record, scene, unpack, unpack_1

# What is in no item, by its address, and what it is.
KNOWN = {
    0x5B00: 'variables of the ROM and a BASIC program of the machine that the tape was made on; the start writes over a part',
    0x6A3D: 'zeros', 0x6A7D: 'zeros', 0x6AC1: 'zeros, for the stack', 0x7213: 'the end of an older packed scene, which nothing reads',
    0x731B: 'zero', 0xAE6A: 'nothing reads it', 0xAE8E: 'zero', 0xB91C: 'nothing reads it', 0xBA29: 'nothing reads it', 0xBA7D: 'nothing reads it', 0xF3EC: 'zeros',
}


def fail(text):
    sys.exit('check.py: ' + text)


def grey(bits):
    return [[(255, 255, 255) if b else (0, 0, 0) for b in row] for row in bits]


def image(name, rows, scale=3):
    png(os.path.join(OUT, name + '.png'), rows, scale)


def main():
    items = json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))
    at = 0
    gaps, places = [], {}
    for i in items:
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(TAPE):
                fail(f"{i['id']} is outside the file")
            if p['offset'] < at:
                fail(f"{i['id']} is over the item before it")
            if p['offset'] > at:
                gaps.append((at, p['offset']))
            at = p['offset'] + p['length']
            if 'address' in i:
                a = int(i['address'], 16)
                if a - BLOCK[2] + BLOCK[0] != p['offset']:
                    fail(f"{i['id']}: its place and its address do not agree")
                places[a] = i
    if at < len(TAPE):
        gaps.append((at, len(TAPE)))

    def leads(a, kind, what):
        if a not in places or places[a]['kind'] != kind:
            fail(f'{what} leads to 0x{a:04X}, which is no {kind}')
        return places[a]

    texts = []
    for i in items:
        kind, a = i['kind'], int(i.get('address', '0'), 16)
        size = i['pieces'][0]['length']
        if kind == 'packed' and i['id'] != 'scene1/more':
            end = unpack_1()[1] if i['id'] == 'scene1/pixels' else unpack(a, i['size'])[1]
            last = next(k for k in items if k['id'] == 'scene1/more') if i['id'] == 'scene1/pixels' else i
            if end != int(last['address'], 16) + last['pieces'][0]['length']:
                fail(f"{i['id']} ends at 0x{end:04X}")
        elif kind == 'text':
            texts.append(i['id'] + ' ' + ' '.join(chr(c & 127) if 32 <= c & 127 else f'<{c & 127}>' for c in MEM[a:a + size]))
        elif kind == 'bitmap':
            wide, high = i['width_bytes'], i['height']
            image(i['id'], grey([[MEM[a + c * 8 + y] >> (7 - x) & 1 for c in range(wide) for x in range(8)] for y in range(high)]), 8)
        elif kind == 'tune':
            leads(a + size, 'tune', i['id']) if i['id'] != 'tunes/lost' else None
            texts.append(i['id'] + ' ' + ' '.join(f'{word(a + 1 + 4 * n)}/{MEM[a + 3 + 4 * n]}x{MEM[a + 4 + 4 * n]}' for n in range(MEM[a])))
        elif kind == 'record':
            leads(word(a), 'table', i['id'])
            leads(word(a + 6), 'table', i['id'])
    image('loading/screen', screen_rows(MEM[0x4000:0x5B00]))
    for n in range(2):
        bits, colours = scene(n)
        screen = bytearray(6144)
        for y in range(192):
            for x in range(256):
                screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] |= bits[y][x] << (7 - (x & 7))
        image(f'scene{n + 1}', screen_rows(bytes(screen) + colours))
    for who, n in FRAMES:
        a = word(word(record(who)) + 2 * n)
        leads(a, 'frame', f'frame {who}-{n}')
        image(f'frames/{who}-{n:02}', [[{CLEAR: (120, 150, 170), INK: (0, 0, 0)}.get(v, (240, 230, 210)) for v in row] for row in frame(who, n)], 4)
    if sum(i['kind'] == 'frame' for i in items) != len(FRAMES):
        fail('a frame that no table has')
    for level in range(1, 10):
        leads(word(0xB8F4 + 4 * level), 'record', f'level {level}')
    with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
        f.write('\n'.join(texts) + '\n')
    print(len(items), 'items decoded')
    for start, end in gaps:
        a = start - BLOCK[0] + BLOCK[2]
        if a not in KNOWN:
            fail(f'{start} to {end}: nobody knows what this is')
        print(f'{start:6} {end - start:5} bytes at 0x{a:04X}: {KNOWN[a]}')


if __name__ == '__main__':
    main()
