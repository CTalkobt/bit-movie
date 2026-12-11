/* act6.c — act 6, FULL: the last sectors go, and the biggest file of all
 * comes down on top of everything
 *
 * Technique: raster effects. Each frame, after the vertical blank's work,
 * the program follows the raster down the screen and sets the background
 * colour (what shows between the files) line by line from a red ramp
 * (entries 200-231): bars that pulse faster as the pressure builds. The
 * screen shakes by moving the character generator (TEXTXPOS / TEXTYPOS);
 * BIT is squashed by its sprite's own hardware: Y expansion off, X on.
 * The drive's head writes the last sectors, then drags the mega-file in
 * row by row, straining; when it lands, the head jams.
 */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "bit.h"
#include "map.h"

#define BIT_I 9
#define BIT_J 9
#define NOTE_I 1
#define NOTE_J 9
#define RAMP 200

static unsigned char tx0, tx1, ty0, ty1;     /* TEXTXPOS, TEXTYPOS as they were */
static unsigned char bar_speed, bar_on, shake, red;
static unsigned char bar_phase;
static signed char sx, sy;

static void shake_at(signed char dx, signed char dy) {
    unsigned int x = (unsigned int)tx0 | ((unsigned int)(tx1 & 0x0F) << 8);
    unsigned int y = (unsigned int)ty0 | ((unsigned int)(ty1 & 0x0F) << 8);
    x = (unsigned int)((signed int)x + dx);
    y = (unsigned int)((signed int)y + dy);
    REG(0xD04C) = (unsigned char)x;
    REG(0xD04D) = (unsigned char)((tx1 & 0xF0) | ((x >> 8) & 0x0F));
    REG(0xD04E) = (unsigned char)y;
    REG(0xD04F) = (unsigned char)((ty1 & 0xF0) | ((y >> 8) & 0x0F));
    sx = dx;
    sy = dy;
}

/* the ramp: black to red to white-hot, 32 entries; `red' brightens it all */
static void ramp(void) {
    unsigned char i, v;
    for (i = 0; i < 32; i++) {
        v = i < 16 ? (unsigned char)(i * 12) : (unsigned char)((31 - i) * 12);
        pal_set((unsigned char)(RAMP + i), (unsigned char)(v + (red > 255 - v ? 255 - v : red)),
                (unsigned char)(v / 6 + red / 3), (unsigned char)(v / 8 + red / 4));
    }
    pal_range(RAMP, 32, 16);
}

/* the bars: the background and border colours set line by line, following
   the raster down */
static void bars(void) {
    unsigned char line, c;
    for (line = 20; line < 250; line++) {
        c = (unsigned char)(RAMP + (((line >> 1) + bar_phase) & 31));
        wait_line(line);
        REG(0xD021) = c;
        REG(0xD020) = c;
    }
    REG(0xD021) = 0;
    REG(0xD020) = 0;
}

/* the frame, then the bars down the screen */
#define HEAD_SPR 3
static signed int hx, hy;
static unsigned int himg;
static unsigned char hjit;

static unsigned char tick(void) {
    signed int jx = 0, jy = 0;
    if (hjit) {
        jx = (signed int)(frame_rand() % (hjit * 2 + 1)) - hjit;
        jy = (signed int)(frame_rand() % (hjit + 1));
    }
    if (himg) head_at(HEAD_SPR, (himg == SPR_HEAD_WRITE && (frame_no & 2)) ? SPR_HEAD : himg, hx + jx + sx / 2, hy + jy + sy / 2);
    if (shake) shake_at((signed char)((frame_rand() % (shake * 2 + 1)) - shake),
                        (signed char)((frame_rand() % (shake * 2 + 1)) - shake));
    else if (sx | sy) shake_at(0, 0);
    freeze_hook = bar_on ? bars : 0;
    frame();
    if (ABORTED) return 1;
    if (!bar_on) return 0;
    bar_phase = (unsigned char)(bar_phase + bar_speed);
    bars();
    return 0;
}

static unsigned char ticks(unsigned int n) {
    while (n--)
        if (tick()) return 1;
    return 0;
}

