/* The scenes, the panel and the texts, on Layer 2. The scene stays, and what changes on it
 * gets its background from the scene's own pages. */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "layer2/layer2.h"
#include "palette/palette.h"
#include "game/game.h"
#include "rules/rules.h"

#define ROM_FONT   0x3C00       /* the characters of the 48K ROM, 8 bytes each, from code 0 */

/* Of the common colours: tools/art/scenes.py has them. */
#define C_BLACK    0
#define C_SHADOW   1
#define C_GOLD     13           /* 3, light to dark */
#define C_FULL     16           /* 4, by row */
#define C_EMPTY    20           /* 2 */
#define C_LIFE     22           /* 4 */
#define C_MARKED   28           /* 2 */

#define BAR_Y      33           /* the rows of characters 4: 6 lines in a frame of one */
#define BAR_WIDE   64
#define BAR_LEFT   56
#define BAR_RIGHT  136
#define LIFE_Y     16
#define LIVES_MOST 8

static uint8_t old3, old7, scene_now;

static void windows_open(void)
{
    old3 = ZXN_READ_MMU3();
    old7 = ZXN_READ_MMU7();
}

static void windows_close(void)
{
    ZXN_WRITE_MMU3(old3);
    ZXN_WRITE_MMU7(old7);
}

/* ---- Whole screens ---- */

/* One of the levels of a colour, RRRGGGBB, at half its light. */
static uint8_t dimmed(uint8_t c)
{
    return (c >> 1 & 0x60) | (c >> 1 & 0x0C) | (c >> 1 & 0x01);
}

static void scene_show(uint8_t dark)
{
    static uint8_t colours[2 * 32];
    const uint8_t *from;
    uint8_t n, k, first, left;

    scene_now = view_n;
    sp_l2_hide();
    ZXN_WRITE_MMU3(PAGE_DATA);
    from = SP_PTR(WINDOW3 + DATA_COLOURS) + (uint16_t)scene_now * (2 * SCENE_COUNT);
    if (dark) {
        first = SCENE_FIRST;
        for (left = SCENE_COUNT; left; left -= n) {
            n = left > 32 ? 32 : left;
            for (k = 0; k != 2 * n; k += 2) {
                colours[k] = dimmed(from[k]);
                colours[k + 1] = from[k] & 1;
            }
            sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_0, first, colours, n);
            from += 64;
            first += n;
        }
    } else
        sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_0, SCENE_FIRST, from, SCENE_COUNT);
    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU7(PAGE_SCENES + 6 * scene_now + n);
        ZXN_WRITE_MMU3(SPO_PAGE_L2 + n);
        sp_dma_copy(SP_PTR(WINDOW7), SP_PTR(WINDOW3), 8192);
    }
}

void *view_page(void)
{
    windows_open();
    scene_show(1);
    sp_l2_show();
    windows_close();
    return 0;
}

void *view_scene(void)
{
    windows_open();
    scene_show(0);
    sp_l2_show();
    windows_close();
    return 0;
}

/* ---- Pieces ---- */

/* The line y of the screen in MMU3, and of the scene in MMU7. */
static void line_open(uint8_t y)
{
    ZXN_WRITE_MMU3(SPO_PAGE_L2 + (y >> 5));
    ZXN_WRITE_MMU7(PAGE_SCENES + 6 * scene_now + (y >> 5));
}

/* The pixel of the scene behind one of the screen. MMU7 is 0x8000 above MMU3. As a sum of a
 * pointer and the two windows, zsdcc leaves the offset of 0x8000 out. */
#define BEHIND(to) SP_PTR((uint16_t)(to) ^ (WINDOW3 ^ WINDOW7))

/* A row of a character: its bits, over the shadow of the row above it. */
static uint8_t *bits_put(uint8_t *to, uint8_t bits, uint8_t above, uint8_t colour)
{
    const uint8_t *back = BEHIND(to);
    uint8_t k;

    above >>= 1;
    for (k = 8; k; --k) {
        *to = bits & 0x80 ? colour : above & 0x80 ? C_SHADOW : *back;
        ++to;
        ++back;
        bits <<= 1;
        above <<= 1;
    }
    return to;
}

