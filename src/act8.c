/* act8.c — act 8, RESCUE: lifted out on a beam of light, to the other drive
 *
 * Technique: drawing with the DMA controller. The screen is two canvases of
 * 1000 full-colour characters (banks 4 and 5), shown in turn (two screens'
 * worth of cells, $C000 and $C800: the VIC-IV's screen pointer swapped in
 * the vertical blank). The characters are laid out by columns, so a column
 * of pixels is a run of bytes 8 apart: each streak of light, and each line
 * of the beam, is one DMA fill with a destination step of 8. Each frame the
 * hidden canvas is cleared (one fill of 64000 bytes) and drawn again.
 */
#include <dma.h>
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "bit.h"

#define SCREEN_A 0xC000U
#define SCREEN_B 0xC800U
#define STREAKS 40
#define BEAM_C 1                     /* the beam's colours: 1-32, edge to middle */
#define STREAK_C 40                  /* the streaks': 40-55, dim to bright */
#define SKY 60
#define HEAD8 2
#define HEAD_Y 44                    /* the reading head's pad: where the beam comes from */
static signed int beam_top = HEAD_Y;

static unsigned long canvas;          /* the hidden one's first byte */
static unsigned char front;           /* 0: A shown (canvas B drawn), 1: B shown */
static signed int s_y[STREAKS];
static unsigned int s_x[STREAKS];
static unsigned char s_len[STREAKS], s_v[STREAKS];
static unsigned char beam_w, speed;

static void vline(unsigned int x, signed int y, signed int len, unsigned char c) {
    if (x >= 320) return;
    if (y < 0) {
        len += y;
        y = 0;
    }
    if (y + len > 200) len = 200 - y;
    if (len <= 0) return;
    dma_fill_far_step(canvas + (unsigned long)(x >> 3) * 1600 + (x & 7) + (unsigned int)y * 8, 8, (unsigned int)len, c);
}

static void cells(unsigned int at, unsigned int first) {
    unsigned char x, y;
    unsigned char *p;
    unsigned int ch;
    for (y = 0; y < 25; y++) {
        p = (unsigned char *)(at + (unsigned int)y * 80);
        for (x = 0; x < 40; x++) {
            ch = first + (unsigned int)x * 25 + y;
            p[0] = (unsigned char)ch;
            p[1] = (unsigned char)(ch >> 8);
            p += 2;
        }
    }
}

static void show(unsigned int at) {
    REG(0xD060) = (unsigned char)at;
    REG(0xD061) = (unsigned char)(at >> 8);
}

static void new_streak(unsigned char i, unsigned char anywhere) {
    s_x[i] = (unsigned int)frame_rand() + (frame_rand() & 63);
    s_len[i] = (unsigned char)(8 + (frame_rand() & 63));
    s_v[i] = (unsigned char)(1 + (frame_rand() & 3));
    s_y[i] = anywhere ? (signed int)(frame_rand() % 200) : -(signed int)s_len[i];
}

/* draw the hidden canvas, then show it */
static unsigned char tick(void) {
    unsigned char i, d, c;
    far_fill(canvas, 0, 64000UL);
    for (i = 0; i < STREAKS && speed; i++) {
        s_y[i] += (signed int)((s_v[i] * speed) >> 2);
        if (s_y[i] >= 200) new_streak(i, 0);
        vline(s_x[i], s_y[i], s_len[i], (unsigned char)(STREAK_C + s_v[i] * 3 + (speed > 8 ? 3 : 0)));
    }
    for (d = 0; d < beam_w; d++) {
        c = (unsigned char)(BEAM_C + (unsigned int)(beam_w - d) * 31 / beam_w);
        vline(160 - d, beam_top, 200, c);
        if (d) vline(160 + d, beam_top, 200, c);
    }
    frame();
    front ^= 1;
    show(front ? SCREEN_B : SCREEN_A);
    canvas = front ? 0x40000UL : 0x50000UL;
    return ABORTED;
}

static void pair(unsigned int bimg, unsigned int nimg, signed int y) {
    stand(NOTE_SPR, nimg, 147, y);
    stand(BIT_SPR, bimg, 173, y);
}

