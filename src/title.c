/* title.c — act 0, the title: BIT's name in blocks, BIT, and beneath them
 * "A Love Story..." (the ROM's lower-case font, for the once)
 */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "term.h"
#include "bit.h"

/* "A Love Story..." in the lower-case set's screen codes */
static const unsigned char line[15] = {65, 32, 76, 15, 22, 5, 32, 83, 20, 15, 18, 25, 46, 46, 46};

void act0_title(void) {
    unsigned char i, lv;
    unsigned int t;
    act_clear();
    pal_show(0);
    spal_load(SPAL_BIT_AT);
    spal_show(0);
    term_big("BIT", 1, 20, 6, 14);
    far_copy(FONT_LIN, 0x2D800UL, 0x800);       /* the lower-case set, for the line */
    spr_setup(BIT_SPR, 1);
    stand(BIT_SPR, SPR_BIT_IDLE, 160, 158);
    for (lv = 0; lv <= 16; lv++) {
        pal_show(lv);
        spal_show(lv);
        if (wait(4)) goto out;
    }
    if (pose(BIT_SPR, SPR_BIT_IDLE, 160, 158, 60)) goto out;
    /* the line, a letter at a time */
    for (i = 0; i < 15; i++) {
        scr_putc((unsigned char)(13 + i), 22, line[i], 15);
        if (pose(BIT_SPR, SPR_BIT_IDLE, 160, 158, line[i] == 32 ? 12 : 7)) goto out;
    }
    if (pose(BIT_SPR, SPR_BIT_IDLE, 160, 158, 70)) goto out;
    for (t = 0; t < 6; t++) {                   /* a wave to us */
        stand(BIT_SPR, (t & 1) ? SPR_BIT_WAVE2 : SPR_BIT_WAVE1, 160, 158);
        if (wait(9)) goto out;
    }
    if (pose(BIT_SPR, SPR_BIT_HAPPY, 160, 158, 60)) goto out;
    if (pose(BIT_SPR, SPR_BIT_IDLE, 160, 158, 80)) goto out;
    fade_out(4);
out:
    spr_all_off();
    far_copy(FONT_LIN, 0x2D000UL, 0x800);       /* the capitals again */
}
