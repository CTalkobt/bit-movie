/* act4.c — act 4, NEIGHBOURS: the disk fills
 *
 * Technique: character-set animation. Every file's block on the map shows
 * one of four sets of four full-colour characters (map.c); rewriting a set
 * (one DMA copy of a frame, tools/tiles.py) changes every file of it at
 * once. So two hundred files blink together, and all turn to look at BIT.
 * The drive's head (act 2's) writes each one: it goes to a sector, writes,
 * and the file drops out of its pad, a sprite until it lands and becomes
 * characters. The head gets quicker and quicker.
 */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "map.h"
#include "bit.h"

#define BIT_I  6
#define BIT_J  5
#define NOTE_I 7
#define NOTE_J 5
#define FALLERS 4
#define HEAD_SPR 7
#define FIRST_FALLER 3

static unsigned char f_on[FALLERS], f_i[FALLERS], f_j[FALLERS], f_k[FALLERS], f_v[FALLERS];
static signed int f_y[FALLERS];
#define LANDS 12
static unsigned char l_i[LANDS], l_j[LANDS], l_t[LANDS];

static unsigned int bit_img = SPR_BIT_IDLE, note_img = SPR_NOTE_IDLE;
static unsigned char blink_t, note_on;
static signed int note_y;

static void show_pair(void) {
    unsigned int b = bit_img;
    if (b == SPR_BIT_IDLE) {
        if ((frame_no & 127) == 64) blink_t = 6;
        if (blink_t) {
            blink_t--;
            b = SPR_BIT_BLINK;
        }
    }
    in_sector(0, b, SEC_X(BIT_I), SEC_Y(BIT_J));
    if (note_on) in_sector(1, note_img, SEC_X(NOTE_I), note_y);
}

/* the landed files' squash ends */
static void lands(void) {
    unsigned char n;
    for (n = 0; n < LANDS; n++) {
        if (!l_t[n]) continue;
        if (!--l_t[n]) map_set(l_i[n], l_j[n], (unsigned char)(sec[l_j[n]][l_i[n]] & 0x0F));
    }
}

static void landed(unsigned char i, unsigned char j, unsigned char k) {
    unsigned char n;
    map_set(i, j, (unsigned char)(S_FILE + k) | S_LAND);
    for (n = 0; n < LANDS; n++)
        if (!l_t[n]) {
            l_i[n] = i;
            l_j[n] = j;
            l_t[n] = 8;
            return;
        }
    map_set(i, j, (unsigned char)(S_FILE + k));   /* (no room to wait: landed at once) */
}

/* the head: idle, going to a sector, writing it */
#define H_IDLE  0
#define H_MOVE  1
#define H_WRITE 2
static signed int h_x, h_y, h_tx, h_ty;
static unsigned char h_state, h_t, h_i, h_j, h_speed, h_write, h_note, h_park, rain;

static void head_to(unsigned char i, unsigned char j) {
    h_i = i;
    h_j = j;
    h_tx = SEC_X(i) + 8;
    h_ty = SEC_Y(j) + 2;
    h_state = H_MOVE;
    h_park = 0;
}

/* off to (x, y), to wait there, writing nothing */
static void head_park(signed int x, signed int y) {
    h_tx = x;
    h_ty = y;
    h_state = H_MOVE;
    h_park = 1;
}

/* a file out of the head's pad, falling into its sector */
static void spawn(void) {
    unsigned char n = (unsigned char)(frame_rand() & 3), k;
    for (k = 0; k < FALLERS && f_on[n]; k++) n = (unsigned char)((n + 1) & 3);   /* (a free sprite, its colour at random) */
    f_on[n] = 1;
    f_i[n] = h_i;
    f_j[n] = h_j;
    f_k[n] = (unsigned char)(n & 3);
    f_v[n] = 2;
    f_y[n] = h_y - 14;
}

static unsigned char faller_free(void) {
    unsigned char n;
    for (n = 0; n < FALLERS; n++)
        if (!f_on[n]) return 1;
    return 0;
}

/* once it's busy the head writes in order, along the rows, as a drive does */
static unsigned char next_sector(unsigned char *pi, unsigned char *pj) {
    unsigned char i = h_i, j = h_j;
    unsigned int n;
    for (n = 0; n < MAP_W * MAP_H; n++) {
        if (++i >= MAP_W) {
            i = 0;
            if (++j >= MAP_H) j = 0;
        }
        if (sec[j][i] == S_EMPTY) {
            *pi = i;
            *pj = j;
            return 1;
        }
    }
    return 0;
}

