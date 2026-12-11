/* act3.c — act 3, BIRTH: BIT on the empty disk
 *
 * Technique: sprite animation. The disk is a still full-colour picture
 * (the grid of sectors to the horizon); BIT is one 16-colour sprite whose
 * frames (tools/sprites.py) are flipped in time: it lands with a squash
 * and a stretch, blinks, looks round at all the room there is, hops for
 * joy and walks to its sector, which lights up as it takes it.
 */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "bit.h"

#define BORN_X 96
#define BORN_Y 150

/* the stars: entries 110-117 brighten in turn */
static void twinkle(void) {
    unsigned char i, v;
    for (i = 0; i < 8; i++) {
        v = (unsigned char)((frame_no + i * 37) & 63);
        v = v < 32 ? v : (unsigned char)(63 - v);
        pal_hw((unsigned char)(110 + i), (unsigned char)(90 + v * 5), (unsigned char)(90 + v * 5),
               (unsigned char)(130 + v * 3));
    }
}

static unsigned char still(unsigned int n) {
    while (n--) {
        twinkle();
        frame();
        if (ABORTED) return 1;
    }
    return 0;
}

static unsigned char look(unsigned int img, unsigned int n) {
    return pose(BIT_SPR, img, BORN_X, BORN_Y, n);
}

/* the head's writing: a chirp every other frame */
static void led_sfx(unsigned char t) {
    if (!(t & 1)) sfx(0, 0x10, 0x2400 + ((unsigned int)frame_rand() << 5), 0x00, 0x30, 1);
}

void act3_birth(void) {
    unsigned char t;
    signed int y, hx, hy;
    act_clear();
    far_copy(PIC_LIN, GRID_AT, GRID_LEN);
    pal_load(GRID_PAL_AT, 0, 256);
    pic_show();
    spal_load(SPAL_BIT_AT);
    spal_show(16);
    spr_setup(BIT_SPR, 1);
    spr_setup(2, 1);

    /* out of the white: the empty disk */
    for (t = 16; t > 0; t--) {
        pal_mix(t, 255, 255, 255);
        frame();
        if (ABORTED) return;
    }
    pal_show(16);
    if (still(60)) return;

    /* the head comes over and writes; the spark falls from it */
    spal_slot(3, SPAL_BIT_AT);
    spr_setup(3, 1);
    hx = 340;
    hy = 36;
    while (!head_step(&hx, &hy, BORN_X, 36, 3)) {
        head_at(3, SPR_HEAD, hx, hy);
        twinkle();
        frame();
        if (ABORTED) return;
    }
    for (t = 0; t < 40; t++) {
        head_at(3, (t & 2) ? SPR_HEAD_WRITE : SPR_HEAD, hx, hy);
        led_sfx(t);
        twinkle();
        frame();
        if (ABORTED) return;
    }
    head_at(3, SPR_HEAD, hx, hy);
    sfx(1, 0x10, 0x3000, 0x0A, 0x00, 40);
    for (y = 16; y < BORN_Y - 30; y += 3) {
        spr_frame(2, (y & 4) ? SPR_SPARK2 : SPR_SPARK1);
        spr_at(2, BORN_X - 16, y);
        sfx_freq(1, 0x3000 - (unsigned int)(y * 40));
        twinkle();
        frame();
        if (ABORTED) return;
    }
    /* it grows, flickers between spark and BIT, and BIT is there */
    for (t = 0; t < 40; t++) {
        if (t < 16) {
            spr_frame(2, SPR_SPARK3);
            spr_at(2, BORN_X - 16, BORN_Y - 30 - (t & 1));
        } else if (t & 2) {
            spr_off(2);
            stand(BIT_SPR, SPR_BIT_GHOST1, BORN_X, BORN_Y);
        } else {
            spr_off(BIT_SPR);
            spr_frame(2, SPR_SPARK3);
            spr_at(2, BORN_X - 16, BORN_Y - 30);
        }
        if (t == 16) sfx(0, 0x20, 0x4000, 0x08, 0x00, 6);
        frame();
        if (ABORTED) return;
    }
    spr_off(2);
    /* (the head goes back) */
    while (!head_step(&hx, &hy, 340, 20, 4)) {
        head_at(3, SPR_HEAD, hx, hy);
        frame();
        if (ABORTED) return;
    }
    spr_off(3);
    /* the drop: from the ghost's height to the floor, a squash, a stretch */
    stand(BIT_SPR, SPR_BIT_STRETCH, BORN_X, BORN_Y);
    if (wait(4)) return;
    sfx(1, 0x80, 0x0300, 0x00, 0x00, 2);
    if (look(SPR_BIT_SQUASH, 8)) return;
    if (look(SPR_BIT_STRETCH, 4)) return;
    if (look(SPR_BIT_IDLE, 50)) return;
    music_play(TUNE_BIT);

    /* where am I? */
    if (look(SPR_BIT_BLINK, 5)) return;
    if (look(SPR_BIT_IDLE, 30)) return;
    if (look(SPR_BIT_LOOKL, 45)) return;
    if (look(SPR_BIT_LOOKR, 45)) return;
    if (look(SPR_BIT_LOOKU, 60)) return;           /* (all that room) */
    if (look(SPR_BIT_IDLE, 30)) return;
    /* all mine! */
    if (look(SPR_BIT_HAPPY, 30)) return;
    if (hop(BIT_SPR, BORN_X, BORN_Y, 24)) return;
    if (hop(BIT_SPR, BORN_X, BORN_Y, 30)) return;
    if (look(SPR_BIT_HAPPY, 30)) return;
    if (look(SPR_BIT_LOOKR, 25)) return;

    /* to its sector: along the row, then a hop down into it */
    if (walk(BIT_SPR, BORN_X, GRID_HOME_X, BORN_Y, SPR_BIT_WALK1, SPR_BIT_WALK2)) return;
    if (pose(BIT_SPR, SPR_BIT_IDLE, GRID_HOME_X, BORN_Y, 25)) return;
    stand(BIT_SPR, SPR_BIT_STRETCH, GRID_HOME_X, BORN_Y);
    if (wait(3)) return;
    if (pose(BIT_SPR, SPR_BIT_SQUASH, GRID_HOME_X, GRID_HOME_Y + 6, 6)) return;
    /* the sector lights up under it */
    sfx(0, 0x10, 0x2800, 0x0A, 0x00, 20);
    for (t = 0; t < 16; t++) {
        pal_hw(100, (unsigned char)(6 + t * 4), (unsigned char)(10 + t * 9), (unsigned char)(26 + t * 10));
        pal_hw(101, (unsigned char)(90 + t * 10), 255, 255);
        stand(BIT_SPR, t < 8 ? SPR_BIT_SQUASH : SPR_BIT_HAPPY, GRID_HOME_X, GRID_HOME_Y + 6);
        twinkle();
        frame();
        if (ABORTED) return;
    }
    if (pose(BIT_SPR, SPR_BIT_HAPPY, GRID_HOME_X, GRID_HOME_Y + 6, 50)) return;
    if (pose(BIT_SPR, SPR_BIT_IDLE, GRID_HOME_X, GRID_HOME_Y + 6, 120)) return;
    fade_out(3);
    music_stop();
    spr_all_off();
}
