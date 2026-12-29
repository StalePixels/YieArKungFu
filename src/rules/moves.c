/* What a fighter does, one pass at a time. */
#include "rules/inside.h"

/* The moves of the original, by the address of the routine that its tables name. */
enum {
    M_NONE, M_LEFT, M_RIGHT, M_LEAP, M_REACH, M_LEAP_HIGH, M_REACH_UP, M_JUMP_LEFT, M_JUMP_RIGHT, M_JUMP, M_CROUCH,
    M_FLY, M_FAN, M_STAR_LOW, M_STAR_HIGH
};

static const struct {
    uint16_t address;
    uint8_t move;
} moves[] = {
    { 0xEC0C, M_LEFT }, { 0xECA4, M_RIGHT }, { 0xEAA4, M_LEAP }, { 0xEADE, M_REACH }, { 0xEAF2, M_LEAP_HIGH },
    { 0xEB3D, M_REACH_UP }, { 0xEB6F, M_JUMP_LEFT }, { 0xEB8F, M_JUMP_RIGHT }, { 0xEB88, M_JUMP }, { 0xEB51, M_CROUCH },
    { 0xF0D4, M_FLY }, { 0xF139, M_FAN }, { 0xF241, M_STAR_LOW }, { 0xF25D, M_STAR_HIGH },
};

#define ARC 0xEDC5              /* 14 heights of a jump */

/* A step of a walk. The two frames of it take turns. */
static void walk(uint8_t who, uint8_t dx)
{
    fighter_t *f = fighter + who;

    f->x += dx;
    f->frame ^= 1;
    if (who == PLAYER)
        held = NOBODY;          /* so that a held stick goes on */
}

static void walk_left(uint8_t who)
{
    if (fighter[who].x >= X_LEFT)
        walk(who, (uint8_t)-STEP);
}

static void walk_right(uint8_t who)
{
    if (fighter[who].x < X_RIGHT)
        walk(who, STEP);
}

/* The step into a blow. stand() takes it back. */
static void lunge(fighter_t *f)
{
    f->old_x = f->x;
    if (f->flags & F_LEFT) {
        if (f->x < X_LEFT)
            return;
        f->x -= STEP;
    } else {
        if (f->x >= X_RIGHT)
            return;
        f->x += STEP;
    }
    f->flags |= F_MOVED;
}

void stand(uint8_t who)
{
    fighter_t *f = fighter + who;

    if (f->flags & F_MOVED)
        f->x = f->old_x;
    f->flags &= ~F_MOVED;
    f->frame = 0;
    f->y = Y_GROUND;
    doing[who] = DO_NOTHING;
}

static void go(uint8_t who, uint8_t what, uint8_t passes)
{
    doing[who] = what;
    timer[who] = passes;
}

/* ---- An opponent walks up to the player, or away from him ---- */

static void near_left(void)
{
    walk_left(ENEMY);
    doing[ENEMY] = DO_NOTHING;
}

static void near_right(void)
{
    walk_right(ENEMY);
    doing[ENEMY] = DO_NOTHING;
}

/* He is too near. At the end of the screen he goes the other way. */
static void back_left(void)
{
    if (distance >= 0x10) {
        near_left();
    } else if (fighter[ENEMY].x >= X_LEFT) {
        walk(ENEMY, (uint8_t)-STEP);
        doing[ENEMY] = DO_BACK_LEFT;
    } else {
        walk(ENEMY, STEP);
        doing[ENEMY] = DO_BACK_RIGHT;
    }
}

static void back_right(void)
{
    if (distance >= 0x10) {
        near_right();
    } else if (fighter[ENEMY].x >= X_RIGHT) {
        walk(ENEMY, (uint8_t)-STEP);
        doing[ENEMY] = DO_BACK_LEFT;
    } else {
        walk(ENEMY, STEP);
        doing[ENEMY] = DO_BACK_RIGHT;
    }
}

static void come_left(void)
{
    if (distance >= 0x2C) {
        walk_left(ENEMY);
        doing[ENEMY] = DO_NEAR_LEFT;
    } else if (distance < 0x14)
        back_right();
    else
        near_left();
}

static void come_right(void)
{
    noise[ENEMY] = 0;
    if (distance >= 0x2C) {
        walk_right(ENEMY);
        doing[ENEMY] = DO_NEAR_RIGHT;
    } else if (distance < 0x14)
        back_left();
    else
        near_right();
}

static void approach(void)
{
    noise[ENEMY] = 0;
    if (fighter[ENEMY].flags & F_LEFT)
        come_left();
    else
        come_right();
}

/* ---- Jumps and flights ---- */

/* Moves on by dx, or stays when that is outside. */
static uint8_t glide(fighter_t *f)
{
    uint8_t x = f->x + f->dx;

    if (x < JUMP_LEFT || x >= JUMP_RIGHT)
        return 0;
    f->x = x;
    return 1;
}

static void jump(uint8_t who, uint8_t dx)
{
    fighter_t *f = fighter + who;

    f->dx = dx;
    noise[who] = 3;
    f->frame = 0x14;
    glide(f);
    f->arc_left = 15;
    f->arc = 0;
    doing[who] = DO_JUMP;
}

/* The end of a jump, or a jump into the player's own back, which is none. */
static void land(uint8_t who)
{
    fighter[who].frame = 0;
    go(who, DO_STAND, 1);
}

