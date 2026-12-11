/* sound.h — the effects (SIDs 1 and 3: both sides) and the music (SIDs 2
 * and 4), stepped once a frame by frame()
 *
 * The music's tunes are made by tools/gen_music.py of assets/music.txt
 * (tune45's text: `tune45 play assets/music.txt --tune <name>` plays one on
 * the PC) and kept in attic RAM (MUSIC_AT, assets.h).
 */
#pragma once
#include "tunes.h"

void sound_init(void);
void sound_off(void);
void sound_frame(void);

/* the music */
void music_play(unsigned char n);   /* tune n (TUNE_*) from its start */
void music_stop(void);
void music_volume(unsigned char v); /* 0-15 */
extern unsigned char music_on;

/* the effects: voice 0-2, a waveform (0x10 tri, 0x20 saw, 0x40 pulse,
   0x80 noise), a frequency (the SID's register), the envelope, frames
   held (the gate then goes off: the release) */
void sfx(unsigned char v, unsigned char wave, unsigned int freq, unsigned char ad, unsigned char sr,
         unsigned char frames);
void sfx_freq(unsigned char v, unsigned int freq);   /* (a slide: change it as it sounds) */
void sfx_click(void);               /* a key */
void sfx_drive(unsigned char on);   /* the drive's motor: a hum and the head's ticks */
unsigned char frame_rand(void);    /* a pseudo-random byte */
