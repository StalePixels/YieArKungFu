/* The machine for the rules: keys, random numbers, the original's bytes and its texts, and
 * the way to page view. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "input/input.h"
#include "game/game.h"
#include "rules/rules.h"

/* The original's texts. A text ends with bit 7. The code 0x16 has a row and a column. */
#define TEXTS     0xAD42
#define NAMES     0x6A40
#define AT        0x16
#define BUTTON_PUNCH 0x7B90             /* 4 pictures of 8 bytes each */
#define BUTTON_KICK  0x7BB0

enum {                                  /* the numbers of the texts */
    TEXT_MENU = 0, TEXT_MAKER = 6, TEXT_WAYS = 7, TEXT_PLAYER = 16, TEXT_STAGE = 17, TEXT_1UP = 18,
    TEXT_BEST = 19, TEXT_2UP = 20, TEXT_OVER = 21, TEXT_TITLE = 22, TEXT_PRESS = 23
};

#define PAGE_SCENE ((uint8_t)(game[turn].level >= 5))

volatile uint8_t ticks;
int16_t frame_time;
uint8_t text[34];
uint8_t text_x, text_y, text_colour;
uint8_t view_n, view_who;

void frame_isr(void)
{
    ++ticks;
}

/* The refresh register alone can keep step with the frame, so a sequence goes with it. */
static uint8_t refresh(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    ld l,a
    ret
__endasm;
}

uint8_t rnd_last;                       /* a test reads it */

uint8_t rnd(void)
{
    static uint8_t seed;

    seed = seed * 137 + 113;
    rnd_last = (uint8_t)(seed >> 3 | seed << 5) ^ refresh();
    return rnd_last;
}

/* ---- Keys ---- */

uint8_t keys_row(uint8_t row)
{
    return ~z80_inp((uint16_t)row << 8 | 0xFE) & 0x1F;
}

/* The port has a joystick only in some modes. */
uint8_t keys_stick(void)
{
    uint8_t modes = ZXN_READ_REG(REG_PERIPHERAL_1), one = SP_JOY_MODE_1(modes), two = SP_JOY_MODE_2(modes);

    if (one == SP_JOY_KEMPSTON1 || one == SP_JOY_MD1 || two == SP_JOY_KEMPSTON1 || two == SP_JOY_MD1)
        return sp_joy1_read() & 0x1F;
    return 0;
}

static uint8_t key_now(void)
{
    uint8_t row, keys, bit;

    for (row = 0; row != 8; ++row) {
        keys = keys_row(~(1 << row));
        for (bit = 0; bit != 5; ++bit)
            if (keys >> bit & 1)
                return row * 5 + bit;
    }
    return 0xFF;
}

uint8_t key_code(void)
{
    uint8_t code;

    time_now();
    do
        rest(1);
    while (key_now() != 0xFF);
    do {
        rest(1);
        code = key_now();
    } while (code == 0xFF);
    rnd();                              /* the time that a player takes is random */
    return code;
}

/* ---- The original's bytes ---- */

void orig_copy(void *to, uint16_t from, uint16_t len)
{
    uint8_t old = ZXN_READ_MMU3();
    uint8_t *p = to;
    const uint8_t *s;

    from -= 0x6000;
    ZXN_WRITE_MMU3(PAGE_GAME + (uint8_t)(from >> 13));
    s = SP_PTR(WINDOW3 + (from & 0x1FFF));
    while (len--) {
        *p++ = *s++;
        if ((uint16_t)s == WINDOW3 + 0x2000) {
            s = SP_PTR(WINDOW3);
            ZXN_WRITE_MMU3(ZXN_READ_MMU3() + 1);
        }
    }
    ZXN_WRITE_MMU3(old);
}

uint8_t orig_byte(uint16_t from)
{
    uint8_t b;

    orig_copy(&b, from, 1);
    return b;
}

/* ---- Texts ---- */

static void say(void)
{
    sp_far8(view_text, PAGE_VIEW);
}

static void say_at(uint8_t column, uint8_t row)
{
    text_x = column << 3;
    text_y = row << 3;
    say();
}

/* Text n of a table goes to `text`. The place that it names, if it has one, goes to text_x
 * and text_y. Returns its length. */
