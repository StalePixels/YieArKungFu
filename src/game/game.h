#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#include "mem/mem.h"
#include "spooge.h"

/* The pages of the game. gfx/pictures.json has 48 to 52, and docs/memory.md of SPO/OGE
 * the pages below 48. */
/* 0x4000 to 0x57FF, in page 10: the samples of src/game/sound.c */
#define BANK_RULES   16         /* pages 32 and 33: src/rules */
#define PAGE_VIEW    31         /* src/view */
#define PAGE_PLAIN   24         /* a scene with one bit for each pixel, while it loads */
#define PAGE_GAME    48         /* 48 to 52: the original's memory from 0x6000 */
#define PAGE_SCENES  54         /* 54 to 65: two scenes of 6 pages, one byte for each pixel */
#define PAGE_TILES   66         /* 66 to 72: the tiles of the sprites, 128 bytes each */
#define PAGE_DATA    73         /* the colours and the frames, as at the end of data/game.bin */

/* data/game.bin: tools/pack_game.py has its layout. */
#define SCENE_SIZE    49152UL
#define SCENE_FIRST   32        /* the first colour of a scene */
#define SCENE_COUNT   195
#define TILE_SIZE     128
#define TILE_COUNT    401
#define DATA_COLOURS  0         /* offsets in PAGE_DATA */
#define DATA_FIGHTERS (2 * 2 * SCENE_COUNT)
#define DATA_MARKS    (DATA_FIGHTERS + 10 * 32)
#define DATA_FRAMES   (DATA_MARKS + 32)
#define FRAME_SIZE    24
#define FRAME_COUNT   71
#define DATA_SIZE     (DATA_FRAMES + FRAME_COUNT * FRAME_SIZE + 2)
#define GAME_SIZE     (2 * SCENE_SIZE + (uint32_t)TILE_COUNT * TILE_SIZE + DATA_SIZE)

#define PLAYER_FRAMES 22        /* the frames of the player, then 6 of each opponent */
#define LEVEL_FRAMES  6
#define FRAME_STAR    70        /* and one more of level 2, his number 7 */
#define LEVEL_LAST    9         /* the opponent with the player's frames */

/* The first tiles are the marks. */
enum { TILE_FAN, TILE_STAR, TILE_STAR_TURNED, TILE_HIT, MARK_TILES };

/* A frame: PAGE_DATA has these. */
typedef struct {
    uint16_t first;             /* the number of its first tile */
    uint8_t count;
    uint8_t rows, bytes;        /* of the original's picture, for the time that it takes */
    uint8_t free;
    int8_t at[18];              /* x and y of each tile, from the place of the frame */
} frame_t;

/* The windows that code in main memory and in a page has for data. */
#define WINDOW2 0x4000
#define WINDOW3 0x6000
#define WINDOW7 0xE000

/* Time, in units of 64 T-states of the original. */
#define FIFTIETH 1092

/* Main memory: src/game/machine.c. */
extern volatile uint8_t ticks;          /* frames that nothing has waited for */
extern int16_t frame_time;              /* a frame of the display, in the same units */
void frame_isr(void);
extern uint8_t text[34];                /* for view_text: codes, and 0 at the end */
extern uint8_t text_x, text_y, text_colour;
extern uint8_t view_n, view_who;

/* src/game/fighters.c. */
void fighters_first(void);
void fighters_colours(void);
void fighters_hide(void);
void time_now(void);                    /* what went by does not count */
void time_wait(void);                   /* until the work that is asked for is done */
extern int16_t work;                    /* since the last picture, in units */

/* src/game/sound.c. */
void sounds_first(void);
void noise_stop(void);                  /* before page view copies with the zxnDMA */

/* Page view: call with sp_far8(fn, PAGE_VIEW). They use MMU2, MMU3 and MMU7, and put
 * them back. */
#define T_TEXT 2                        /* the first colour of a text, one for each row */
#define T_MARKED 10                     /* the choice in the menu, all in one colour */
void *load_all(void);                   /* 0, or not 0 when the card fails */
void *view_page(void);                  /* scene view_n, dark: the background of a page */
void *view_scene(void);                 /* scene view_n, with nothing in its panel */
void *view_text(void);                  /* text, at text_x and text_y */
void *view_clear(void);                 /* the row of characters at text_y gets its background */
void *view_bits(void);                  /* view_n bytes of `text` are pictures of 8 rows: the button */
void *view_bars(void);                  /* the energy */
void *view_lives(void);                 /* the lives of view_who */

#endif
