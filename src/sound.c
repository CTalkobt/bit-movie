/* sound.c — the effects and the music (sound.h)
 *
 * The music player is Sleepless's (src/music.c there): three voices, each
 * its own byte stream, read by DMA from attic RAM as it plays.
 *   0      frames a tick
 *   1      voices (1-3)
 *   2-13   a voice's stream's start and its loop's start (offsets, 16-bit)
 *   14     its instruments, 6 bytes each: waveform, AD, SR, pulse width
 *          (2), gap (ticks released before the note ends)
 * A stream's events: n d (n 0-$7F) note n (MIDI) for d ticks; $80 d a
 * rest; $81 i instrument i; $FE back to the loop's start; $FF the end.
 */
#include <dma.h>
#include "hw.h"
#include "assets.h"
#include "sound.h"

#define ENDED 0xFFFFU

unsigned char music_on;
static unsigned char vol = 10;
static unsigned long tune;
static unsigned char fpt, tick, nv;
static unsigned int pos[3], loop[3];
static unsigned char left[3], wave[3], gap[3];

/* C6-B6 (MIDI 84-95) at the PAL SID's clock; lower octaves shifted down */
static const unsigned int top[12] = {17820, 18880, 20003, 21192, 22452, 23787,
                                     25202, 26700, 28288, 29970, 31752, 33640};

static void mput(unsigned char v, unsigned char r, unsigned char x) {
    unsigned int at = 0xD420U + (unsigned int)v * 7 + r;
    REG(at) = x;                                /* SID 2: left */
    REG(at + 0x40) = x;                         /* SID 4: right */
}

static void get(unsigned char *b, unsigned int at, unsigned char n) {
    dma_copy_far((unsigned long)(unsigned int)b, tune + at, n);
}

static void event(unsigned char v) {
    unsigned char b[6], n, s;
    unsigned int f;
    for (;;) {
        get(b, pos[v], 2);
        if (b[0] == 0xFE) {
            pos[v] = loop[v];
            continue;
        }
        if (b[0] == 0xFF) {
            pos[v] = ENDED;
            mput(v, 4, wave[v]);
            return;
        }
        pos[v] += 2;
        if (b[0] == 0x81) {
            get(b, (unsigned int)14 + b[1] * 6, 6);
            wave[v] = b[0];
            mput(v, 5, b[1]);
            mput(v, 6, b[2]);
            mput(v, 2, b[3]);
            mput(v, 3, b[4]);
            gap[v] = b[5];
            continue;
        }
        left[v] = b[1];
        if (b[0] == 0x80) return;
        n = b[0];
        for (s = 0; n < 84; s++) n += 12;
        if (n > 95) n = 95;
        f = top[n - 84] >> s;
        mput(v, 4, wave[v]);
        mput(v, 0, (unsigned char)f);
        mput(v, 1, (unsigned char)(f >> 8));
        mput(v, 4, (unsigned char)(wave[v] | 1));
        return;
    }
}

void music_volume(unsigned char v) {
    vol = v;
    REG(0xD438) = v;
    REG(0xD478) = v;
}

void music_play(unsigned char n) {
    unsigned char h[14], v;
    unsigned char *p = h + 2;
    tune = MUSIC_AT;
    get(h, (unsigned int)n * 2, 2);
    tune = MUSIC_AT + (h[0] | (unsigned int)h[1] << 8);
    get(h, 0, 14);
    fpt = h[0];
    nv = h[1];
    tick = 1;
    for (v = 0; v < 3; v++) {
        mput(v, 4, 0);
        pos[v] = p[0] | (unsigned int)p[1] << 8;
        loop[v] = p[2] | (unsigned int)p[3] << 8;
        if (v >= nv) pos[v] = ENDED;
        p += 4;
        left[v] = 1;
        gap[v] = 0;
        wave[v] = 0x10;
    }
    music_volume(vol);
    music_on = 1;
}

