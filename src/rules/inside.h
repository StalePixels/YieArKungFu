#ifndef INSIDE_H
#define INSIDE_H

#include "rules/rules.h"

/* Inside bank rules. */

#define RECORD_PLAYER 0x772E
#define NOBODY 0xFF             /* no action is held */
#define X_LEFT  0x0C            /* who is farther left than this takes no step to the left */
#define X_RIGHT 0xC8
#define STEP    4
#define JUMP_LEFT 8             /* a jump stays between these */
#define JUMP_RIGHT 0xD0

extern record_t record[2];

/* moves.c. An action is the original's number: below 0x80 a blow, 0x80 and up a move of
 * the record's table, 0xFF to stand. */
void act(uint8_t who, uint8_t action);
uint8_t go_on(uint8_t who);     /* the next pass of doing[who]. 1: the player is free again */
void stand(uint8_t who);

/* input.c */
uint8_t read_action(void);      /* the number of an entry in the player's actions, or NOBODY */
void first_keys(void);          /* the keys of the original */
void ask_keys(void);

/* mind.c */
void think(void);               /* what the opponent does in this pass */

/* hits.c */
void face(void);
void find_hit(void);
void thing_step(void);
void thing_throw(uint8_t blow, uint8_t y, uint8_t spin);

#endif
