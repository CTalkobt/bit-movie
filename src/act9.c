/* act9.c — act 9, A NEW HOME: the empty disk again, and this time BIT
 * isn't alone
 *
 * Technique: all of them, gently. Act 3's picture with its palette changed
 * (the new disk is gold, not blue) and cycled (a glow that goes out from
 * the two of them across the grid to the horizon, by the lines' distance
 * groups), the stars twinkling by palette, and the sprites' animation.
 */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "bit.h"

#define BX (GRID_HOME_X + 12)
#define NX (GRID_HOME_X - 14)
#define GY (GRID_HOME_Y + 6)

static unsigned char lr[32], lg[32], lb[32];   /* the lines' colours, gold */
static unsigned char wave;                     /* the glow's distance (0-3 near to far), 0xFF none */

static void twinkle(void) {
    unsigned char i, v;
    for (i = 0; i < 8; i++) {
        v = (unsigned char)((frame_no + i * 37) & 63);
        v = v < 32 ? v : (unsigned char)(63 - v);
        pal_hw((unsigned char)(110 + i), (unsigned char)(130 + v * 3), (unsigned char)(120 + v * 3),
               (unsigned char)(90 + v * 4));
    }
}

/* the glow: the lines at distance group `wave' brighter */
static void glow(void) {
    unsigned char i, k;
    unsigned int boost;
    for (i = 0; i < 32; i++) {
        k = (unsigned char)(i >> 3);
        boost = 0;
        if (wave != 0xFF) {
            if (k == wave) boost = 90;
            else if (k + 1 == wave || k == wave + 1) boost = 35;
        }
        pal_r[64 + i] = (unsigned char)(lr[i] + boost > 255 ? 255 : lr[i] + boost);
        pal_g[64 + i] = (unsigned char)(lg[i] + boost > 255 ? 255 : lg[i] + boost);
        pal_b[64 + i] = (unsigned char)(lb[i] + boost / 2 > 255 ? 255 : lb[i] + boost / 2);
    }
    pal_range(64, 32, 16);
}

static unsigned char still(unsigned int n) {
    while (n--) {
        twinkle();
        frame();
        if (ABORTED) return 1;
    }
    return 0;
}

static void both(unsigned int b, unsigned int nimg, signed int by, signed int ny) {
    stand(BIT_SPR, b, BX, by);
    stand(NOTE_SPR, nimg, NX, ny);
}

static unsigned char hold(unsigned int b, unsigned int nimg, unsigned int n) {
    both(b, nimg, GY, GY);
    return still(n);
}

static const signed char arc[16] = {2, 6, 9, 12, 14, 15, 16, 16, 16, 15, 14, 12, 9, 6, 2, 0};

