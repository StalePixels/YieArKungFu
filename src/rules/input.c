/* The keys and the sticks. */
#include "rules/inside.h"

#define TABLE_KEYS     0x786C   /* the original's tables: the row and the bit of the button, */
#define TABLE_KEMPSTON 0x7840   /* then 8 ways, each with its row and bit and 3 actions */
#define TABLE_SINCLAIR 0x7814
#define WAYS 8

static const uint16_t tables[3] = { TABLE_KEYS, TABLE_KEMPSTON, TABLE_SINCLAIR };

static uint8_t table[2 + WAYS * 5];
static uint8_t table_of = 0xFF;

/* In the order of the pages that ask for them: up left, up right, down left, down right,
 * up, left, right, down, and the button. */
void first_keys(void)
{
    static uint8_t t[2 + WAYS * 5];
    const uint8_t *p = t;       /* WORKAROUND(z88dk bank-array-integer-range): t[2 + 5 * n], which warns in a bank */
    uint8_t *to = own_keys;
    uint8_t n;

    orig_copy(t, TABLE_KEYS + 2, sizeof(t));
    own_keys[16] = *p++;
    own_keys[17] = *p++;
    for (n = 0; n != WAYS; ++n) {
        *to++ = p[0];
        *to++ = p[1];
        p += 5;
    }
}

static uint8_t down(uint8_t row, uint8_t bit)
{
    return (controls == 1 ? keys_stick() : keys_row(row)) & bit;
}

/* CAPS SHIFT stops the game until SPACE is down. With both, the player leaves. */
static void pause(void)
{
    uint8_t shift, space;

    if (!(keys_row(0xFE) & 1))
        return;
    do {
        rest(1);
        shift = keys_row(0xFE) & 1;
        space = keys_row(0x7F) & 1;
        if (shift && space)
            quit = 1;
    } while (!space);
}

uint8_t read_action(void)
{
    const uint8_t *way;
    uint8_t n, row, bit, button;

    pause();
    if (quit)
        return NOBODY;
    if (table_of != controls) {
        table_of = controls;
        orig_copy(table, tables[controls] + 2, sizeof(table));
    }
    if (keys_row(0x7F) & 1)
        space_held = 1;
    else if (space_held) {
        space_held = 0;
        kicks ^= 0xFF;
        show_button();
    }
    if (controls)
        button = down(table[0], table[1]);
    else
        button = down(own_keys[16], own_keys[17]);
    way = table + 2;
    for (n = 0; n != WAYS; ++n) {
        row = controls ? way[0] : own_keys[2 * n];
        bit = controls ? way[1] : own_keys[2 * n + 1];
        if (down(row, bit))
            return button ? kicks ? way[4] : way[3] : way[2];
        way += 5;
    }
    return NOBODY;
}

/* The page for the keys. */
void ask_keys(void)
{
    uint8_t n, code;

    show_ask(0xFF);
    for (n = 0; n != 9; ++n) {
        show_ask(n);
        /* CAPS SHIFT, ENTER, SPACE and SYMBOL SHIFT are none */
        do
            code = key_code();
        while (!code || code == 30 || code == 35 || code == 36);
        own_keys[2 * n] = ~(1 << (code / 5));
        own_keys[2 * n + 1] = 1 << (code % 5);
        show_key(code);
        rest(50);
    }
}