void *view_text(void)
{
    const uint8_t *code;
    uint8_t row, y = text_y;
    uint8_t *to;
    uint16_t at;

    windows_open();
    for (row = 0; row != 8; ++row, ++y) {
        line_open(y);
        to = SP_PTR(WINDOW3 + ((uint16_t)(y & 31) << 8 | text_x));
        for (code = text; *code; ++code) {
            at = ROM_FONT + (uint16_t)*code * 8 + row;
            to = bits_put(to, *SP_PTR(at), row ? *SP_PTR(at - 1) : 0, text_colour == T_TEXT ? T_TEXT + row : C_MARKED + (row > 4));
        }
    }
    windows_close();
    return 0;
}

void *view_bits(void)
{
    uint8_t row, n, y = text_y;
    const uint8_t *from;
    uint8_t *to;

    windows_open();
    for (row = 0; row != 8; ++row, ++y) {
        line_open(y);
        to = SP_PTR(WINDOW3 + ((uint16_t)(y & 31) << 8 | text_x));
        from = text + row;
        for (n = view_n; n; --n) {
            to = bits_put(to, *from, row ? *(from - 1) : 0, C_LIFE + (row >> 1));
            from += 8;
        }
    }
    windows_close();
    return 0;
}

void *view_clear(void)
{
    uint8_t row, y = text_y;
    uint16_t at;

    windows_open();
    for (row = 0; row != 8; ++row, ++y) {
        line_open(y);
        at = (uint16_t)(y & 31) << 8;
        sp_dma_copy(SP_PTR(WINDOW7 + at), SP_PTR(WINDOW3 + at), 256);
    }
    windows_close();
    return 0;
}

/* Some pixels of a line of the panel, which is in one page. */
static void run(uint8_t x, uint8_t y, uint8_t count, uint8_t colour)
{
    uint8_t *to = SP_PTR(WINDOW3 + ((uint16_t)(y & 31) << 8 | x));

    for (; count; --count)
        *to++ = colour;
}

/* The energy that is left is on the side of the middle. */
static void bar(uint8_t x, uint8_t full, uint8_t from_left)
{
    uint8_t line, y = BAR_Y, wide = full << 3, start = from_left ? x : x + BAR_WIDE - wide;

    line_open(y);
    run(x - 1, y - 1, BAR_WIDE + 2, C_GOLD);
    for (line = 0; line != 6; ++line, ++y) {
        run(x - 1, y, 1, C_GOLD + 1);
        run(x, y, BAR_WIDE, C_EMPTY + (line > 2));
        run(start, y, wide, C_FULL + (line ? line > 4 ? 3 : line > 2 ? 2 : 1 : 0));
        run(x + BAR_WIDE, y, 1, C_GOLD + 1);
    }
    run(x - 1, y, BAR_WIDE + 2, C_GOLD + 2);
}

void *view_bars(void)
{
    windows_open();
    bar(BAR_LEFT, energy[PLAYER], 0);
    bar(BAR_RIGHT, energy[ENEMY], 1);
    windows_close();
    return 0;
}

/* A head for each life after this one, as many as the original has room for. */
void *view_lives(void)
{
    /* hair, face, line: 2 bits for each pixel */
    static const uint16_t head[7] = { 0x0550, 0x1554, 0x155D, 0x17BE, 0x1EEE, 0x0FAC, 0x03F0 };
    static const uint8_t colours[4] = { 0, C_LIFE + 3, C_LIFE, C_LIFE + 1 };
    uint8_t row, n, k, c, y = LIFE_Y, count = game[view_who].lives - 1;
    uint16_t bits;
    uint8_t *to;
    const uint8_t *back;

    if (count > LIVES_MOST)
        count = LIVES_MOST;
    windows_open();
    line_open(y);
    for (row = 0; row != 7; ++row, ++y) {
        to = SP_PTR(WINDOW3 + ((uint16_t)(y & 31) << 8 | (view_who ? 184 : 8)));
        back = BEHIND(to);
        for (n = 0; n != LIVES_MOST; ++n) {
            bits = n < count ? head[row] : 0;
            for (k = 8; k; --k) {
                c = (uint8_t)(bits >> 14);
                *to = c ? colours[c] : *back;
                ++to;
                ++back;
                bits <<= 2;
            }
        }
    }
    windows_close();
    return 0;
}
