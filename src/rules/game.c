/* The menu, the games, and a pass of a fight. */
#include "rules/inside.h"

#define ENERGY 8
#define LIVES 5
#define LAST_LEVEL 9
#define TWICE_AS_FAST 10        /* from this stage on */

#define OPPONENTS 0xB8F4        /* 4 bytes for each level: record, length of a blow, pace */
#define POINTS    0xAE6E        /* 2 digits for each blow, thousands and hundreds */
#define BEST      0x765D

#define FIRST_BLOW 4            /* the first frame that is one */
#define LIFE_EVERY 2            /* ten thousands */

enum { NOT_OVER, WON, LOST };

record_t record[2];

/* ---- The end of a hit ---- */

static void score_add(void)
{
    uint16_t points = POINTS + ((uint16_t)(uint8_t)(fighter[PLAYER].frame - FIRST_BLOW) << 1);
    uint8_t *s = game[turn].score, n, carry = 0;

    for (n = 7; n--; ) {
        s[n] += carry;
        if (n == 3 || n == 4)
            s[n] += orig_byte(points + n - 3);
        carry = s[n] > 9;
        if (carry)
            s[n] -= 10;
    }
    /* A life for each 20000. The place where this counts goes on from game to game, as in
     * the original. */
    if (s[2] == next_life[turn]) {
        next_life[turn] += LIFE_EVERY;
        if (next_life[turn] == 10)
            next_life[turn] = 0;
        if (game[turn].lives != 0xFF)
            ++game[turn].lives;
    }
    show_score();
}

static void draw(void)
{
    picture();
    thing_step();
    show_thing();
}

/* The one who won comes down from a jump. */
static void come_down(uint8_t who)
{
    fighter_t *f = fighter + who;

    enemy_fixed = 0;
    while (f->y >= 0x40 + 8) {
        f->y -= 8;
        draw();
    }
    f->y = Y_GROUND;
    f->frame = 0;
}

static uint8_t result(void)
{
    uint8_t n;

    if (!hit)
        return NOT_OVER;
    if (hit == 1) {
        --energy[ENEMY];
        show_hit(ENEMY);
        score_add();
    } else {
        --energy[PLAYER];
        show_hit(PLAYER);
    }
    rest(10);
    if (!energy[PLAYER]) {
        come_down(ENEMY);
        fighter[PLAYER].frame = 2;
        fighter[PLAYER].y = Y_GROUND;
        for (n = 15; n; --n) {
            draw();
            fighter[PLAYER].frame ^= 1;
            rest(2);
        }
        return LOST;
    }
    if (!energy[ENEMY]) {
        come_down(PLAYER);
        fighter[ENEMY].frame = 2;
        fighter[ENEMY].y = Y_GROUND;
        draw();
        rest(60);
        return WON;
    }
    timer[PLAYER] = 1;
    timer[ENEMY] = 1;
    return NOT_OVER;
}

/* ---- A fight ---- */

static void player_moves(void)
{
    uint8_t action;

    if (doing[PLAYER] && !go_on(PLAYER))
        return;
    action = read_action();
    if (action == NOBODY) {
        held = NOBODY;
        stand(PLAYER);
    } else if (held == NOBODY) {
        held = action;
        act(PLAYER, record[PLAYER].actions[action]);
    } else if (held != action) {
        held = NOBODY;
        stand(PLAYER);
    }
}

static void noises(void)
{
    uint8_t who = 2;

    while (who--) {
        if (noise[who])
            play_noise(noise[who]);
        noise[who] = 0;
    }
}

static uint8_t fight(void)
{
    uint8_t end;

    do {
        think();
        player_moves();
        if (quit)
            return LOST;
        face();
        find_hit();
        draw();
        noises();
        end = result();
    } while (end == NOT_OVER);
    return end;
}

static uint8_t half(uint8_t n)
{
    n >>= 1;
    return n ? n : 1;
}

static void fighter_place(uint8_t who, uint8_t x, uint8_t flags)
{
    fighter_t *f = fighter + who;

    f->x = x;
    f->y = Y_GROUND;
    f->frame = 0;
    f->flags = flags;
    doing[who] = DO_NOTHING;
    energy[who] = ENERGY;
}

static void level_begin(void)
{
    const game_t *g = game + turn;
    static uint8_t entry[4];

    show_stage();
    rest(100);
    orig_copy(entry, OPPONENTS + (g->level << 2), 4);
    orig_copy(record + PLAYER, RECORD_PLAYER, sizeof(record_t));
    orig_copy(record + ENEMY, entry[0] | (uint16_t)entry[1] << 8, sizeof(record_t));
    blow_length = entry[2];
    mind_pace = entry[3];
    if (g->stage >= TWICE_AS_FAST) {
        blow_length = half(blow_length);
        mind_pace = half(mind_pace);
    }
    kicks = 0;
    space_held = 0;
    is_far = 0;
    fighter_place(PLAYER, 0x08, 0);
    fighter_place(ENEMY, 0xC8, F_LEFT);
    show_scene();
    draw();
    play_tune(0);
}

/* ---- The games ---- */

static void games(void)
{
    game_t *g;
    uint8_t n;

    for (turn = 0; turn != 2; ++turn) {
        g = game + turn;
        g->stage = 1;
        g->level = 1;
        g->plays = 1;
        g->lives = LIVES;
        for (n = 0; n != 7; ++n)
            g->score[n] = 0;
    }
    turn = 0;
    for (;;) {
        g = game + turn;
        level_begin();
        if (fight() == WON) {
            play_tune(1);
            ++g->stage;
            if (++g->level > LAST_LEVEL)
                g->level = 1;
            continue;
        }
        if (quit)
            return;
        play_tune(2);
        if (g->lives == 1) {        /* the panel keeps showing the last one */
            g->plays = 0;
            show_over();
            rest(100);
            if (players == 1)
                return;
            turn = game[0].plays ? 0 : 1;
            if (!game[turn].plays)
                return;
        } else {
            --g->lives;
            if (players == 2 && game[!turn].plays)
                turn = !turn;
        }
    }
}

static void best_find(void)
{
    uint8_t who, n;
    const uint8_t *s;

    for (who = 0; who != 2; ++who) {
        s = game[who].score;
        for (n = 0; n != 7 && s[n] == best[n]; ++n)
            ;
        if (n != 7 && s[n] > best[n])
            for (n = 0; n != 7; ++n)
                best[n] = s[n];
    }
}

/* ---- The menu ---- */

static void menu(void)
{
    uint8_t code;

    for (;;) {
        show_menu();
        for (;;) {
            show_choice();
            code = key_code();
            /* the half row of 1 to 5, and 6 of the one beside it */
            if (code == 15 || code == 16) {
                players = code - 14;
                return;
            }
            if (code >= 17 && code <= 19)
                controls = code - 17;
            else if (code == 24) {
                ask_keys();
                break;
            }
        }
    }
}

void *rules_run(void)
{
    orig_copy(best, BEST, 7);
    first_keys();
    for (;;) {
        quit = 0;
        menu();
        games();
        if (!quit)
            best_find();
    }
}