static void head_logic(void) {
    unsigned char i, j;
    if (h_state == H_MOVE) {
        if (head_step(&h_x, &h_y, h_tx, h_ty, h_speed)) {
            h_state = h_park ? H_IDLE : H_WRITE;
            h_t = h_write;
        }
    } else if (h_state == H_WRITE) {
        if (!(h_t & 1)) sfx(0, 0x10, 0x2400 + ((unsigned int)frame_rand() << 5), 0x00, 0x30, 1);
        if (!--h_t) {
            if (h_note) {
                h_note = 0;
                note_on = 1;
                note_y = h_y - 14;
            } else {
                spawn();
            }
            h_state = H_IDLE;
        }
    }
    if (h_state == H_IDLE && rain && faller_free() && (h_write <= 6 ? next_sector(&i, &j) : map_free_sector(&i, &j))) {
        sec[j][i] = S_HELD;               /* (claimed while it's written) */
        map_used++;
        head_to(i, j);
        if (h_write > 3) h_write = (unsigned char)(h_write - h_write / 6 - 1);
        if (h_speed < 14) h_speed++;
    }
    head_at(HEAD_SPR, (h_state == H_WRITE && (h_t & 2)) ? SPR_HEAD_WRITE : SPR_HEAD, h_x, h_y);
    led(39, 24, (unsigned char)(h_state == H_WRITE));
}

static unsigned char settled(void) {
    return (unsigned char)(h_state == H_IDLE && !(f_on[0] | f_on[1] | f_on[2] | f_on[3]));
}

static void fall(void) {
    unsigned char n, s;
    signed int ty;
    for (n = 0; n < FALLERS; n++) {
        if (!f_on[n]) continue;
        s = (unsigned char)(FIRST_FALLER + n);
        ty = SEC_Y(f_j[n]);
        f_y[n] += f_v[n];
        if (f_v[n] < 6) f_v[n]++;
        if (f_y[n] >= ty) {
            spr_off(s);
            f_on[n] = 0;
            sec[f_j[n]][f_i[n]] = S_EMPTY;
            map_used--;
            landed(f_i[n], f_j[n], f_k[n]);
            sfx(1, 0x80, 0x0500 + ((unsigned int)f_k[n] << 8), 0x00, 0x20, 1);
            blocks_free -= 13 + (frame_rand() & 3);
            map_count();
        } else {
            in_sector(s, SPR_FILE_FALL, SEC_X(f_i[n]), f_y[n]);
        }
    }
}

static unsigned char tick(void) {
    show_pair();
    head_logic();
    fall();
    lands();
    frame();
    return ABORTED;
}

static unsigned char ticks(unsigned int n) {
    while (n--)
        if (tick()) return 1;
    return 0;
}

static unsigned char faces(unsigned char f, unsigned int n) {
    map_faces(f);
    return ticks(n);
}

