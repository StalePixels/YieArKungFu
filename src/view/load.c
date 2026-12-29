/* What the game makes from the original's bytes and its own masks, once, at the start: the
 * scenes and the tiles of the sprites. tools/pack_game.py makes the same plain forms.
 *
 * The original's memory is read through MMU2 and MMU3. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "file/file.h"
#include "game/game.h"

#define SCENE_1    0xF400       /* packed. It goes on at 0x6500: the original moves its start */
#define SCENE_1_ON 0x6500
#define SCENE_1_CUT 0xFC00      /* where the start ends */
#define MAP_2      0x6B00       /* 19 rows of 32 tiles. Bit 7: mirrored */
#define TILES_2    0x6D60
#define TOP_2      5            /* the first row of characters */
#define RECORDS    0xB8F4       /* 4 bytes for each level: the address of his record first */
#define PLAYER     0x772E
#define MARKS      0x7BE0       /* 8 bytes for each of the 4 marks */

/* A frame with one bit for each pixel. Tiles can start before it and end after it. */
#define INK_ROW    12
#define INK_LEFT   2            /* bytes before its left side */
#define INK_ROWS   64

static uint8_t ink[INK_ROW * INK_ROWS];
static const uint8_t pairs[4] = { 0x00, 0x0F, 0xF0, 0xFF };

/* The original's address `a`: its two pages in MMU2 and MMU3, so 8K from there on can be read. */
static const uint8_t *at(uint16_t a)
{
    a -= 0x6000;
    ZXN_WRITE_MMU2(PAGE_GAME + (uint8_t)(a >> 13));
    ZXN_WRITE_MMU3(PAGE_GAME + 1 + (uint8_t)(a >> 13));
    return SP_PTR(WINDOW2 + (a & 0x1FFF));
}

static uint16_t word(uint16_t a)
{
    const uint8_t *p = at(a);

    return p[0] | (uint16_t)p[1] << 8;
}

/* Reads from data/game.bin to a page. */
static uint8_t own_read(uint32_t from, uint8_t page, uint16_t size)
{
    if (sp_nex_data_seek(from - GAME_SIZE))
        return 0;
    ZXN_WRITE_MMU3(page);
    return sp_nex_data_read(SP_PTR(WINDOW3), size) == size;
}

/* ---- The scenes. Each goes to PAGE_PLAIN in MMU7, 32 bytes to a line ---- */

/* Runs: n with bit 7 repeats the next byte n - 127 times, without it n + 1 bytes follow. The
 * bytes are in the order of the Spectrum's screen. */
static void plain_1(void)
{
    static uint16_t from;
    uint16_t to = 0;
    uint8_t n, again, b, y;

    from = SCENE_1;
    while (to < 6144) {
        n = *at(from++);
        if (from == SCENE_1_CUT)
            from = SCENE_1_ON;
        again = n & 0x80;
        n = (n & 0x7F) + 1;
        b = *at(from);
        for (; n; --n) {
            if (!again)
                b = *at(from);
            if (!again || n == 1) {
                ++from;
                if (from == SCENE_1_CUT)
                    from = SCENE_1_ON;
            }
            if (to < 6144) {
                y = (uint8_t)(to >> 5 & 0xC0) | (uint8_t)(to >> 8 & 7) | (uint8_t)(to >> 2 & 0x38);
                *SP_PTR(WINDOW7 + ((uint16_t)y << 5 | (to & 31))) = b;
            }
            ++to;
        }
    }
}

static uint8_t mirrored(uint8_t b)
{
    b = b << 4 | b >> 4;
    b = (b & 0x33) << 2 | (b >> 2 & 0x33);
    return (b & 0x55) << 1 | (b >> 1 & 0x55);
}

static void plain_2(void)
{
    const uint8_t *map = at(MAP_2), *from;
    uint8_t row, column, k, tile;
    uint8_t *to = SP_PTR(WINDOW7 + TOP_2 * 256), *cell;

    for (row = 0; row != 24 - TOP_2; ++row) {
        for (column = 0; column != 32; ++column) {
            tile = *map++;
            from = map + (TILES_2 - MAP_2) - (row * 32U + column + 1) + (uint16_t)(tile & 0x7F) * 8;
            cell = to + column;
            for (k = 8; k; --k) {
                *cell = tile & 0x80 ? mirrored(*from) : *from;
                cell += 32;
                ++from;
            }
        }
        to += 256;
    }
}

/* The mask of 8K of a scene is in the page: puts the original's ink under it. */
static void scene_mask(uint8_t page, const uint8_t *plain)
{
    uint8_t *p = SP_PTR(WINDOW3);
    uint16_t n;
    uint8_t bits, k;

    ZXN_WRITE_MMU3(page);
    for (n = 1024; n; --n) {
        bits = *plain++;
        if (!bits) {
            p += 8;
            continue;
        }
        for (k = 8; k; --k) {
            if (bits & 0x80)
                *p = ~*p;
            bits <<= 1;
            ++p;
        }
    }
}

