/* act5.c — act 5, RUSH HOUR: the files stream past; NOTE is swept away
 *
 * Technique: parallax by the raster-rewrite buffer (RRB). Every screen row
 * starts with a GOTOX cell: the x the row's characters are drawn from. Six
 * bands of four rows, each band moved by its own GOTOX each frame (its
 * fine scroll, 0-15 pixels back) and its cells rewritten only when a whole
 * tile has gone by: far bands slow, near bands fast, no raster interrupt.
 * The rows are 43 cells: the GOTOX and 42 characters (21 tiles, one more
 * than the screen shows, for the scroll).
 * The drive's head works at the right edge, darting from lane to lane: the
 * files stream out of it as it writes them.
 */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "bit.h"
#include "map.h"

#define BANDS 6
#define SLOTS 32
#define CELLS 43
#define FEET(b) ((signed int)((b) * 4 + 2) * 8)

static unsigned char lane[BANDS][SLOTS];
static unsigned int pos[BANDS];          /* 1/16 pixels */
static unsigned int speed[BANDS];        /* 1/16 pixels a frame */
static unsigned char shown[BANDS];
static const unsigned char base_speed[BANDS] = {5, 10, 18, 26, 40, 56};

static void gotox(unsigned char row, unsigned int x) {
    unsigned char *p = SCREEN + (unsigned int)row * row_bytes;
    p[0] = (unsigned char)x;
    p[1] = (unsigned char)((x >> 8) & 3);
}

static void cells(unsigned char b, unsigned char tile) {
    unsigned char r, k, v, s;
    unsigned int ch;
    unsigned char *p;
    for (r = 0; r < 4; r++) {
        p = SCREEN + (unsigned int)(b * 4 + r) * row_bytes + 2;
        for (k = 0; k < 21; k++) {
            s = (unsigned char)((tile + k) & (SLOTS - 1));
            if (r < 2) {
                v = lane[b][s];
                if (v) {
                    ch = TILE_LIVE + (unsigned int)(v - 1) * 4 + r * 2;
                    p[0] = (unsigned char)ch;
                    p[1] = (unsigned char)(ch >> 8);
                    ch++;
                    p[2] = (unsigned char)ch;
                    p[3] = (unsigned char)(ch >> 8);
                } else {
                    p[0] = 32; p[1] = 0; p[2] = 32; p[3] = 0;
                }
            } else {
                ch = r == 3 ? TILE_ROAD + 2 : TILE_ROAD + (s & 1);
                p[0] = (unsigned char)ch;
                p[1] = (unsigned char)(ch >> 8);
                ch = r == 3 ? TILE_ROAD + 2 : TILE_ROAD;
                p[2] = (unsigned char)ch;
                p[3] = (unsigned char)(ch >> 8);
            }
            p += 4;
        }
    }
}

static void scroll(void) {
    unsigned char b, t, sh, r;
    unsigned int px;
    for (b = 0; b < BANDS; b++) {
        pos[b] += speed[b];
        px = pos[b] >> 4;
        t = (unsigned char)((px >> 4) & (SLOTS - 1));
        sh = (unsigned char)(px & 15);
        if (t != shown[b]) {
            shown[b] = t;
            cells(b, t);
        }
        for (r = 0; r < 4; r++) gotox((unsigned char)(b * 4 + r), (unsigned int)(1024 - sh) & 0x3FF);
    }
}

static void setup(void) {
    unsigned char r, b, s;
    unsigned long c;
    scr_layout(CELLS);
    scr_fill(32, 0);
    /* every row's cell 0 a GOTOX (its colour byte 0 bit 4) */
    for (r = 0; r < ROWS; r++) {
        c = COLOR_LIN + (unsigned int)r * row_bytes;
        far_fill(c, 0x10, 1);
        far_fill(c + 1, 0xFF, 1);
        gotox(r, 0);
    }
    for (b = 0; b < BANDS; b++) {
        for (s = 0; s < SLOTS; s++)
            lane[b][s] = (unsigned char)((frame_rand() & 3) ? 1 + (frame_rand() & 3) : 0);
        pos[b] = 0;
        speed[b] = base_speed[b];
        shown[b] = 0xFF;
    }
    for (s = 0; s < SLOTS; s++) lane[3][s] = 0;          /* BIT's lane, empty: it runs on the road */
    for (s = 0; s < SLOTS; s += 3) lane[4][s] = 0;
}

/* the head at the right edge, going from lane to lane, writing */
#define HEAD_SPR 3
static signed int hx = 300, hy = 40, hty = 40;
static unsigned char ht;
static void head_work(void) {
    if (head_step(&hx, &hy, 300, hty, 4) && !--ht) {
        hty = FEET((frame_rand() % 6)) - 4;
        if (hty < 30) hty = 30;
        ht = (unsigned char)(6 + (frame_rand() & 7));
    }
    head_at(HEAD_SPR, (frame_no & 2) ? SPR_HEAD_WRITE : SPR_HEAD, hx, hy);
}

static unsigned char tick(void) {
    scroll();
    head_work();
    frame();
    return ABORTED;
}