void act4_neighbours(void) {
    unsigned char n, t;
    unsigned char i;
    act_clear();
    map_open();
    spal_load(SPAL_BIT_AT);
    spal_slot(1, SPAL_NOTE_AT);
    spal_slot(3, SPAL_RED_AT);
    spal_slot(4, SPAL_GREEN_AT);
    spal_slot(5, SPAL_PURP_AT);
    spal_slot(6, SPAL_ORNG_AT);
    spal_slot(HEAD_SPR, SPAL_BIT_AT);
    for (n = 0; n < 8; n++) spr_setup(n, 0);
    spr_setup(HEAD_SPR, 1);
    h_x = 330;
    h_y = 30;
    h_state = H_IDLE;
    h_note = 0;
    rain = 0;
    h_speed = 3;
    h_write = 30;
    for (n = 0; n < FALLERS; n++) f_on[n] = 0;
    for (n = 0; n < LANDS; n++) l_t[n] = 0;
    map_set(BIT_I, BIT_J, S_HELD);
    blocks_free = 3159;
    map_count();
    pal_show(0);
    spal_show(0);
    bit_img = SPR_BIT_IDLE;
    in_sector(0, bit_img, SEC_X(BIT_I), SEC_Y(BIT_J));
    note_on = 0;
    fade_in(2);
    music_play(TUNE_BIT);

    /* alone on the disk */
    if (ticks(70)) return;
    bit_img = SPR_BIT_LOOKR;
    if (ticks(30)) return;
    bit_img = SPR_BIT_IDLE;
    if (ticks(30)) return;

    /* the head comes, and writes NOTE beside it */
    h_note = 1;
    head_to(NOTE_I, NOTE_J);
    while (!note_on)
        if (tick()) return;
    note_img = SPR_NOTE_SCARED;
    bit_img = SPR_BIT_LOOKU;
    while (note_y < SEC_Y(NOTE_J)) {
        note_y += 2;
        if (tick()) return;
    }
    head_park(300, 40);
    note_y = SEC_Y(NOTE_J);
    map_set(NOTE_I, NOTE_J, S_HELD);
    sfx(1, 0x80, 0x0400, 0x00, 0x20, 1);
    blocks_free--;
    map_count();
    bit_img = SPR_BIT_SCARED;                   /* (startled) */
    if (ticks(30)) return;
    note_img = SPR_NOTE_IDLE;
    bit_img = SPR_BIT_LOOKR;
    if (ticks(40)) return;
    note_img = SPR_NOTE_WAVE;
    if (ticks(30)) return;
    for (n = 0; n < 6; n++) {                   /* BIT waves back */
        bit_img = (n & 1) ? SPR_BIT_WAVE2 : SPR_BIT_WAVE1;
        if (ticks(8)) return;
    }
    /* friends */
    bit_img = SPR_BIT_HAPPY;
    note_img = SPR_NOTE_HAPPY;
    spr_frame(2, SPR_HEART);
    sfx(2, 0x10, 0x2200, 0x0A, 0x00, 4);
    for (t = 0; t < 60; t++) {
        spr_at(2, SEC_X(NOTE_I) - 8, SEC_Y(NOTE_J) - 14 - (signed int)(t / 2));
        if (t == 12) sfx(2, 0x10, 0x2B00, 0x0A, 0x00, 4);
        if (tick()) return;
    }
    spr_off(2);
    if (ticks(30)) return;
    bit_img = SPR_BIT_IDLE;
    note_img = SPR_NOTE_IDLE;

    /* then everyone else: slowly at first */
    music_play(TUNE_BUSY);
    h_write = 30;
    h_speed = 3;
    rain = 1;
    n = 0;                                      /* (the gags done: bit 0 the blink, 1 the stare, 2 the second blink) */
    while (map_used < MAP_W * MAP_H - 18) {
        if (!(n & 1) && map_used > 60) {         /* every file blinks at once */
            n |= 1;
            for (i = 0; i < 2; i++) {
                if (faces(TF_BLINK, 6)) return;
                if (faces(TF_IDLE, 14)) return;
            }
        }
        if (!(n & 2) && map_used > 115) {        /* and every file turns to look at BIT */
            n |= 2;
            rain = 0;
            while (!settled())
                if (tick()) return;
            if (faces(TF_LOOKL, 25)) return;
            bit_img = SPR_BIT_LOOKR;
            if (ticks(30)) return;
            bit_img = SPR_BIT_WORRY;
            note_img = SPR_NOTE_SCARED;
            if (ticks(50)) return;
            if (faces(TF_HAPPY, 30)) return;    /* (a grin: nothing meant) */
            if (faces(TF_IDLE, 10)) return;
            bit_img = SPR_BIT_IDLE;
            note_img = SPR_NOTE_IDLE;
            rain = 1;
        }
        if (!(n & 4) && map_used > 165) {
            n |= 4;
            bit_img = SPR_BIT_LOOKU;
            if (faces(TF_BLINK, 6)) return;
            if (faces(TF_IDLE, 6)) return;
            if (faces(TF_BLINK, 6)) return;
            if (faces(TF_IDLE, 2)) return;
        }
        if (tick()) return;
    }
    rain = 0;
    while (!settled())
        if (tick()) return;
    head_park(340, 20);                         /* (the head goes, its work done) */
    if (ticks(30)) return;
    /* crowded: the files look cross, BIT small between them */
    if (faces(TF_ANGRY, 1)) return;
    bit_img = SPR_BIT_WORRY;
    note_img = SPR_NOTE_SCARED;
    if (ticks(80)) return;
    music_stop();
    fade_out(3);
    spr_all_off();
}