/* ---- The sprites ---- */

/* The ink of a frame: high, wide and top, then rows with a mask before the pixels. */
static void frame_plain(uint16_t address)
{
    const uint8_t *p = at(address);
    uint8_t high = p[0], wide = p[1];
    uint8_t *to = ink + (uint16_t)p[2] * INK_ROW + INK_LEFT;

    memset(ink, 0, sizeof(ink));
    p += 3;
    for (; high; --high) {
        p += wide;
        memcpy(to, p, wide);
        p += wide;
        to += INK_ROW;
    }
}

/* The mask of a tile is at p: puts the ink under it. */
static void tile_mask(uint8_t *p, int8_t x, int8_t y)
{
    const uint8_t *from;
    uint8_t row, k, shift = x & 7;
    uint16_t bits;

    from = ink + (int16_t)y * INK_ROW + (uint8_t)((uint8_t)(x + 8 * INK_LEFT) >> 3);
    for (row = 16; row; --row) {
        if (y >= 0 && y < INK_ROWS) {
            bits = (uint16_t)from[0] << 8 | from[1];
            if (shift)
                bits = bits << shift | from[2] >> (8 - shift);
            for (k = 8; k; --k) {
                *p++ ^= pairs[(uint8_t)(bits >> 14)];
                bits <<= 2;
            }
        } else
            p += 8;
        from += INK_ROW;
        ++y;
    }
}

static void tiles_make(uint16_t tile, uint8_t count, const int8_t *place)
{
    for (; count; --count) {
        ZXN_WRITE_MMU3(PAGE_TILES + (uint8_t)(tile >> 6));
        tile_mask(SP_PTR(WINDOW3 + (uint16_t)((uint8_t)tile & 63) * TILE_SIZE), place[0], place[1]);
        place += 2;
        ++tile;
    }
}

static void frame_make(uint8_t n)
{
    static frame_t f;
    uint16_t tables = PLAYER;
    uint8_t frame = n, level;

    if (n == FRAME_STAR) {
        tables = word(RECORDS + 4 * 2);
        frame = 7;
    } else if (n >= PLAYER_FRAMES) {
        level = (n - PLAYER_FRAMES) / LEVEL_FRAMES + 1;
        frame = (n - PLAYER_FRAMES) % LEVEL_FRAMES;
        tables = word(RECORDS + 4 * level);
    }
    frame_plain(word(word(tables) + 2 * frame));
    ZXN_WRITE_MMU3(PAGE_DATA);
    f = *(const frame_t *)SP_PTR(WINDOW3 + DATA_FRAMES + (uint16_t)n * FRAME_SIZE);
    tiles_make(f.first, f.count, f.at);
}

/* A mark has the 8x8 pixels of the original in the middle of its tile. */
static void mark_make(uint8_t n)
{
    static const int8_t place[2] = { -4, -4 };
    const uint8_t *p = at(MARKS) + 8 * n;
    uint8_t row;

    memset(ink, 0, sizeof(ink));
    for (row = 0; row != 8; ++row)
        ink[row * INK_ROW + INK_LEFT] = p[row];
    tiles_make(n, 1, place);
}

void *load_all(void)
{
    uint8_t old3 = ZXN_READ_MMU3(), old7 = ZXN_READ_MMU7(), n, k, ok = 1;
    uint32_t from = 0;
    uint16_t size;

    if (load_group(GROUP_GAME) != SPO_OK)
        return (void *)1;
    /* All reads first: a file call needs the system variables in MMU2. */
    for (n = 0; n != 12; ++n) {
        ok &= own_read(from, PAGE_SCENES + n, 8192);
        from += 8192;
    }
    for (n = 0; n != (TILE_COUNT + 63) / 64; ++n) {
        size = n == TILE_COUNT / 64 ? TILE_COUNT % 64 * TILE_SIZE : 8192;
        ok &= own_read(from, PAGE_TILES + n, size);
        from += size;
    }
    ok &= own_read(from, PAGE_DATA, DATA_SIZE);
    if (ok) {
        ZXN_WRITE_MMU7(PAGE_PLAIN);
        for (n = 0; n != 2; ++n) {
            memset(SP_PTR(WINDOW7), 0, 6144);
            if (n)
                plain_2();
            else
                plain_1();
            for (k = 0; k != 6; ++k)
                scene_mask(PAGE_SCENES + 6 * n + k, SP_PTR(WINDOW7) + (uint16_t)k * 1024);
        }
        for (n = 0; n != MARK_TILES; ++n)
            mark_make(n);
        for (n = 0; n != FRAME_COUNT; ++n)
            frame_make(n);
    }
    ZXN_WRITE_MMU2(10);
    ZXN_WRITE_MMU3(old3);
    ZXN_WRITE_MMU7(old7);
    return (void *)(uint16_t)!ok;
}
