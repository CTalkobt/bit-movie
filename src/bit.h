/* bit.h — BIT and the other files as sprites (16-colour, expanded: 32 x 42
 * pixels; a frame's feet at its bottom rows), placed by the point they
 * stand on
 */
#pragma once

#define BIT_SPR   0           /* BIT's sprite (and its colours: slot 0) */
#define NOTE_SPR  1           /* NOTE's */

/* sprite n showing image `img' (SPR_*), standing on (gx, gy) */
void stand(unsigned char n, unsigned int img, signed int gx, signed int gy);
/* a sprite slot's colours: one of the SPAL_* tints (the rest of the palette shared) */
void tint(unsigned char n, unsigned long spal_at);
/* frames of BIT held still in one pose (blinking now and then); 1 when cut short */
unsigned char pose(unsigned char n, unsigned int img, signed int gx, signed int gy, unsigned int frames);
/* a hop where it stands: squash, up, down, squash; 1 when cut short */
unsigned char hop(unsigned char n, signed int gx, signed int gy, unsigned char height);
/* a walk from gx to tx (one pixel a frame); 1 when cut short */
unsigned char walk(unsigned char n, signed int gx, signed int tx, signed int gy, unsigned int f1, unsigned int f2);

/* the drive's read/write head (expanded): its glow's tip at (px, py) */
void head_at(unsigned char n, unsigned int img, signed int px, signed int py);
/* one step of the head from (*x, *y) towards (tx, ty), at most `v' pixels
   each way; 1 when it's there */
unsigned char head_step(signed int *x, signed int *y, signed int tx, signed int ty, unsigned char v);
/* the drive's light: a ball in the text's cell (x, y), lit or dark */
void led(unsigned char x, unsigned char y, unsigned char on);
