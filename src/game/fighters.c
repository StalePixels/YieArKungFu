/* The fighters, the thing in the air and the mark of a hit: hardware sprites, and the time
 * of a pass.
 *
 * A frame is tiles of 16x16 pixels with 4 bits for a pixel. Pattern RAM has two halves for
 * the fighters. The tiles of the next picture go in the half that is not on the screen, and
 * the attributes of all sprites change together after an interrupt.
 *
 * The original shows a new picture about nine times in a second. Here everything slides from
 * its last place to the new one, a step for each frame of the display. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "palette/palette.h"
#include "sprite/sprite.h"
#include "game/game.h"
#include "rules/rules.h"

#define SPRITES    20           /* the mark, the thing, and 9 for each fighter */
#define TOP_FIRST  0x40         /* NextReg 0x15: sprite 0 is on top */
#define SLIDE_MOST 24           /* a longer way is a new start, not a move */
#define FRAME_WIDE 48
#define TOP        128          /* the line of a frame's top, on the ground */
#define HALF       32           /* patterns of the two fighters in one picture */
#define MARKS_AT   64           /* the first pattern of the marks */
#define COLOURS_MARKS 2         /* palette offsets: 0 the player, 1 the opponent */

typedef struct {
    int8_t dx, dy;              /* the way from the place before */
    uint8_t x, y;               /* the place, y as a line of the screen */
    uint8_t left;
    frame_t frame;
} shown_t;

/* What is on the screen, and what comes next. */
shown_t shown[2];               /* tests read the ones with no `static` */
static shown_t ready[2];
static uint8_t front;           /* the fighter who is on top */
static uint8_t there;           /* the fighters are on the screen */
uint8_t tiles_half;             /* 0 or HALF: the tiles on the screen */
static uint8_t attributes[5 * SPRITES];
static uint8_t *next;
uint8_t slide_part, slide_parts;

static uint8_t thing_there, thing_x, thing_y;   /* where the thing was, in characters */
static uint8_t hit_there;

int16_t work;
static int16_t gone;            /* the time since the last picture */

/* ---- Tiles ---- */

static void tiles_send(uint8_t pattern, uint16_t tile, uint8_t count)
{
    uint8_t old = ZXN_READ_MMU3();

    for (; count; --count) {
        ZXN_WRITE_MMU3(PAGE_TILES + (uint8_t)(tile >> 6));
        sp_spr_4bpp_pattern_upload(pattern, 1, SP_PTR(WINDOW3 + (uint16_t)((uint8_t)tile & 63) * TILE_SIZE));
        ++pattern;
        ++tile;
    }
    ZXN_WRITE_MMU3(old);
}

void fighters_first(void)
{
    ZXN_WRITE_REG(REG_SPRITE_LAYER_SYSTEM, TOP_FIRST | RSLS_LAYER_PRIORITY_SLU | RSLS_SPRITES_VISIBLE);
    tiles_send(MARKS_AT, 0, MARK_TILES);
}

/* The colours of the player, of the opponent, and of the marks. */
void fighters_colours(void)
{
    uint8_t old = ZXN_READ_MMU3();

    ZXN_WRITE_MMU3(PAGE_DATA);
    sp_pal_9bit_load(RPC_SELECT_SPRITES_PALETTE_0, 0, SP_PTR(WINDOW3 + DATA_FIGHTERS), 16);
    sp_pal_9bit_load(RPC_SELECT_SPRITES_PALETTE_0, 16, SP_PTR(WINDOW3 + DATA_FIGHTERS) + 32 * game[turn].level, 16);
    sp_pal_9bit_load(RPC_SELECT_SPRITES_PALETTE_0, 32, SP_PTR(WINDOW3 + DATA_MARKS), 16);
    ZXN_WRITE_MMU3(old);
}

