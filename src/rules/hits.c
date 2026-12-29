/* Who hits whom, and the things in the air. */
#include "rules/inside.h"

/* A record has 8 bytes for each frame. For the three heights of a blow, the low one
 * last: two ranges of the distance where the body is. Then, in byte 6, the height of the
 * frame's own blow in bits 5 and 6 and the heights that it stops in bits 0 to 3, and in
 * byte 7 how far the blow reaches. */
static uint8_t boxes[2][8];

/* The two ranges, as the original has them in its registers. */
static uint8_t from1, to1, from2, to2;

static void ranges(const uint8_t *box, uint8_t height)
{
    uint8_t at = 4 - (height & 6);

    from1 = ((box[at] & 0x0F) << 2);
    to1 = (box[at] >> 4 << 2) + 1;
    from2 = ((box[at + 1] & 0x0F) << 2);
    to2 = (box[at + 1] >> 4 << 2) + 1;
}

static uint8_t inside(uint8_t n)
{
    return (n >= from1 && n < to1) || (n >= from2 && n < to2);
}

/* They turn to each other. */
void face(void)
{
    fighter_t *p = fighter + PLAYER, *e = fighter + ENEMY;

    if (e->x > p->x) {
        distance = e->x - p->x;
        p->flags &= ~F_LEFT;
        if (!enemy_fixed)
            e->flags |= F_LEFT;
    } else if (e->x < p->x) {
        distance = p->x - e->x;
        p->flags |= F_LEFT;
        if (!enemy_fixed)
            e->flags &= ~F_LEFT;
    } else
        distance = 0;
    is_far = distance >= 0x40;
}

/* Where the mark goes: in front of the one who hits, as far as he reaches. */
static void mark(const fighter_t *f, uint8_t reach, uint8_t blow)
{
    if (f->flags & F_LEFT)
        hit_x = ((uint8_t)(f->x - reach) >> 3) + 1;
    else
        hit_x = ((uint8_t)(f->x + reach + 4) >> 3) + 4;
    hit_y = 0x15 - (blow >> 4 & 6);
}

void find_hit(void)
{
    fighter_t *p = fighter + PLAYER, *e = fighter + ENEMY;
    uint8_t mine, his, height, n;

    orig_copy(boxes[PLAYER], record[PLAYER].boxes + ((uint16_t)p->frame << 3), 8);
    orig_copy(boxes[ENEMY], record[ENEMY].boxes + ((uint16_t)e->frame << 3), 8);
    mine = boxes[PLAYER][6];

    if (thing.spin) {
        height = thing.blow >> 4;
        if (height && !(height & mine & 0x0F)) {
            /* A fault of the original: at every height, it looks at the lowest ranges. */
            ranges(boxes[PLAYER], 0);
            n = (uint8_t)(thing.x << 3);
            if (n >= p->x)
                n -= p->x;
            else
                n = 0x20 - (uint8_t)(n - p->x);
            if (inside(n)) {
                thing.spin = 0;
                hit = 3;
                noise[PLAYER] = 2;
                hit_x = thing.x + 1;
                hit_y = thing.y;
                return;
            }
        }
    }

    his = boxes[ENEMY][6];
    height = his >> 4;
    if (height && !(height & mine & 0x0F)) {
        ranges(boxes[PLAYER], height);
        if (inside(distance - boxes[ENEMY][7]) && e->flags & F_ATTACK) {
            hit = 2;
            noise[PLAYER] = 2;
            mark(e, boxes[ENEMY][7], his);
            return;
        }
        /* A fault of the original: the second range is now where it looks for the blows. */
        mine = to2;
        his = from2;
    }
    height = mine >> 4;
    if (height && !(height & his & 0x0F)) {
        ranges(boxes[ENEMY], height);
        if (inside(distance - boxes[PLAYER][7]) && p->flags & F_ATTACK) {
            hit = 1;
            noise[ENEMY] = 2;
            mark(p, boxes[PLAYER][7], mine);
            return;
        }
    }
    hit = 0;
}

/* ---- Stars and fans ---- */

#define FAN_WAY  0xF1FC         /* the lines that a fan flies along. Bit 7: it comes back */
#define THING_RIGHT 31          /* the first column where there is none */

void thing_throw(uint8_t blow, uint8_t y, uint8_t spin)
{
    const fighter_t *f = fighter + ENEMY;

    thing.left = f->flags & F_LEFT;
    thing.x = (uint8_t)(f->x + (thing.left ? 8 : 0x20)) >> 3;
    thing.y = y;
    thing.blow = blow;
    thing.spin = spin;
    thing.step = 0;
}

/* The picture of a star changes each time that it is drawn, twice in a pass. */
static void turn_thing(void)
{
    if (thing.spin == 0xFF)
        return;
    --thing.spin;
    if (!(thing.spin & 0x0F))
        thing.spin = ((thing.spin & 0xF0) ^ 0x30) | 2;
}

void thing_step(void)
{
    uint8_t way;

    if (!thing.spin)
        return;
    turn_thing();
    /* A star keeps its line. */
    way = thing.spin == 0xFF ? orig_byte(FAN_WAY + thing.step) : thing.y;
    if (!(way & 0x80) == !thing.left)
        ++thing.x;
    else
        --thing.x;
    if (!thing.x || thing.x >= THING_RIGHT) {
        thing.spin = 0;
        return;
    }
    thing.y = way & 0x7F;
    ++thing.step;
    turn_thing();
}