static uint8_t text_get(uint16_t table, uint8_t n)
{
    uint8_t c, i = 0;

    ++n;
    while (n)                           /* the first byte of a table ends nothing */
        if (orig_byte(table++) & 0x80)
            --n;
    if (orig_byte(table) == AT) {
        text_y = orig_byte(table + 1) << 3;
        text_x = orig_byte(table + 2) << 3;
        table += 3;
    }
    do {
        c = orig_byte(table++);
        text[i++] = c & 0x7F;
    } while (!(c & 0x80));
    text[i] = 0;
    return i;
}

static void message(uint8_t n)
{
    text_get(TEXTS, n);
    say();
}

/* A number after the text that is in `text`. */
static void number_add(uint8_t i, uint8_t n)
{
    if (n > 99)
        text[i++] = '0' + n / 100;
    if (n > 9)
        text[i++] = '0' + n / 10 % 10;
    text[i++] = '0' + n % 10;
    text[i] = 0;
}

static void digits(const uint8_t *d, uint8_t column)
{
    uint8_t n;

    for (n = 0; n != 7; ++n)
        text[n] = '0' + d[n];
    text[7] = 0;
    say_at(column, 1);
}

/* ---- What the rules ask for ---- */

static void page(uint8_t scene)
{
    noise_stop();
    fighters_hide();
    view_n = scene;
    text_colour = T_TEXT;
    sp_far8(view_page, PAGE_VIEW);
    time_now();
}

void show_menu(void)
{
    uint8_t n;

    page(1);
    message(TEXT_TITLE);
    message(TEXT_MAKER);
    for (n = TEXT_MENU; n != TEXT_MENU + 6; ++n)
        message(n);
}

/* The original flashes the number of the controls. */
void show_choice(void)
{
    uint8_t n;

    for (n = 0; n != 3; ++n) {
        text_get(TEXTS, TEXT_MENU + 2 + n);
        text_colour = n == controls ? T_MARKED : T_TEXT;
        say();
    }
    text_colour = T_TEXT;
}

void show_ask(uint8_t n)
{
    if (n == 0xFF) {
        page(1);
        message(TEXT_TITLE);
        message(TEXT_MAKER);
        message(TEXT_PRESS);
        return;
    }
    text_y = 11 << 3;
    sp_far8(view_clear, PAGE_VIEW);
    text_get(TEXTS, TEXT_WAYS + n);
    say_at(12, 11);
}

void show_key(uint8_t code)
{
    static const char keys[] = " ZXCVASDFGQWERT1234509876POIUY LKJH  MNB";
    uint8_t i = 0;

    while (text[i])
        ++i;
    text[i++] = ' ';
    text[i++] = keys[code];
    text[i] = 0;
    say_at(12, 11);
}

static void who_plays(void)
{
    number_add(text_get(TEXTS, TEXT_PLAYER), turn + 1);
    say();
}

void show_stage(void)
{
    page(PAGE_SCENE);
    number_add(text_get(TEXTS, TEXT_STAGE), game[turn].stage);
    say();
    who_plays();
}

void show_over(void)
{
    fighters_hide();
    message(TEXT_OVER);
    who_plays();
}

static void lives(uint8_t who)
{
    view_who = who;
    sp_far8(view_lives, PAGE_VIEW);
}

void show_score(void)
{
    digits(game[0].score, 1);
    digits(best, 13);
    lives(0);
    if (players == 2) {
        digits(game[1].score, 24);
        lives(1);
    }
}

void show_button(void)
{
    orig_copy(text, kicks ? BUTTON_KICK : BUTTON_PUNCH, 32);
    text_x = 14 << 3;
    text_y = 2 << 3;
    view_n = 4;
    sp_far8(view_bits, PAGE_VIEW);
}

void show_scene(void)
{
    noise_stop();
    view_n = PAGE_SCENE;
    sp_far8(view_scene, PAGE_VIEW);
    fighters_colours();
    message(TEXT_1UP);
    message(TEXT_BEST);
    if (players == 2)
        message(TEXT_2UP);
    show_score();
    show_button();
    text_get(NAMES, 0);
    say_at(1, 3);
    text_get(NAMES, game[turn].level);
    say_at(25, 3);
    text[0] = 'K';
    text[1] = 'O';
    text[2] = 0;
    say_at(15, 4);
    sp_far8(view_bars, PAGE_VIEW);
    time_now();
}
