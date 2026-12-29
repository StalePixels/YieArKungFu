/* The opponent: when he does something new, and what. */
#include "rules/inside.h"

#define APPROACH 0x80
#define WALK_EVERY 5            /* each fifth decision is to walk */

void think(void)
{
    const record_t *r = record + ENEMY;
    uint8_t action, n;

    if (doing[ENEMY]) {
        go_on(ENEMY);
        return;
    }
    if (--mind_wait)
        return;
    mind_wait = mind_pace;
    n = rnd();
    if (is_far)
        action = r->actions[r->near_count + n % r->far_count];
    else
        action = r->actions[n % r->near_count];
    if (!--mind_walk) {
        mind_walk = WALK_EVERY;
        action = APPROACH;
    }
    act(ENEMY, action);
}
