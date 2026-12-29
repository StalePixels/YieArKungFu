#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The rules of the game, in bank rules. They change this state and never the screen.
 * docs/map.md has where each rule is in the original. */

/* A fighter. x is the left side of his frame and y how high he is, in pixels: Y_GROUND on
 * the ground, and more in the air. */
typedef struct {
    uint8_t x, y;
    uint8_t arc_left;           /* the steps that a jump still has, and one */
    uint8_t old_x;              /* where he was before the step of an attack */
    uint8_t frame;
    uint8_t flags;
    uint8_t arc;                /* the next step of the jump */
    uint8_t dx;                 /* the way of a jump or a flight in a pass */
} fighter_t;

#define F_LEFT   0x01           /* looks to the left */
#define F_MOVED  0x02           /* old_x is where he goes back to */
#define F_ATTACK 0x80           /* his blow counts */

#define Y_GROUND 0x3F
#define PLAYER   0
#define ENEMY    1

/* What a fighter is in the middle of. 0: nothing. */
enum {
    DO_NOTHING, DO_BLOW, DO_STAND, DO_LEAP, DO_LEAP_TOP, DO_LAND, DO_JUMP, DO_CROUCH,
    DO_NEAR_LEFT, DO_NEAR_RIGHT, DO_BACK_LEFT, DO_BACK_RIGHT, DO_FLY
};

/* What the picture needs to know about a player's game. */
typedef struct {
    uint8_t stage;              /* counts on */
    uint8_t level;              /* 1 to 9: who the opponent is */
    uint8_t plays;              /* 0: his game is over */
    uint8_t lives;
    uint8_t score[7];           /* digits, the highest first */
} game_t;

/* A thing in the air: a star or a fan. x and y are in characters. */
typedef struct {
    uint8_t x, y;
    uint8_t left;               /* it flies to the left, and its picture is mirrored */
    uint8_t blow;               /* where it hits, and what stops it */
    uint8_t spin;               /* 0: there is none. 0xFF: it does not turn */
    uint8_t step;               /* the place in its way */
} thing_t;

/* ---- The state, in main memory: src/rules/state.c ---- */

extern fighter_t fighter[2];
extern uint8_t doing[2];        /* DO_ */
extern uint8_t timer[2];        /* the passes that this still takes */
extern uint8_t then[2];         /* DO_: what follows a leap */
extern thing_t thing;
extern uint8_t distance;        /* between the two */
extern uint8_t is_far;          /* 0x40 or more */
extern uint8_t enemy_fixed;     /* he does not turn */
extern uint8_t kicks;          /* 0xFF: the button is a kick. 0: a punch */
extern uint8_t space_held;
extern uint8_t held;            /* the action that the player holds, 0xFF: none */
extern uint8_t mind_wait, mind_pace, mind_walk;
extern uint8_t blow_length;     /* the passes of an opponent's blow */
extern uint8_t energy[2];
extern uint8_t hit;             /* 0, 1: the player hits, 2: the enemy hits, 3: his thing hits */
extern uint8_t hit_x, hit_y;    /* the mark of the hit, in characters */
extern uint8_t noise[2];        /* asked for in this pass, 1 to 3 */
extern uint8_t quit;            /* the player leaves the game */

extern game_t game[2];
extern uint8_t players, turn;   /* 1 or 2; turn is 0 or 1 */
extern uint8_t next_life[2];
extern uint8_t best[7];
extern uint8_t controls;        /* 0: the keyboard, 1: Kempston, 2: Sinclair */
extern uint8_t own_keys[18];    /* row and bit of each key of the keyboard: up left first */

/* The original's tables of an opponent. */
typedef struct {
    uint16_t frames;
    uint8_t near_count, far_count; /* how many actions he takes from for each distance */
    uint16_t routines, boxes;
    uint8_t actions[24];
} record_t;

/* ---- The rules, in bank rules ---- */

void *rules_run(void);          /* the menu and the games. Never returns */

/* ---- What the rules need from outside ---- */

uint8_t rnd(void);              /* 0 to 255 */
uint8_t keys_row(uint8_t row);  /* the high byte of the port: the 5 keys, 1 is down */
uint8_t keys_stick(void);       /* Kempston: fire, up, down, left, right from bit 4 */
uint8_t key_code(void);         /* waits for a new key: its half row (0 to 7) * 5 + its bit */
void orig_copy(void *to, uint16_t from, uint16_t len);
uint8_t orig_byte(uint16_t from);

void rest(uint8_t n);           /* n fiftieths of a second */
void play_noise(uint8_t n);     /* 1 to 3. The game goes on */
void picture(void);             /* waits until the original has it ready, then shows the state */
void show_hit(uint8_t who);     /* the mark at hit_x and hit_y, and the energy of who */
void show_thing(void);          /* the thing has moved on, for the picture that is there */
void show_score(void);          /* the scores and the lives */
void show_button(void);         /* punch or kick */
void show_menu(void);
void show_choice(void);         /* the controls of the menu */
void show_ask(uint8_t n);       /* the page that asks for keys: 0xFF, then the lines 0 to 8 */
void show_key(uint8_t code);
void show_stage(void);          /* the page before a fight */
void show_over(void);           /* the end of a player's game */
void show_scene(void);          /* the scene, the panel and both fighters */
void play_tune(uint8_t n);      /* 0: a fight starts, 1: won, 2: lost. The game stands still */

#endif
