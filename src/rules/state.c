/* The state of the rules. It is in main memory, for the pictures and the tests. */
#include "rules/rules.h"

fighter_t fighter[2];
uint8_t doing[2], timer[2], then[2];
thing_t thing;
uint8_t distance, is_far, enemy_fixed;
uint8_t kicks, space_held, held;
uint8_t mind_wait = 1, mind_pace = 1, mind_walk = 5, blow_length;
uint8_t energy[2];
uint8_t hit, hit_x, hit_y;
uint8_t noise[2];
uint8_t quit;

game_t game[2];
uint8_t players = 1, turn;
uint8_t next_life[2] = { 2, 2 };
uint8_t best[7];
uint8_t controls;
uint8_t own_keys[18];
