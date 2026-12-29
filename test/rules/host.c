/* The rules of src/rules for this computer. test/rules/rules.py builds and starts it.
 *
 * usage: host TAPE LOG KEYS POKES PLAYERS
 *
 * The random numbers come from LOG. KEYS and POKES are as in original.lua. It prints a line
 * D for each picture, with the state in the order of FIELDS in rules.py, and the lines N, T
 * and L of original.lua. "xx" is a value that has no meaning at that moment. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rules/rules.h"

static uint8_t memory[65536];
static FILE *numbers;
static long pictures;
static int chosen;

typedef struct {
    long a, b, c, d;
} line_t;

static line_t keys[4000], pokes[4000];
static int key_count, poke_count;

static void end(const char *why)
{
    printf("X %s\n", why);
    exit(0);
}

uint8_t rnd(void)
{
    static char l[4096];

    while (fgets(l, sizeof(l), numbers))
        if (l[0] == 'R')
            return atoi(l + 2);
    end("no more random numbers");
    return 0;
}

uint8_t keys_row(uint8_t row)
{
    uint8_t v = 0;

    for (int i = 0; i != key_count; ++i)
        if (pictures >= keys[i].a && pictures < keys[i].b && !(row & keys[i].c))
            v |= 1 << keys[i].d;
    return v;
}

uint8_t keys_stick(void)
{
    return 0;
}

uint8_t key_code(void)
{
    if (chosen)
        end("menu");
    chosen = 1;
    return 14 + players;
}

void orig_copy(void *to, uint16_t from, uint16_t len)
{
    memcpy(to, memory + from, len);
}

uint8_t orig_byte(uint16_t from)
{
    return memory[from];
}

static void put(int known, int v)
{
    if (known)
        printf("%02x", v & 255);
    else
        printf("xx");
}

static void poke(long a, uint8_t v)
{
    switch (a) {
    case 0xEDC3: energy[PLAYER] = v; break;
    case 0xEDC4: energy[ENEMY] = v; break;
    case 0xF301: game[0].level = v; break;
    case 0xF300: game[0].stage = v; break;
    case 0xF303: game[0].lives = v; break;
    case 0xF306: game[0].score[2] = v; break;
    case 0xF307: game[0].score[3] = v; break;
    default: fprintf(stderr, "no poke at %lx\n", a); exit(2);
    }
}

void picture(void)
{
    ++pictures;
    printf("D ");
    for (int who = 0; who != 2; ++who) {
        const fighter_t *f = fighter + who;
        put(1, f->x);
        put(1, f->y);
        put(1, f->frame);
        put(1, f->flags);
        put(f->flags & F_MOVED, f->old_x);
        put(1, doing[who] != 0);
        put(doing[who] == DO_BLOW || doing[who] == DO_STAND || doing[who] == DO_LEAP_TOP || doing[who] == DO_FLY, timer[who]);
        put(1, energy[who]);
    }
    put(thing.spin, thing.x);
    put(thing.spin, thing.y);
    put(thing.spin, thing.left);
    put(thing.spin, thing.blow);
    put(1, thing.spin);
    put(1, mind_wait);
    put(1, mind_walk);
    put(1, mind_pace);
    put(1, held);
    put(1, is_far);
    put(1, kicks);
    put(1, distance);
    put(1, hit == 3 ? 2 : hit);
    put(hit, hit_x);
    put(hit, hit_y);
    put(1, enemy_fixed);
    put(1, players);
    put(1, turn);
    for (int n = 0; n != 2; ++n) {
        const game_t *g = game + n;
        put(1, g->stage);
        put(1, g->level);
        put(1, g->plays);
        put(1, g->lives);
        for (int k = 0; k != 7; ++k)
            put(1, g->score[k]);
    }
    put(1, next_life[0]);
    put(1, next_life[1]);
    printf("\n");
    for (int i = 0; i != poke_count; ++i)
        if (pokes[i].a == pictures)
            poke(pokes[i].b, pokes[i].c);
}

void rest(uint8_t n) { (void)n; }
void play_noise(uint8_t n) { printf("N %d\n", n); }
void play_tune(uint8_t n) { printf("T %d\n", n); }
void show_stage(void) { printf("L %d %d\n", turn, game[turn].stage); }
void show_hit(uint8_t who) { (void)who; }
void show_score(void) { }
void show_button(void) { }
void show_thing(void) { }
void show_menu(void) { }
void show_choice(void) { }
void show_ask(uint8_t n) { (void)n; }
void show_key(uint8_t code) { (void)code; }
void show_over(void) { printf("G\n"); }
void show_scene(void) { }

static int lines(char *text, line_t *to)
{
    int n = 0;

    for (char *p = strtok(text, ";"); p; p = strtok(NULL, ";"))
        n += sscanf(p, "%ld %ld %ld %ld", &to[n].a, &to[n].b, &to[n].c, &to[n].d) >= 3;
    return n;
}

int main(int argc, char **argv)
{
    FILE *tape;

    if (argc != 6)
        return 2;
    tape = fopen(argv[1], "rb");
    numbers = fopen(argv[2], "r");
    if (!tape || !numbers)
        return 2;
    fseek(tape, 1927, SEEK_SET);
    if (fread(memory + 0x4000, 1, 48128, tape) != 48128)
        return 2;
    key_count = lines(argv[3], keys);
    poke_count = lines(argv[4], pokes);
    players = atoi(argv[5]);
    rules_run();
}
