/* The sounds. The original makes them with the beeper, and stands still for each.
 *
 * The three noises are samples here, made once at the start from the numbers in docs/map.md,
 * and the zxnDMA sends them to the DACs while the game goes on. The tunes play while nothing
 * moves, so the CPU plays them, at 14 MHz with the interrupts off. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game/game.h"
#include "rules/rules.h"

/* ---- Noises ---- */

/* A noise goes through bytes of the 48K ROM from address 0. Bit 4 of each is the speaker, for
 * 77 + 16 * n - 5 T-states, and n goes up or down by a step. */
typedef struct {
    uint8_t count, first, step;
    uint16_t length;                    /* samples */
} noise_t;

#define SAMPLE     224                  /* T-states of the original in a sample */
#define PRESCALER  56                   /* the same time for the zxnDMA: 875 kHz / 56 */
#define LOW        0x50
#define HIGH       0xB0
#define DAC        0xDF                 /* A and D: both sides */
#define SAMPLES    SP_PTR(0x4000)       /* the start-up has finished with these 6K. MMU2 stays as it is in a fight */

static const noise_t noises[3] = { { 100, 1, 2, 747 }, { 200, 1, 1, 1501 }, { 100, 0xFF, 0xFE, 1147 } };
const uint8_t *noise_at[3];             /* a test reads it */

/* Each sample is the mean of the speaker over its time. */
static void noise_make(uint8_t *to, const noise_t *n)
{
    const uint8_t *rom = SP_PTR(0);
    uint8_t *end = to + n->length - 1;
    uint8_t count, wait = n->first;
    uint16_t left = SAMPLE, time, part;
    uint16_t sum = 0;                   /* T-states with the speaker on */

    for (count = n->count; count; --count) {
        time = 72 + 16U * wait;
        while (time) {
            part = time < left ? time : left;
            if (*rom & 0x10)
                sum += part;
            time -= part;
            left -= part;
            if (!left) {
                if (to != end)
                    *to++ = LOW + (uint8_t)((sum * (HIGH - LOW)) / SAMPLE);
                left = SAMPLE;
                sum = 0;
            }
        }
        wait += n->step;
        ++rom;
    }
    while (to != end)
        *to++ = LOW;
    *to = LOW;
}

void sounds_first(void)
{
    uint8_t n;
    uint8_t *to = SAMPLES;

    for (n = 0; n != 3; ++n) {
        noise_make(to, noises + n);
        noise_at[n] = to;
        to += noises[n].length;
    }
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x08);     /* the DACs */
    IO_DF = LOW;
}

/* Sends samples to a port at the rate of the prescaler, in burst mode, from an address that is
 * always mapped. This works on every core. */
static void samples_send(const uint8_t *from, uint16_t length)
{
    static uint8_t program[] = {
        0x83, 0xC3,                     /* off, reset */
        0x7D, 0, 0, 0, 0,               /* WR0: from A to B, the address and the length */
        0x54, 0x02,                     /* WR1: A is memory and counts up */
        0x68, 0x22, PRESCALER,          /* WR2: B is a port and stays */
        0xCD, DAC, 0,                   /* WR4: burst mode */
        0x82,                           /* WR5: stop at the end */
        0xCF, 0x87                      /* load, go */
    };
    uint8_t n;

    program[3] = (uint8_t)(uint16_t)from;
    program[4] = (uint8_t)((uint16_t)from >> 8);
    program[5] = (uint8_t)length;
    program[6] = (uint8_t)(length >> 8);
    for (n = 0; n != sizeof(program); ++n)
        IO_DMA = program[n];
}

/* The reset also takes back the speed of the samples. Without it, a copy that comes later goes
 * at 15625 bytes in a second. */
uint8_t noise_stops;                    /* a test sees when a page begins */

void noise_stop(void)
{
    ++noise_stops;
    IO_DMA = 0x83;
    IO_DMA = 0xC3;
}

void play_noise(uint8_t n)
{
    static const int16_t times[3] = { 2612, 5250, 4012 };

    time_wait();                        /* one after the other, as in the original */
    samples_send(noise_at[n - 1], noises[n - 1].length);
    work += times[n - 1];
}

/* ---- Tunes ---- */

#define PLAYER_SPEED 2  /* 14 MHz: no wait states, and 4 of its T-states are 1 of the original's */
#define FAST   3        /* 28 MHz */
#define CALL   4        /* the silence between two calls of the ROM's BEEPER, about 330 T-states with our own calls */

/* A time of the original's T-states as a count of the player: 26 of its own T-states for
 * each, and 74 for the rest of the loop. */
#define COUNT(t) ((uint16_t)(((uint32_t)(t) - 18) * 2 / 13))

/* Plays halves of waves: the time of each as a count, and how many. */
static void waves(uint16_t count, uint16_t many) __naked __z88dk_callee
{
    (void)count;
    (void)many;
__asm
    pop de
    pop hl
    pop bc
    push de
    ld a,0x10
wave_half:
    out (0xFE),a
    xor a,0x10
    ld e,l
    ld d,h
    ex af,af
wave_count:
    dec de
    ld a,e
    or a,d
    jr nz,wave_count
    ex af,af
    dec bc
    inc b
    djnz wave_half              ; b is not 0
    inc c
    dec c
    jr nz,wave_half
    xor a,a
    out (0xFE),a
    ret
__endasm;
}

/* Silence, in units of 64 T-states of the original: 256 of the player's own. */
static void silence(uint16_t units) __naked __z88dk_fastcall
{
    (void)units;
__asm
silence_unit:
    ld b,17                     ; 13 for each, and 33 for the rest
silence_wait:
    djnz silence_wait
    dec hl
    ld a,h
    or a,l
    jr nz,silence_unit
    ret
__endasm;
}

/* A tune: how many notes, then 4 bytes for each. A pitch, 2 bytes, as the ROM's BEEPER takes
 * it, the number of waves less a half, and how many times. Each time is the pitch and then the one an
 * octave below it. After a note the original waits for an interrupt. */
void play_tune(uint8_t n)
{
    static const uint16_t tunes[3] = { 0x7274, 0x72AD, 0x72E6 };
    static uint8_t note[4];
    uint16_t at = tunes[n], pitch, high, low;
    uint8_t notes = orig_byte(at++), times;
    /* The first tune starts in the middle of a frame, after the fighters are drawn. */
    uint16_t phase = n ? 0 : 575;

    time_wait();
    intrinsic_di();
    ZXN_WRITE_REG(REG_TURBO_MODE, PLAYER_SPEED);
    for (; notes; --notes) {
        orig_copy(note, at, 4);
        at += 4;
        pitch = note[0] | (uint16_t)note[1] << 8;
        high = COUNT(4 * pitch + 120);
        low = COUNT(4 * (2 * pitch + 15) + 120);
        for (times = note[3]; times; --times) {
            waves(high, 2 * note[2] + 1);
            silence(CALL);
            waves(low, 2 * note[2] + 1);
            silence(CALL);
        }
        /* the time of both, with 658 T-states between them */
        phase += note[3] * (uint16_t)(((uint32_t)(2 * note[2] + 1) * (12 * pitch + 301) + 658) >> 6);
        phase %= FIFTIETH;
        silence(FIFTIETH - phase);
        phase = 0;
    }
    ZXN_WRITE_REG(REG_TURBO_MODE, FAST);
    intrinsic_ei();
    intrinsic_nop();
    time_now();
}
