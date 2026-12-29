#!/usr/bin/env python3
"""Memory as the original game has it after loading, read from the tape in original/.

MEM is 64K. SRC has the file offset of each byte, or -1 for a byte that the file does
not have.
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
TAPE = open(os.path.join(ROOT, 'original', 'Yie Ar Kung Fu.tzx'), 'rb').read()

# file offset, length, address
BLOCK = (1927, 48128, 0x4000)

MEM = bytearray(65536)
SRC = [-1] * 65536
MEM[BLOCK[2]:BLOCK[2] + BLOCK[1]] = TAPE[BLOCK[0]:BLOCK[0] + BLOCK[1]]
SRC[BLOCK[2]:BLOCK[2] + BLOCK[1]] = range(BLOCK[0], BLOCK[0] + BLOCK[1])


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def png(path, rows, scale=1):
    """Writes rows of (r, g, b) pixels."""
    raw = b''
    for row in rows:
        raw += (b'\0' + b''.join(bytes(p) * scale for p in row)) * scale

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    head = struct.pack('>IIBBBBB', len(rows[0]) * scale, len(rows) * scale, 8, 2, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def colour(attr, ink):
    c = attr & 7 if ink else attr >> 3 & 7
    level = 255 if attr & 64 else 205
    return tuple(level if c & bit else 0 for bit in (2, 4, 1))


def screen_rows(screen):
    return [[colour(screen[6144 + (y >> 3) * 32 + (x >> 3)],
                    screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1)
             for x in range(256)] for y in range(192)]