static void place(unsigned int bit_img, unsigned int note_img, unsigned char flat) {
    signed int ox = sx / 2, oy = sy / 2;
    if (flat) {
        spr_flat(BIT_SPR, 1);
        spr_frame(BIT_SPR, bit_img);
        spr_at(BIT_SPR, SEC_X(BIT_I) - 8 + ox, SEC_Y(BIT_J) + 2 + oy);
    } else {
        in_sector(BIT_SPR, bit_img, SEC_X(BIT_I) + ox, SEC_Y(BIT_J) + oy);
    }
    in_sector(NOTE_SPR, note_img, SEC_X(NOTE_I) + ox, SEC_Y(NOTE_J) + oy);
}

/* the mega-file: a wall of solid disk, its face in text cells (white eyes
   and a black mouth of reversed spaces), its bottom edge at row `bottom' */
#define MEGA_X0 6
#define MEGA_X1 33
static void mega(unsigned char bottom) {
    unsigned char x, y, top = 1;
    unsigned int ch;
    for (y = top; y <= bottom; y++)
        for (x = MEGA_X0; x <= MEGA_X1; x++) {
            ch = TILE_WALL + ((x & 1) | ((y & 1) << 1));
            scr_putc(x, y, ch, 0);
        }
    if (bottom < 9) return;                     /* (its brows would be above the top) */
    /* the face, near its bottom edge */
    y = (unsigned char)(bottom - 6);
    for (x = 0; x < 4; x++) {
        scr_putc((unsigned char)(12 + x), y, 160, 1);
        scr_putc((unsigned char)(12 + x), (unsigned char)(y + 1), 160, 1);
        scr_putc((unsigned char)(24 + x), y, 160, 1);
        scr_putc((unsigned char)(24 + x), (unsigned char)(y + 1), 160, 1);
    }
    scr_putc(14, (unsigned char)(y + 1), 160, 0);
    scr_putc(25, (unsigned char)(y + 1), 160, 0);
    /* its brows, down at the middle: cross (PETSCII's diagonals) */
    scr_putc(12, (unsigned char)(y - 2), 77, 1);
    scr_putc(13, (unsigned char)(y - 1), 77, 1);
    scr_putc(14, (unsigned char)(y - 1), 99, 1);
    scr_putc(25, (unsigned char)(y - 1), 99, 1);
    scr_putc(26, (unsigned char)(y - 1), 78, 1);
    scr_putc(27, (unsigned char)(y - 2), 78, 1);
    /* a frown, its teeth showing */
    for (x = 16; x < 24; x++) scr_putc(x, (unsigned char)(y + 3), 160, (unsigned char)((x & 1) ? 0 : 1));
    scr_putc(15, (unsigned char)(y + 4), 160, 0);
    scr_putc(24, (unsigned char)(y + 4), 160, 0);
}

