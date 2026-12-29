/* The start-up, then the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "layer2/layer2.h"
#include "palette/palette.h"
#include "game/game.h"
#include "rules/rules.h"

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    z80_outp(0xFE, 0);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0x00);
    /* The card failed after the start-up: the red border says so. */
    if (sp_far8(load_all, PAGE_VIEW)) {
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
        for (;;)
            ;
    }
    sp_l2_hide();
    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_0);
    fighters_first();
    sounds_first();
    frame_time = sp_video_is_60hz() ? 910 : FIFTIETH;
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_isr);
    sp_far16(rules_run, SP_BANK16(BANK_RULES));
    for (;;)
        ;
}
