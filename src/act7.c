/* act7.c — act 7, SCRATCH: the world falls away, and the cursor comes for BIT
 *
 * Technique: palette fade and dissolve. The characters' palette is faded
 * down entry by entry while the sprites' stays bright, so only BIT and NOTE
 * are lit. Then the world dissolves: the pixels of the files' and the
 * floor's characters are cleared one at a time in the order of a 12-bit
 * LFSR (every byte once, none twice, in a scattered order), so every file
 * on the map crumbles at once. What comes for BIT is the drive's head,
 * its pad BASIC's cursor, blinking as at the READY prompt, red between
 * blinks: the head that erases.
 */
#include <dma.h>
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "bit.h"
#include "map.h"

/* (BIT in front: the lower sprite; NOTE steps in front of it, so here NOTE
   takes sprite 0) */
#define NOTE7 0
#define BIT7  1
#define CUR7  2
#define BIT_X 160
#define BIT_Y 120

static unsigned int lfsr = 1;
static unsigned int dissolved;
#define DISSOLVE_BYTES 0x900U             /* the live faces, the landing set, the floor: $50000-$508FF */

/* n more pixels cleared */
static void dissolve(unsigned char n) {
    unsigned int b;
    while (n) {
        b = lfsr & 1;
        lfsr >>= 1;
        if (b) lfsr ^= 0x0E08;            /* x^12 + x^11 + x^10 + x^4 + 1: 4095 states */
        if (lfsr <= DISSOLVE_BYTES) {
            dma_fill_far(TILE_LIN + lfsr - 1, 1, 0);
            dissolved++;
            n--;
        }
        if (lfsr == 1) {                  /* (round once: the last few) */
            dissolved = DISSOLVE_BYTES;
            return;
        }
    }
}

static unsigned char cur_blink(signed int y, unsigned char solid) {
    spr_frame(CUR7, (solid || (frame_no & 31) < 16) ? SPR_HEAD_CUR : SPR_HEAD_ERASE);
    spr_at(CUR7, BIT_X - 16, y);
    return 0;
}

void act7_scratch(void) {
    unsigned char i, j, lv;
    unsigned int t;
    signed int nx = 64, cy = -40;
    act_clear();
    map_open();
    spal_load(SPAL_BIT_AT);
    spal_slot(NOTE7, SPAL_NOTE_AT);
    spal_slot(CUR7, SPAL_BIT_AT);
    spr_setup(NOTE7, 1);
    spr_setup(BIT7, 1);
    spr_setup(CUR7, 1);
    for (j = 0; j < MAP_H; j++)
        for (i = 0; i < MAP_W; i++)
            map_set(i, j, (unsigned char)(S_FILE + (frame_rand() & 3)));
    blocks_free = 0;
    map_count();
    map_faces(TF_IDLE);
    pal_show(0);
    spal_show(0);
    stand(BIT7, SPR_BIT_SAD, BIT_X, BIT_Y);
    stand(NOTE7, SPR_NOTE_IDLE, nx, BIT_Y);
    fade_in(3);
    if (wait(60)) return;

    /* the lights go down on the files; BIT and NOTE stay lit */
    music_play(TUNE_ALONE);
    for (lv = 16; lv > 5; lv--) {
        pal_show(lv);
        if (wait(8)) return;
    }
    map_faces(TF_SHUT);
    if (wait(40)) return;

    /* the world crumbles */
    lfsr = 1;
    dissolved = 0;
    for (t = 0; dissolved < DISSOLVE_BYTES && t < 400; t++) {
        dissolve((unsigned char)(t < 60 ? 6 : 14));
        if (t == 120) stand(BIT7, SPR_BIT_LOOKL, BIT_X, BIT_Y);
        frame();
        if (ABORTED) return;
    }
    scr_fill(32, 0);                          /* (the dust gone: nothing but the dark) */
    if (wait(30)) return;

    /* NOTE comes to BIT; they hold on */
    stand(NOTE7, SPR_NOTE_HOLD, nx, BIT_Y);
    while (nx < BIT_X - 26) {
        nx++;
        stand(NOTE7, SPR_NOTE_HOLD, nx, BIT_Y - (signed int)((nx >> 2) & 1));
        if (wait(1)) return;
    }
    stand(BIT7, SPR_BIT_HOLD, BIT_X, BIT_Y);
    if (wait(80)) return;

    /* the head comes down, the cursor blinking on its pad */
    for (t = 0; cy < BIT_Y - 100; t++) {
        if (!(t & 1)) cy++;
        cur_blink(cy, 0);
        if (t == 60) stand(BIT7, SPR_BIT_LOOKU, BIT_X, BIT_Y);
        if (t == 140) stand(BIT7, SPR_BIT_SCARED, BIT_X, BIT_Y);
        if (t == 150) stand(NOTE7, SPR_NOTE_SCARED, nx, BIT_Y);
        if ((frame_no & 31) == 0) sfx(1, 0x10, 0x1100, 0x08, 0x00, 2);   /* (its blink: a tick) */
        frame();
        if (ABORTED) return;
    }
    stand(BIT7, SPR_BIT_ARMSUP, BIT_X, BIT_Y);
    for (t = 0; t < 60; t++) {
        cur_blink(cy, 0);
        frame();
        if (ABORTED) return;
    }

    /* NOTE steps in front of BIT, its arm up: no */
    for (t = 0; t < 26; t++) {
        nx++;
        stand(NOTE7, SPR_NOTE_SCARED, nx, BIT_Y - (signed int)(t < 13 ? t : 26 - t));
        cur_blink(cy, 0);
        if (wait(1)) return;
    }
    stand(NOTE7, SPR_NOTE_WAVE, nx, BIT_Y);
    stand(BIT7, SPR_BIT_SCARED, BIT_X, BIT_Y);
    sfx(2, 0x10, 0x2600, 0x0A, 0x00, 6);
    /* the cursor stops blinking: it's thinking */
    for (t = 0; t < 150; t++) {
        cur_blink(cy, 1);
        if (wait(1)) return;
    }
    /* and it goes back up */
    for (t = 0; cy > -40; t++) {
        cy -= (t > 40) ? (signed int)2 : (signed int)(t & 1);
        cur_blink(cy, 0);
        if (t == 30) stand(BIT7, SPR_BIT_LOOKU, BIT_X, BIT_Y);
        frame();
        if (ABORTED) return;
    }
    spr_off(CUR7);
    stand(NOTE7, SPR_NOTE_HAPPY, nx, BIT_Y);
    stand(BIT7, SPR_BIT_HAPPY, BIT_X, BIT_Y);
    if (wait(80)) return;
    music_stop();
    fade_out(4);
    spr_all_off();
}