void act9_home(void) {
    unsigned char i, t, k;
    signed int y, hx, hy;
    act_clear();
    far_copy(PIC_LIN, GRID_AT, GRID_LEN);
    pal_load(GRID_PAL_AT, 0, 256);
    /* a gold disk: the lines' blue and red swapped, the sky warmer */
    for (i = 0; i < 32; i++) {
        lr[i] = pal_b[64 + i];
        lg[i] = (unsigned char)(pal_g[64 + i] - (pal_g[64 + i] >> 3));
        lb[i] = (unsigned char)(pal_r[64 + i] >> 1);
    }
    for (i = 1; i <= 40; i++) {
        t = pal_r[i];
        pal_r[i] = (unsigned char)(pal_b[i] / 2 + 10);
        pal_b[i] = (unsigned char)(t + 10);
    }
    pal_set(100, pal_r[41], pal_g[41], pal_b[41]);   /* (their sector: as the floor, until it lights) */
    pal_set(101, lr[7], lg[7], lb[7]);
    wave = 0xFF;
    for (i = 0; i < 32; i++) {
        pal_r[64 + i] = lr[i];
        pal_g[64 + i] = lg[i];
        pal_b[64 + i] = lb[i];
    }
    pic_show();
    spal_load(SPAL_BIT_AT);
    spal_slot(NOTE_SPR, SPAL_NOTE_AT);
    spr_setup(BIT_SPR, 1);
    spr_setup(NOTE_SPR, 1);
    spr_setup(2, 1);
    spr_setup(3, 1);
    spal_show(16);
    /* out of the white */
    for (t = 16; t > 0; t--) {
        pal_mix(t, 255, 255, 255);
        frame();
        if (ABORTED) return;
    }
    pal_show(16);
    music_play(TUNE_HOME);
    if (still(50)) return;

    /* the new drive's head comes and writes them: two sparks */
    spal_slot(4, SPAL_BIT_AT);
    spr_setup(4, 1);
    hx = 340;
    hy = 36;
    while (!head_step(&hx, &hy, (BX + NX) / 2, 36, 3)) {
        head_at(4, SPR_HEAD, hx, hy);
        if (still(1)) return;
    }
    for (t = 0; t < 50; t++) {
        head_at(4, (t & 2) ? SPR_HEAD_WRITE : SPR_HEAD, hx, hy);
        if (!(t & 1)) sfx(0, 0x10, 0x2400 + ((unsigned int)frame_rand() << 5), 0x00, 0x30, 1);
        if (still(1)) return;
    }
    head_at(4, SPR_HEAD, hx, hy);
    sfx(1, 0x10, 0x3000, 0x0A, 0x00, 40);
    for (y = 16; y < GY - 30; y += 2) {
        spr_frame(2, (y & 4) ? SPR_SPARK2 : SPR_SPARK1);
        spr_frame(3, (y & 4) ? SPR_SPARK1 : SPR_SPARK2);
        spr_at(2, BX - 16, y);
        spr_at(3, NX - 16, y - 6);
        twinkle();
        frame();
        if (ABORTED) return;
    }
    spr_off(2);
    spr_off(3);
    sfx(0, 0x10, 0x4000, 0x08, 0x00, 6);
    both(SPR_BIT_STRETCH, SPR_NOTE_SCARED, GY - 6, GY - 8);
    if (still(4)) return;
    both(SPR_BIT_SQUASH, SPR_NOTE_IDLE, GY, GY);
    if (still(8)) return;
    while (!head_step(&hx, &hy, 340, 20, 3)) {   /* (the head goes) */
        head_at(4, SPR_HEAD, hx, hy);
        both(SPR_BIT_LOOKU, SPR_NOTE_IDLE, GY, GY);
        if (still(1)) return;
    }
    spr_off(4);
    if (hold(SPR_BIT_IDLE, SPR_NOTE_IDLE, 40)) return;

    /* where are we? the same look round as the first time; but together */
    if (hold(SPR_BIT_LOOKL, SPR_NOTE_IDLE, 40)) return;
    if (hold(SPR_BIT_LOOKR, SPR_NOTE_BLINK, 6)) return;
    if (hold(SPR_BIT_LOOKR, SPR_NOTE_IDLE, 40)) return;
    if (hold(SPR_BIT_LOOKU, SPR_NOTE_IDLE, 50)) return;
    if (hold(SPR_BIT_LOOKL, SPR_NOTE_IDLE, 30)) return;     /* (at NOTE) */
    if (hold(SPR_BIT_HAPPY, SPR_NOTE_HAPPY, 30)) return;

    /* a hop together; the glow goes out from them to the horizon */
    for (k = 0; k < 2; k++) {
        both(SPR_BIT_SQUASH, SPR_NOTE_IDLE, GY, GY);
        if (still(5)) return;
        sfx(1, 0x10, 0x0E00, 0x05, 0x00, 4);
        for (t = 0; t < 16; t++) {
            y = (signed int)((arc[t] * 26) >> 4);
            both(t < 6 ? SPR_BIT_STRETCH : SPR_BIT_HAPPY, SPR_NOTE_HAPPY, GY - y, GY - y);
            twinkle();
            frame();
            if (ABORTED) return;
        }
        both(SPR_BIT_SQUASH, SPR_NOTE_HAPPY, GY, GY);
        for (wave = 0; wave < 5; wave++) {
            glow();
            if (still(8)) return;
        }
        wave = 0xFF;
        glow();
    }
    /* their sector lights up under them, and stays lit */
    sfx(0, 0x10, 0x2800, 0x0A, 0x00, 20);
    for (t = 0; t < 16; t++) {
        pal_hw(100, (unsigned char)(10 + t * 8), (unsigned char)(8 + t * 6), (unsigned char)(4 + t * 2));
        pal_hw(101, 255, (unsigned char)(150 + t * 6), (unsigned char)(60 + t * 4));
        if (still(1)) return;
    }
    /* a heart between them */
    spr_frame(2, SPR_HEART);
    sfx(2, 0x10, 0x2200, 0x0A, 0x00, 4);
    for (t = 0; t < 80; t++) {
        if (t < 50) spr_at(2, (BX + NX) / 2 - 16, GY - 60 - (signed int)(t / 3));
        if (t == 14) sfx(2, 0x10, 0x2B00, 0x0A, 0x00, 4);
        if (t == 50) spr_off(2);
        if (still(1)) return;
    }
    if (hold(SPR_BIT_IDLE, SPR_NOTE_IDLE, 100)) return;
    if (hold(SPR_BIT_BLINK, SPR_NOTE_BLINK, 6)) return;
    if (hold(SPR_BIT_HAPPY, SPR_NOTE_HAPPY, 150)) return;
    fade_out(6);
    music_stop();
    spr_all_off();
}