void act6_full(void) {
    unsigned char i, j, t, k;
    tx0 = REG(0xD04C); tx1 = REG(0xD04D); ty0 = REG(0xD04E); ty1 = REG(0xD04F);
    sx = sy = 0;
    shake = 0;
    red = 0;
    bar_on = 0;
    bar_speed = 1;
    act_clear();
    map_open();
    spal_load(SPAL_BIT_AT);
    spal_slot(NOTE_SPR, SPAL_NOTE_AT);
    spr_setup(BIT_SPR, 0);
    spr_setup(NOTE_SPR, 0);
    spal_slot(HEAD_SPR, SPAL_BIT_AT);
    spr_setup(HEAD_SPR, 1);
    hx = 340;
    hy = 30;
    himg = SPR_HEAD;
    hjit = 0;
    /* nearly full: all but a dozen sectors */
    for (j = 0; j < MAP_H; j++)
        for (i = 0; i < MAP_W; i++)
            map_set(i, j, (unsigned char)(S_FILE + (frame_rand() & 3)));
    map_set(BIT_I, BIT_J, S_HELD);
    map_set(NOTE_I, NOTE_J, S_HELD);
    for (k = 0; k < 12; k++) {
        i = (unsigned char)(frame_rand() % MAP_W);
        j = (unsigned char)(frame_rand() % MAP_H);
        if (sec[j][i] != S_HELD) map_set(i, j, S_EMPTY);
    }
    blocks_free = 212;
    map_count();
    map_faces(TF_ANGRY);
    ramp();
    pal_show(0);
    spal_show(0);
    place(SPR_BIT_WORRY, SPR_NOTE_SCARED, 0);
    fade_in(2);
    if (ticks(50)) return;

    /* the last few go, one by one */
    music_play(TUNE_FULL);
    map_faces(TF_IDLE);
    bar_on = 1;
    for (k = 0; k < 40 && map_used < MAP_W * MAP_H; k++) {
        if (map_free_sector(&i, &j)) {
            himg = SPR_HEAD;
            while (!head_step(&hx, &hy, SEC_X(i) + 8, SEC_Y(j) + 2, 8))
                if (tick()) return;
            himg = SPR_HEAD_WRITE;
            if (ticks(4)) return;
            map_set(i, j, (unsigned char)(S_FILE + (frame_rand() & 3)));
            sfx(1, 0x80, 0x0500, 0x00, 0x20, 1);
            blocks_free = blocks_free > 18 ? blocks_free - 18 : 0;
            map_count();
        }
        place((k & 8) ? SPR_BIT_SCARED : SPR_BIT_WORRY, SPR_NOTE_SCARED, 0);
        red = (unsigned char)(k * 2);
        ramp();
        if (ticks(6)) return;
    }
    blocks_free = 0;
    map_count();
    map_faces(TF_WORRY);
    himg = SPR_HEAD;
    while (!head_step(&hx, &hy, 160, 16, 6))   /* (up to the top: something big's coming) */
        if (tick()) return;
    if (ticks(20)) return;

    /* the mega-file comes down */
    sfx(2, 0x10, 0x0200, 0x4A, 0xA8, 255);
    bar_speed = 2;
    himg = SPR_HEAD_WRITE;
    for (t = 1; t <= 17; t++) {
        mega(t);
        hy = (signed int)(t + 1) * 8 + 38;     /* the head just under its bottom edge, pulling it down, straining */
        hjit = (unsigned char)(1 + t / 6);
        shake = (unsigned char)(t / 4 + 1);
        sfx_freq(2, 0x0200 + (unsigned int)t * 0x40);
        if (t > 6) map_faces(TF_SHUT);
        red = (unsigned char)(80 + t * 8);
        ramp();
        bar_speed = (unsigned char)(2 + t / 3);
        place(t < 10 ? SPR_BIT_SCARED : SPR_BIT_SHUT, SPR_NOTE_SCARED, 0);
        sfx(1, 0x80, 0x0300, 0x00, 0x09, 2);    /* (each step a thud) */
        if (ticks(t < 8 ? 14 : 8)) return;
    }
    /* it lands on BIT */
    mega(18);
    shake = 6;
    sfx(0, 0x80, 0x0400, 0x00, 0x0C, 6);
    place(SPR_BIT_FLAT, SPR_NOTE_SCARED, 1);
    hx = 272;                                   /* (thrown aside) */
    hy = 19 * 8 + 38;
    himg = SPR_HEAD_ERASE;                      /* (jammed: its light red, shuddering) */
    hjit = 3;
    for (t = 0; t < 60; t++) {
        if (t == 30) hjit = 1;
        if (t == 20) shake = 3;
        if (t == 40) shake = 1;
        red = (unsigned char)(t < 30 ? 255 - t * 3 : 165);
        ramp();
        place(SPR_BIT_FLAT, SPR_NOTE_SCARED, 1);
        if (tick()) return;
    }
    /* everything red, then nothing */
    shake = 0;
    bar_on = 0;
    shake_at(0, 0);
    sfx_freq(2, 0x0100);
    for (t = 0; t <= 16; t += 2) {
        pal_mix(t, 255, 0, 0);
        frame();
    }
    freeze_hook = 0;
    himg = 0;
    music_stop();
    sound_init();
    spr_all_off();
    spr_flat(BIT_SPR, 0);
    pal_show(0);
    border(0);
    background(0);
    wait(30);
}