static void frame_read(frame_t *f, uint8_t n)
{
    uint8_t old = ZXN_READ_MMU3();

    ZXN_WRITE_MMU3(PAGE_DATA);
    *f = *(const frame_t *)SP_PTR(WINDOW3 + DATA_FRAMES + (uint16_t)n * FRAME_SIZE);
    ZXN_WRITE_MMU3(old);
}

static uint8_t frame_number(uint8_t who)
{
    uint8_t n = fighter[who].frame, level = game[turn].level;

    if (!who || level == LEVEL_LAST)
        return n;
    return n >= LEVEL_FRAMES ? FRAME_STAR : PLAYER_FRAMES + (level - 1) * LEVEL_FRAMES + n;
}

/* ---- Sprites ---- */

/* The part of a way that is still to go. */
static int8_t to_go(int8_t way)
{
    return way - (int8_t)((int16_t)way * slide_part / slide_parts);
}

static void sprite_add(int16_t x, uint8_t y, uint8_t flags, uint8_t pattern)
{
    x += 32;
    next[0] = (uint8_t)x;
    next[1] = y + 32;
    next[2] = flags | (uint8_t)(x >> 8) & 1;
    next[3] = 0xC0 | pattern >> 1;
    next[4] = pattern & 1 ? 0xC0 : 0x80;
    next += 5;
}

static void fighter_add(uint8_t who)
{
    const shown_t *s = shown + who;
    const int8_t *at = s->frame.at;
    uint8_t pattern = tiles_half + (who ? HALF / 2 : 0), n, y = s->y - to_go(s->dy);
    uint8_t flags = SP_SPR_PALETTE(who) | (s->left ? SP_SPR_XMIRROR : 0);
    int16_t x = (int16_t)s->x - to_go(s->dx);

    if (s->left)
        x += FRAME_WIDE - 16;
    for (n = s->frame.count; n; --n) {
        sprite_add(s->left ? x - at[0] : x + at[0], y + at[1], flags, pattern);
        at += 2;
        ++pattern;
    }
}

static void sprites_make(void)
{
    uint8_t pattern;
    int8_t dx, dy;

    next = attributes;
    if (hit_there)
        sprite_add((int16_t)(hit_x << 3) - 4, (hit_y << 3) - 4, SP_SPR_PALETTE(COLOURS_MARKS), MARKS_AT + TILE_HIT);
    if (thing_there && thing.spin) {
        dx = (int8_t)(thing.x - thing_x) << 3;
        dy = (int8_t)(thing.y - thing_y) << 3;
        pattern = MARKS_AT + (thing.spin == 0xFF ? TILE_FAN : slide_part & 2 ? TILE_STAR : TILE_STAR_TURNED);
        sprite_add((int16_t)(thing.x << 3) - to_go(dx) - 4, (thing.y << 3) - to_go(dy) - 4,
            SP_SPR_PALETTE(COLOURS_MARKS) | (thing.left ? SP_SPR_XMIRROR : 0), pattern);
    }
    if (there) {
        fighter_add(front);
        fighter_add(!front);
    }
    while (next != attributes + sizeof(attributes)) {
        next[3] = 0x40;
        next += 5;
    }
}

static void sprites_show(void)
{
    IO_SPRITE_SLOT = 0;
    z80_otir(attributes, __IO_SPRITE_ATTRIBUTE, sizeof(attributes));
}

/* ---- Time ---- */

/* The next frame of the display, with everything a step farther. */
static void frame_wait(void)
{
    while (!ticks)
        ;
    --ticks;
    gone += frame_time;
    if (slide_part < slide_parts) {
        ++slide_part;
        sprites_make();
        sprites_show();
    }
}

void time_now(void)
{
    ticks = 0;
    gone = 0;
    work = 0;
}

void time_wait(void)
{
    while (gone < work)
        frame_wait();
}

/* The original waits for an interrupt, so its work takes whole fiftieths of a second. */
static void time_even(void)
{
    work = (work / FIFTIETH + 1) * FIFTIETH;
    time_wait();
    gone -= work;
    work = 0;
}

