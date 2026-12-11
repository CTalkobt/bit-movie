/* bit.c — BIT and the other files as sprites (bit.h) */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "bit.h"

void stand(unsigned char n, unsigned int img, signed int gx, signed int gy) {
    spr_frame(n, img);
    spr_at(n, gx - 16, gy - 42);
}

void tint(unsigned char n, unsigned long spal_at) {
    spal_slot(n, spal_at);
    spal_show(16);
}

unsigned char pose(unsigned char n, unsigned int img, signed int gx, signed int gy, unsigned int frames) {
    unsigned int t;
    unsigned char blink = 0;
    for (t = 0; t < frames; t++) {
        /* a blink every two seconds or so, if the pose has open eyes */
        if (img == SPR_BIT_IDLE && (frame_no & 127) == 100) blink = 6;
        stand(n, blink ? SPR_BIT_BLINK : img, gx, gy);
        if (blink) blink--;
        frame();
        if (ABORTED) return 1;
    }
    return 0;
}

static const signed char arc[16] = {2, 6, 9, 12, 14, 15, 16, 16, 16, 15, 14, 12, 9, 6, 2, 0};

unsigned char hop(unsigned char n, signed int gx, signed int gy, unsigned char height) {
    unsigned char t;
    if (pose(n, SPR_BIT_SQUASH, gx, gy, 5)) return 1;
    sfx(1, 0x10, 0x0E00, 0x05, 0x00, 4);
    for (t = 0; t < 16; t++) {
        stand(n, t < 6 ? SPR_BIT_STRETCH : SPR_BIT_HAPPY, gx, gy - (signed int)((arc[t] * height) >> 4));
        sfx_freq(1, 0x0E00 + (unsigned int)arc[t] * 0x80);
        frame();
        if (ABORTED) return 1;
    }
    return pose(n, SPR_BIT_SQUASH, gx, gy, 5);
}

unsigned char walk(unsigned char n, signed int gx, signed int tx, signed int gy, unsigned int f1, unsigned int f2) {
    unsigned char t = 0;
    while (gx != tx) {
        gx += gx < tx ? (signed int)1 : (signed int)-1;
        stand(n, (t & 8) ? f2 : f1, gx, gy);
        if ((t & 7) == 0) sfx(1, 0x80, 0x0600, 0x00, 0x00, 1);   /* (a step) */
        t++;
        frame();
        if (ABORTED) return 1;
    }
    return 0;
}

void head_at(unsigned char n, unsigned int img, signed int px, signed int py) {
    spr_frame(n, img);
    spr_at(n, px - 16, py - 38);
}

static signed int toward(signed int a, signed int b, unsigned char v) {
    signed int d = b - a;
    if (d > (signed int)v) d = (signed int)v;
    if (d < -(signed int)v) d = -(signed int)v;
    return a + d;
}

unsigned char head_step(signed int *x, signed int *y, signed int tx, signed int ty, unsigned char v) {
    *x = toward(*x, tx, v);
    *y = toward(*y, ty, v);
    return (unsigned char)(*x == tx && *y == ty);
}

void led(unsigned char x, unsigned char y, unsigned char on) {
    scr_putc(x, y, 81, on ? 2 : 11);            /* (a ball: red lit, grey dark) */
}