static void fly_end(void)
{
    fighter_t *f = fighter + ENEMY;

    f->flags &= ~F_ATTACK;
    enemy_fixed = 0;
    f->frame = 0;
    doing[ENEMY] = DO_NOTHING;
}

/* ---- The two ways in ---- */

/* A blow with a step into it. */
static void strike(uint8_t who, uint8_t frame)
{
    fighter_t *f = fighter + who;

    f->flags |= F_ATTACK;
    f->frame = frame;
    lunge(f);
    go(who, DO_STAND, 3);
}

static void throw(uint8_t frame, uint8_t blow, uint8_t y, uint8_t spin, uint8_t passes)
{
    if (thing.spin) {           /* the last one is still in the air */
        approach();
        return;
    }
    fighter[ENEMY].frame = frame;
    thing_throw(blow, y, spin);
    noise[ENEMY] = 3;
    go(ENEMY, DO_STAND, passes);
}

static void move(uint8_t who, uint8_t what)
{
    fighter_t *f = fighter + who;

    switch (what) {
    case M_LEFT:
        if (who == PLAYER) {
            noise[PLAYER] = 0;
            walk_left(PLAYER);
        } else
            approach();
        break;
    case M_RIGHT:
        if (who == PLAYER) {
            noise[PLAYER] = 0;
            walk_right(PLAYER);
        } else
            come_right();
        break;
    case M_LEAP:
        f->y = Y_GROUND + 8;
        strike(who, 4);
        break;
    case M_REACH:
        strike(who, 5);
        break;
    case M_LEAP_HIGH:           /* the blow comes in the next pass */
        f->frame = 6;
        f->y = Y_GROUND + 8;
        lunge(f);
        doing[who] = DO_LEAP;
        break;
    case M_REACH_UP:
        strike(who, 0x13);
        break;
    case M_JUMP_LEFT:
        /* An opponent has these two as forward and back. */
        if (who == ENEMY && !(f->flags & F_LEFT))
            jump(who, 8);
        else if (f->flags & F_LEFT)
            jump(who, (uint8_t)-8);
        else
            land(who);
        break;
    case M_JUMP_RIGHT:
        if (f->flags & F_LEFT)
            land(who);
        else
            jump(who, 8);
        break;
    case M_JUMP:
        jump(who, 0);
        break;
    case M_CROUCH:
        f->frame = 0x15;
        doing[who] = DO_CROUCH;
        break;
    case M_FLY:
        noise[who] = 3;
        f->frame = 5;
        f->flags |= F_ATTACK;
        f->x &= 0xF8;
        enemy_fixed = 0xFF;
        f->dx = f->flags & F_LEFT ? (uint8_t)-8 : 8;
        go(who, DO_FLY, 0x28);
        break;
    case M_FAN:
        throw(5, 0x27, 0x13, 0xFF, 3);
        break;
    case M_STAR_LOW:
        throw(5, 0x47, 0x11, 0x11, 4);
        break;
    case M_STAR_HIGH:
        throw(7, 0x17, 0x15, 0x11, 4);
        break;
    }
}

void act(uint8_t who, uint8_t action)
{
    fighter_t *f = fighter + who;
    uint16_t address;
    uint8_t n;

    if (action == 0xFF) {
        stand(who);
        return;
    }
    noise[who] = 1;
    if (!(action & 0x80)) {
        lunge(f);
        f->flags |= F_ATTACK;
        f->frame = (action & 0x3F) + 3;
        go(who, DO_BLOW, who == PLAYER ? 3 : blow_length);
        return;
    }
    orig_copy(&address, record[who].routines + ((action & 0x3F) << 1), 2);
    for (n = 0; n != sizeof(moves) / sizeof(moves[0]); ++n)
        if (moves[n].address == address) {
            move(who, moves[n].move);
            return;
        }
}

uint8_t go_on(uint8_t who)
{
    fighter_t *f = fighter + who;
    uint8_t action;

    switch (doing[who]) {
    case DO_BLOW:
        if (--timer[who])
            break;
        f->flags &= ~F_ATTACK;
        if (who == PLAYER) {
            /* He keeps the pose while the stick stays. */
            doing[who] = DO_NOTHING;
            return 1;
        }
        stand(who);
        break;
    case DO_STAND:
        if (--timer[who])
            break;
        stand(who);
        f->flags &= ~F_ATTACK;
        break;
    case DO_LEAP:
        f->flags |= F_ATTACK;
        f->y = Y_GROUND + 16;
        go(who, DO_LEAP_TOP, 3);
        break;
    case DO_LEAP_TOP:
        if (--timer[who])
            break;
        f->flags &= ~F_ATTACK;
        f->y = Y_GROUND + 8;
        go(who, DO_STAND, 1);
        break;
    case DO_JUMP:
        glide(f);
        if (--f->arc_left)
            f->y = orig_byte(ARC + f->arc++);
        else
            land(who);
        break;
    case DO_CROUCH:
        action = read_action();
        if (action != held) {
            held = action;
            stand(who);
        }
        break;
    case DO_NEAR_LEFT:
        come_left();
        break;
    case DO_NEAR_RIGHT:
        come_right();
        break;
    case DO_BACK_LEFT:
        back_left();
        break;
    case DO_BACK_RIGHT:
        back_right();
        break;
    case DO_FLY:
        if (!glide(f) || !--timer[who])
            fly_end();
        break;
    }
    return 0;
}