void music_stop(void) {
    unsigned char v;
    music_on = 0;
    for (v = 0; v < 3; v++) mput(v, 4, 0);
}

static void music_step(void) {
    unsigned char v, live = 0;
    if (--tick) return;
    tick = fpt;
    for (v = 0; v < nv; v++) {
        if (pos[v] == ENDED) continue;
        live = 1;
        if (!--left[v]) event(v);
        else if (left[v] == gap[v]) mput(v, 4, wave[v]);
    }
    if (!live) music_on = 0;
}

/* ---- the effects: SID 1 (left) and SID 3 (right) ---- */

static unsigned char held[3], ewave[3];
static unsigned char drive, drive_t;

static void eput(unsigned char v, unsigned char r, unsigned char x) {
    unsigned int at = 0xD400U + (unsigned int)v * 7 + r;
    REG(at) = x;
    REG(at + 0x40) = x;
}

void sfx(unsigned char v, unsigned char wave, unsigned int freq, unsigned char ad, unsigned char sr,
         unsigned char frames) {
    eput(v, 4, 0);
    eput(v, 0, (unsigned char)freq);
    eput(v, 1, (unsigned char)(freq >> 8));
    eput(v, 2, 0x00);
    eput(v, 3, 0x08);
    eput(v, 5, ad);
    eput(v, 6, sr);
    eput(v, 4, (unsigned char)(wave | 1));
    ewave[v] = wave;
    held[v] = frames;
}

void sfx_freq(unsigned char v, unsigned int freq) {
    eput(v, 0, (unsigned char)freq);
    eput(v, 1, (unsigned char)(freq >> 8));
}

void sfx_click(void) {
    sfx(0, 0x80, 0x6000 + (frame_rand() & 0x0FFF), 0x00, 0x00, 1);
}

void sfx_drive(unsigned char on) {
    drive = on;
    if (on) {
        sfx(2, 0x10, 0x0300, 0x8A, 0x6A, 255);  /* the motor: a soft low hum (triangle, filtered) */
        drive_t = 0;
    } else {
        eput(2, 4, 0x40);
        held[2] = 0;
    }
}

static unsigned char rnd = 0x5A;

unsigned char frame_rand(void) {
    rnd = (unsigned char)((rnd << 1) | (((rnd >> 7) ^ (rnd >> 5) ^ (rnd >> 4) ^ (rnd >> 3)) & 1));
    return rnd;
}

void sound_frame(void) {
    unsigned char v;
    for (v = 0; v < 3; v++)
        if (held[v] && held[v] != 255 && !--held[v]) eput(v, 4, ewave[v]);
    if (drive) {
        if (++drive_t >= 9) {                   /* the head stepping */
            drive_t = (unsigned char)(frame_rand() & 3);
            sfx(1, 0x80, 0x1800, 0x00, 0x30, 1);
        }
    }
    if (music_on) music_step();
}

void sound_init(void) {
    unsigned char i;
    for (i = 0; i < 0x20; i++) {
        REG(0xD400 + i) = 0;
        REG(0xD420 + i) = 0;
        REG(0xD440 + i) = 0;
        REG(0xD460 + i) = 0;
    }
    /* the effects' third voice (the motor, the rumbles, the rush) through
       each SID's low-pass filter: their edges taken off */
    REG(0xD415) = 0x00;
    REG(0xD416) = 0x28;
    REG(0xD417) = 0x24;
    REG(0xD455) = 0x00;
    REG(0xD456) = 0x28;
    REG(0xD457) = 0x24;
    REG(0xD418) = 0x1F;
    REG(0xD458) = 0x1F;
    music_volume(vol);
}

void sound_off(void) {
    music_stop();
    drive = 0;
    sound_init();
    REG(0xD418) = 0;
    REG(0xD458) = 0;
    REG(0xD438) = 0;
    REG(0xD478) = 0;
}
