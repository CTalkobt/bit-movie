/* act2.c — act 2, THE PLATTER: inside the drive, BIT is written
 *
 * Technique: palette cycling. The picture (tools/pictures.py) is still: its
 * disk is drawn in palette entries by angle, 64 round it in each of three
 * groups (the surface, the surface in the light, BIT's track). Each frame
 * the colours turn one entry round, and the disk spins without a pixel
 * moving. The head writes BIT's track by lighting the entry under it; the
 * turning carries the light round until the ring is whole.
 */
#include <dma.h>
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"

#define GROUP 64
static unsigned char base_r[GROUP * 2], base_g[GROUP * 2], base_b[GROUP * 2];
static unsigned char trk_r[GROUP], trk_g[GROUP], trk_b[GROUP];
static unsigned char phase, level = 16;

/* the moving groups' colours at this phase, shown */
static void turn(void) {
    unsigned char a, s;
    for (a = 0; a < GROUP; a++) {
        s = (unsigned char)((a - phase) & (GROUP - 1));
        pal_r[64 + a] = base_r[s];
        pal_g[64 + a] = base_g[s];
        pal_b[64 + a] = base_b[s];
        pal_r[128 + a] = base_r[GROUP + s];
        pal_g[128 + a] = base_g[GROUP + s];
        pal_b[128 + a] = base_b[GROUP + s];
        pal_r[192 + a] = trk_r[s];
        pal_g[192 + a] = trk_g[s];
        pal_b[192 + a] = trk_b[s];
    }
    pal_range(64, 192, level);
}

/* a frame of the spinning disk; 1 when cut short */
static unsigned char spin(void) {
    phase++;
    turn();
    frame();
    return ABORTED;
}

static unsigned char spin_for(unsigned int n) {
    while (n--)
        if (spin()) return 1;
    return 0;
}

#define HEAD_Y  (PLATTER_RAIL_Y - 20)

void act2_platter(void) {
    unsigned char i, s;
    signed int x;
    unsigned int t;
    act_clear();
    far_copy(PIC_LIN, PLATTER_AT, PLATTER_LEN);
    pal_load(PLATTER_PAL_AT, 0, 256);
    for (i = 0; i < GROUP * 2; i++) {
        base_r[i] = pal_r[64 + i];
        base_g[i] = pal_g[64 + i];
        base_b[i] = pal_b[64 + i];
    }
    for (i = 0; i < GROUP; i++) {
        trk_r[i] = pal_r[192];
        trk_g[i] = pal_g[192];
        trk_b[i] = pal_b[192];
    }
    pal_show(0);
    pic_show();
    spal_load(SPAL_BIT_AT);
    spal_show(16);
    sfx_drive(1);
    music_play(TUNE_PLATTER);

    /* the lights come up on the spinning disk */
    for (level = 0; level < 16; level++) {
        pal_range(1, 63, level);
        if (spin() || spin()) return;
    }
    pal_range(1, 63, 16);
    if (spin_for(60)) return;

    /* the head slides in along its rail */
    spr_setup(0, 1);
    spr_frame(0, SPR_HEAD);
    x = 330;
    while (x > PLATTER_HEAD_X - 16) {
        x -= (x - (PLATTER_HEAD_X - 16)) / 10 + 1;
        spr_at(0, x, HEAD_Y);
        if (spin()) return;
    }
    if (spin_for(30)) return;

    /* writing: the entry under the head (angle 0) lit as the disk turns
       under it; a round and a little more */
    for (t = 0; t < GROUP + 24; t++) {
        s = (unsigned char)((0 - phase) & (GROUP - 1));
        trk_r[s] = 120;
        trk_g[s] = 220;
        trk_b[s] = 255;
        if (!(t & 1)) sfx(0, 0x40, 0x2000 + ((unsigned int)frame_rand() << 6), 0x00, 0x40, 1);
        spr_at(0, x + (signed int)(frame_rand() & 1), HEAD_Y);   /* (the head buzzing) */
        if (spin()) return;
    }
    spr_at(0, x, HEAD_Y);
    if (spin_for(20)) return;

    /* the head goes; the new ring glows, brighter and brighter */
    while (x < 330) {
        x += (x - (PLATTER_HEAD_X - 20)) / 8 + 1;
        spr_at(0, x, HEAD_Y);
        if (spin()) return;
    }
    spr_off(0);
    sfx_drive(0);
    for (t = 0; t < 60; t++) {
        s = (unsigned char)(t * 2);
        for (i = 0; i < GROUP; i++) {
            trk_r[i] = (unsigned char)(120 + (s > 135 ? 135 : s));
            trk_g[i] = (unsigned char)(220 + (s > 35 ? 35 : s));
            trk_b[i] = 255;
        }
        if (spin()) return;
    }

    /* the spark: up off the ring, towards us, and the white */
    spr_setup(1, 1);
    for (t = 0; t < 48; t++) {
        spr_frame(1, t < 12 ? SPR_SPARK1 : (t < 28 ? SPR_SPARK2 : SPR_SPARK3));
        spr_at(1, PLATTER_CX - 16, (signed int)(PLATTER_CY + 30) - (signed int)(t * 2));
        if (t == 0) sfx(1, 0x10, 0x1000, 0x09, 0x00, 30);
        sfx_freq(1, 0x1000 + t * 0x180);
        if (spin()) return;
    }
    music_stop();
    for (i = 1; i <= 16; i += 3) {
        pal_mix(i, 255, 255, 255);
        frame();
    }
    border(1);
    level = 16;
    spr_all_off();
    wait(6);
}