void act8_rescue(void) {
    unsigned char i, lv;
    unsigned int t;
    signed int y = 180, hy;
    act_clear();
    /* the palette: the beam (cyan to white), the streaks, the sky */
    for (i = 0; i < 32; i++)
        pal_set((unsigned char)(BEAM_C + i), (unsigned char)(i * 6), (unsigned char)(80 + i * 5), (unsigned char)(120 + i * 4));
    for (i = 0; i < 16; i++)
        pal_set((unsigned char)(STREAK_C + i), (unsigned char)(40 + i * 13), (unsigned char)(60 + i * 12), (unsigned char)(120 + i * 8));
    pal_set(SKY, 4, 6, 20);
    pal_show(16);
    background(SKY);
    border(SKY);
    far_fill(0x40000UL, 0, 64000UL);
    far_fill(0x50000UL, 0, 64000UL);
    cells(SCREEN_A, 0x1000U);
    cells(SCREEN_B, 0x1400U);
    front = 0;
    show(SCREEN_A);
    canvas = 0x50000UL;
    speed = 0;
    beam_w = 0;
    beam_top = HEAD_Y;
    for (i = 0; i < STREAKS; i++) new_streak(i, 1);
    spal_load(SPAL_BIT_AT);
    spal_slot(NOTE_SPR, SPAL_NOTE_AT);
    spr_setup(BIT_SPR, 1);
    spr_setup(NOTE_SPR, 1);
    spal_slot(HEAD8, SPAL_BIT_AT);
    spr_setup(HEAD8, 1);
    spal_show(0);
    pair(SPR_BIT_HOLD, SPR_NOTE_HOLD, y);
    for (lv = 0; lv <= 16; lv++) {
        spal_show(lv);
        if (tick()) return;
    }
    if (wait(20)) return;

    /* the head comes over them: COPY's read */
    for (hy = -10; hy < HEAD_Y; hy += 2) {
        head_at(HEAD8, SPR_HEAD, 160, hy);
        if (hy == 20) pair(SPR_BIT_LOOKU, SPR_NOTE_HOLD, y);
        if (wait(1)) return;
    }
    for (t = 0; t < 30; t++) {
        head_at(HEAD8, (t & 4) ? SPR_HEAD_READ : SPR_HEAD, 160, HEAD_Y);
        if (!(t & 3)) sfx(0, 0x10, 0x3000, 0x00, 0x30, 1);
        if (wait(1)) return;
    }
    head_at(HEAD8, SPR_HEAD_READ, 160, HEAD_Y);

    /* a thread of light comes down to them, from its pad */
    sfx(1, 0x10, 0x4000, 0x0A, 0x00, 50);
    for (t = 0; t < 50; t++) {
        far_fill(canvas, 0, 64000UL);
        vline(160, HEAD_Y, (signed int)(t * 3), BEAM_C + 31);
        sfx_freq(1, 0x4000 - t * 0x100);
        frame();
        front ^= 1;
        show(front ? SCREEN_B : SCREEN_A);
        canvas = front ? 0x40000UL : 0x50000UL;
        if (t == 20) pair(SPR_BIT_LOOKU, SPR_NOTE_SCARED, y);
        if (ABORTED) return;
    }
    /* it widens; they rise */
    music_play(TUNE_RESCUE);
    sfx(2, 0x80, 0x0800, 0x8A, 0x58, 255);       /* (the rush of air: quiet, filtered) */
    for (t = 0; t < 120; t++) {
        if (beam_w < 24 && (t & 1)) beam_w++;
        if (t > 30 && speed < 12 && !(t & 7)) speed++;
        if (y > 120 && (t & 1)) y--;
        pair(t < 60 ? SPR_BIT_STRETCH : SPR_BIT_HOLD, t < 60 ? SPR_NOTE_SCARED : SPR_NOTE_HOLD, y);
        sfx_freq(2, 0x0800 + (unsigned int)speed * 0x100);
        if (tick()) return;
    }
    /* the journey: holding on, then glad */
    for (t = 0; t < 380; t++) {
        signed int bob = (signed int)((t >> 4) & 1);
        pair(t > 200 ? SPR_BIT_HAPPY : SPR_BIT_HOLD, t > 220 ? SPR_NOTE_HAPPY : SPR_NOTE_HOLD, y - bob);
        if (tick()) return;
    }
    /* slowing; the light fills everything */
    for (t = 0; t < 64; t++) {
        if (speed && !(t & 3)) speed--;
        if (beam_w < 160) beam_w = (unsigned char)(beam_w + 2 + beam_w / 8);
        if (beam_top > 0) beam_top -= 2;
        sfx_freq(2, 0x0800 + (unsigned int)speed * 0x100);
        pair(SPR_BIT_HAPPY, SPR_NOTE_HAPPY, y);
        if (tick()) return;
    }
    sfx_drive(0);
    for (lv = 0; lv <= 16; lv += 2) {
        pal_mix(lv, 255, 255, 255);
        frame();
    }
    music_stop();
    sound_init();
    spr_all_off();
    show(SCREEN_A);
}
