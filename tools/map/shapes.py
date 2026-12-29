"""The packed pictures of the original in plain form: frames, scenes, the panel's marks."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from orig import MEM, word  # noqa: E402

CLEAR, LIGHT, INK = 0, 1, 2
W, H = 48, 64

PLAYER, LEVELS = 0x772E, 0xB8F4
SCENE_1, COLOURS_1 = 0xF400, 0x6993         # the start of the game moves the first to 0x5D00
MAP_2, TILES_2, COLOURS_2 = 0x6B00, 0x6D60, 0x7160
SCREEN_PART = 0x800                         # what is moved


def record(who):
    """The tables of a fighter: 0 is the player, 1 to 9 the opponent of that level."""
    return word(LEVELS + 4 * who) if who else PLAYER


# The frames that a move can show, for the player and for levels 1 to 8. Level 9 has the player's.
FRAMES = [(0, f) for f in range(22)] + [(w, f) for w in range(1, 9) for f in range(6)] + [(2, 7)]


def frame_address(who, n):
    return word(word(record(who)) + 2 * n)


def frame(who, n):
    """64 rows of 48 pixels: CLEAR, LIGHT or INK, and the rows of the picture and its bytes."""
    a = frame_address(who, n)
    high, wide, top = MEM[a:a + 3]
    a += 3
    out = [[CLEAR] * W for _ in range(H)]
    for y in range(top, top + high):
        and_, or_ = MEM[a:a + wide], MEM[a + wide:a + 2 * wide]
        a += 2 * wide
        for x in range(8 * wide):
            bit = 128 >> (x & 7)
            m, p = and_[x >> 3] & bit, or_[x >> 3] & bit
            if who in (0, 9):
                out[y][x] = INK if p else CLEAR if m else LIGHT
            else:
                out[y][x] = LIGHT if not m else INK if p else CLEAR
    return out


def ink(who, n):
    """The original's second plane alone: the form that the game's masks are made for."""
    a = frame_address(who, n)
    high, wide, top = MEM[a:a + 3]
    a += 3 + wide
    out = [[0] * W for _ in range(H)]
    for y in range(top, top + high):
        for x in range(8 * wide):
            out[y][x] = MEM[a + (x >> 3)] >> (7 - (x & 7)) & 1
        a += 2 * wide
    return out


def unpack(a, size):
    """Runs: n with bit 7 repeats the next byte n + 1 times, without it n + 1 bytes follow."""
    out = bytearray()
    while len(out) < size:
        n = MEM[a]
        if n & 128:
            out += bytes([MEM[a + 1]]) * (n - 127)
            a += 2
        else:
            out += MEM[a + 1:a + n + 2]
            a += n + 2
    return bytes(out[:size]), a


def unpack_1():
    """Scene 1 goes on after the part that is moved, so its end is read from 0x6500."""
    old = bytes(MEM[0x5D00:0x6500])
    MEM[0x5D00:0x6500] = MEM[SCENE_1:SCENE_1 + SCREEN_PART]
    out = unpack(0x5D00, 6144)
    MEM[0x5D00:0x6500] = old
    return out


def scene(n):
    """192 rows of 256 bits, and the 768 colours. The first 5 rows of characters are the panel's."""
    bits = [[0] * 256 for _ in range(192)]
    if n == 0:
        data = unpack_1()[0]
        for y in range(192):
            row = (y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2
            for x in range(256):
                bits[y][x] = data[row | x >> 3] >> (7 - (x & 7)) & 1
        return bits, unpack(COLOURS_1, 768)[0]
    for i in range(32 * 19):
        t = MEM[MAP_2 + i]
        for k in range(8):
            b = MEM[TILES_2 + 8 * (t & 127) + k]
            for x in range(8):
                bits[40 + (i >> 5) * 8 + k][(i & 31) * 8 + x] = b >> (x if t & 128 else 7 - x) & 1
    return bits, unpack(COLOURS_2, 768)[0]