void rest(uint8_t n)
{
    time_wait();
    for (; n; --n)
        time_even();
}

/* What the original needs to make the next picture, and to do its rules. Measured, and
 * fitted to thousands of passes: test/rules/time.py. */
static int16_t pass_time(void)
{
    static uint8_t wait_before;
    const fighter_t *p = fighter + PLAYER, *e = fighter + ENEMY;
    uint8_t rows = ready[PLAYER].frame.rows, apart;
    uint16_t t = 1900;

    t += (uint16_t)rows * 63 >> 1;
    if (p->flags & F_LEFT)
        t += rows * 26U - 492;
    if (p->x & 7)
        t += (uint16_t)rows * 43 >> 2;
    rows = ready[ENEMY].frame.rows;
    t += rows * 28U;
    if (e->flags & F_LEFT)
        t += rows * 28U - 580;
    if (e->x & 7)
        t += (uint16_t)rows * 43 >> 2;
    apart = p->x > e->x ? (p->x >> 3) - (e->x >> 3) : (e->x >> 3) - (p->x >> 3);
    if (apart < 8) {
        rows = 64 - (p->y > e->y ? p->y - e->y : e->y - p->y);
        t += rows * 3U + ((uint16_t)rows * (8 - apart) * 5 >> 4);
    }
    if (wait_before == 1 && mind_wait == mind_pace)
        t += 354;                       /* the opponent has decided something */
    wait_before = mind_wait;
    return t;
}

/* ---- For the rules ---- */

static int8_t way_from(uint8_t old, uint8_t new)
{
    int16_t way = (int16_t)new - old;

    return way > -SLIDE_MOST && way < SLIDE_MOST ? (int8_t)way : 0;
}

void picture(void)
{
    static const int16_t noises[4] = { 0, 2612, 5250, 4012 };
    uint8_t who, half = tiles_half ^ HALF;
    shown_t *s = ready;
    const fighter_t *f = fighter;
    int16_t time;

    for (who = 0; who != 2; ++who) {
        frame_read(&s->frame, frame_number(who));
        tiles_send(half + (who ? HALF / 2 : 0), s->frame.first, s->frame.count);
        s->x = f->x;
        s->y = TOP + Y_GROUND - f->y;
        s->left = f->flags & F_LEFT;
        s->dx = there ? way_from(shown[who].x, s->x) : 0;
        s->dy = there ? way_from(shown[who].y, s->y) : 0;
        ++s;
        ++f;
    }
    time = pass_time();
    work += time;
    time_even();
    /* Now the next picture shows. The one after it takes about as long as this one. */
    shown[0] = ready[0];
    shown[1] = ready[1];
    front = !(fighter[PLAYER].flags & F_ATTACK) && fighter[ENEMY].flags & F_ATTACK ? ENEMY : PLAYER;
    there = 1;
    hit_there = 0;
    thing_there = 0;
    if (thing.spin) {
        thing_there = 1;
        thing_x = thing.x;
        thing_y = thing.y;
    }
    tiles_half = half;
    time += noises[noise[0]] + noises[noise[1]];
    slide_part = 1;
    slide_parts = (uint8_t)(time / frame_time) + 1;
    sprites_make();
    sprites_show();
}

/* The thing has moved on. It flies to its new place while this picture shows. */
void show_thing(void)
{
    if (thing_there) {
        sprites_make();
        sprites_show();
    }
}

void show_hit(uint8_t who)
{
    (void)who;
    time_wait();
    hit_there = 1;
    slide_part = slide_parts;
    sprites_make();
    sprites_show();
    sp_far8(view_bars, PAGE_VIEW);
}

void fighters_hide(void)
{
    sp_spr_hide_all(0, 0);
    there = 0;
    hit_there = 0;
    thing_there = 0;
    slide_part = slide_parts = 1;
}