void act5_rush(void) {
    unsigned int t;
    signed int bx = 150, by = FEET(3), nx = 340, ny = FEET(4), fx = 400;
    unsigned char i, run = 0;
    act_clear();
    far_copy(TILE_LIN, TILES_AT, TILES_LEN);
    pal_load(TILE_PAL_AT, 0, 256);
    pal_text();
    setup();
    spal_load(SPAL_BIT_AT);
    spal_slot(NOTE_SPR, SPAL_NOTE_AT);
    spal_slot(2, SPAL_RED_AT);
    spal_slot(HEAD_SPR, SPAL_BIT_AT);
    for (i = 0; i < 4; i++) spr_setup(i, 1);
    ht = 1;
    pal_show(0);
    spal_show(0);
    scroll();
    stand(BIT_SPR, SPR_BIT_WALK1, bx, by);
    music_play(TUNE_RUSH);
    for (i = 1; i <= 16; i++) {
        pal_show(i);
        spal_show(i);
        stand(BIT_SPR, (run++ & 8) ? SPR_BIT_WALK2 : SPR_BIT_WALK1, bx, by);
        if (tick()) return;
    }

    /* BIT running on the spot, against the traffic */
    for (t = 0; t < 150; t++) {
        stand(BIT_SPR, (t & 48) == 48 ? SPR_BIT_WORRY : ((run++ & 8) ? SPR_BIT_WALK2 : SPR_BIT_WALK1), bx, by);
        if (tick()) return;
    }

    /* NOTE comes by in the lane below, carried along */
    while (nx > bx - 26) {
        nx -= (signed int)(speed[4] >> 4);
        stand(NOTE_SPR, SPR_NOTE_SCARED, nx, ny);
        stand(BIT_SPR, nx < bx + 60 ? SPR_BIT_SCARED : ((run++ & 8) ? SPR_BIT_WALK2 : SPR_BIT_WALK1), bx, by);
        if (tick()) return;
    }
    /* BIT jumps down behind it and takes its hand */
    sfx(1, 0x10, 0x0E00, 0x05, 0x00, 6);
    for (t = 0; t < 12; t++) {
        nx -= (signed int)(speed[4] >> 4);
        stand(NOTE_SPR, SPR_NOTE_SCARED, nx, ny);
        stand(BIT_SPR, SPR_BIT_STRETCH, bx, by + (signed int)(t * (FEET(4) - FEET(3)) / 12) - (signed int)(t < 6 ? t * 3 : (12 - t) * 3));
        if (tick()) return;
    }
    by = FEET(4);
    bx = nx + 26;
    /* holding on: BIT pulls, the two of them hold their place */
    for (t = 0; t < 160; t++) {
        stand(NOTE_SPR, (t & 64) ? SPR_NOTE_HOLD : SPR_NOTE_HAPPY, nx, ny);
        stand(BIT_SPR, SPR_BIT_HOLD, bx, by - (signed int)((t >> 3) & 1));
        if (t == 0) sfx(2, 0x10, 0x2200, 0x0A, 0x00, 4);
        if (tick()) return;
    }

    /* the big one comes, fast, and goes between them */
    sfx(2, 0x10, 0x0300, 0x4A, 0x88, 60);
    while (fx > bx + 10) {
        fx -= 6;
        stand(2, (fx & 8) ? SPR_FILE_D : SPR_FILE_C, fx, ny);
        stand(NOTE_SPR, SPR_NOTE_HOLD, nx, ny);
        stand(BIT_SPR, fx < bx + 70 ? SPR_BIT_SCARED : SPR_BIT_HOLD, bx, by);
        sfx_freq(2, 0x0300 + (unsigned int)(400 - fx) * 4);
        if (tick()) return;
    }
    /* the crash: BIT thrown up two lanes, NOTE carried off */
    sfx(0, 0x80, 0x0800, 0x00, 0x09, 4);
    for (t = 0; t < 40; t++) {
        fx -= 6;
        nx -= 5;
        stand(2, (fx & 8) ? SPR_FILE_D : SPR_FILE_C, fx, ny);
        stand(NOTE_SPR, SPR_NOTE_SCARED, nx, ny);
        stand(BIT_SPR, SPR_BIT_SHUT, bx + (signed int)(t / 2), by - (signed int)(t * (FEET(4) - FEET(2)) / 40) - (signed int)(t < 20 ? t : 40 - t));
        if (tick()) return;
    }
    spr_off(2);
    by = FEET(2);
    bx += 20;
    /* reaching after it */
    for (t = 0; t < 70; t++) {
        nx -= 5;
        if (nx > -40) stand(NOTE_SPR, SPR_NOTE_SCARED, nx, ny);
        else spr_off(NOTE_SPR);
        stand(BIT_SPR, SPR_BIT_ARMSUP, bx, by);
        if (tick()) return;
    }
    spr_off(NOTE_SPR);
    music_stop();
    for (t = 0; t < 60; t++) {
        stand(BIT_SPR, SPR_BIT_SAD, bx, by);
        if (tick()) return;
    }
    /* and the rush takes BIT too, faster and faster */
    music_play(TUNE_RUSH);
    for (t = 0; t < 140; t++) {
        for (i = 0; i < BANDS; i++) speed[i] = base_speed[i] + (base_speed[i] * t) / 40;
        bx -= (signed int)(speed[2] >> 4);
        if (bx > -40) stand(BIT_SPR, SPR_BIT_SHUT, bx, by);
        else spr_off(BIT_SPR);
        if (t > 120) {
            pal_show((unsigned char)((140 - t) * 16 / 20));
        }
        if (tick()) return;
    }
    music_stop();
    spr_all_off();
    scr_layout(COLS);
}
