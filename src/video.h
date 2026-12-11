/* video.h — the display, the frame, the keys, the palettes
 *
 * The VIC-IV in 320 x 200 with 16-bit characters (CHR16): characters 0-255
 * are the font's (one colour: the colour RAM's), characters from $100 are
 * full-colour (64 bytes each, at the character number x 64: PIC_CHAR,
 * TILE_CHAR). The screen RAM is at $C000, row_bytes a row.
 *
 * The show runs with interrupts off: frame() waits for the raster to reach
 * the bottom border, then plays the music's frame and reads the keys.
 */
#pragma once
#include "hw.h"

extern unsigned int frame_no;        /* frames since video_on, wrapping */
extern unsigned char key_skip;       /* SPACE: on to the next act */
extern unsigned char key_quit;       /* RUN/STOP: out of the show */
extern unsigned int row_bytes;       /* the screen RAM's bytes a row */
extern void (*freeze_hook)(void);    /* (tests, -DFREEZE: run each frame while the picture is held) */

#define ABORTED (key_skip | key_quit)

void video_on(void);
void video_off(void);
void frame(void);                            /* the next frame */
unsigned char wait(unsigned int n);          /* n frames; 1 when SPACE or RUN/STOP cut it short */
void wait_line(unsigned char line);          /* the raster at VIC-II line `line' (0-255) */

/* the screen */
void scr_layout(unsigned char cells);        /* cells a row (40; more for the RRB) */
void scr_wide(unsigned char on);   /* 80 columns (640 wide) or 40 */
void scr_fill(unsigned int ch, unsigned char colour);
void scr_put(unsigned char x, unsigned char y, unsigned int ch);
void scr_putc(unsigned char x, unsigned char y, unsigned int ch, unsigned char colour);
void col_put(unsigned char x, unsigned char y, unsigned char colour);
void col_row(unsigned char y, unsigned char colour);   /* a row's colour bytes */
void pic_show(void);                         /* every cell the picture's own character (PIC_CHAR + y * 40 + x) */
void border(unsigned char c);
void background(unsigned char c);

/* the characters' palette (bank 1): a copy kept here, shown at a level 0-16 */
extern unsigned char pal_r[256], pal_g[256], pal_b[256];
void pal_set(unsigned char i, unsigned char r, unsigned char g, unsigned char b);
void pal_load(unsigned long at, unsigned char first, unsigned int n);   /* n entries' R, G, B (3 runs of n bytes) */
void pal_show(unsigned char level);
void pal_range(unsigned char first, unsigned int n, unsigned char level);
void pal_mix(unsigned char t, unsigned char r, unsigned char g, unsigned char b);   /* t/16 of the way to a colour */
void pal_text(void);                         /* entries 0-15: the C64's colours */
void pal_hw(unsigned char i, unsigned char r, unsigned char g, unsigned char b);   /* one entry, now (not kept) */

/* the sprites' palette (bank 2): 16 colours a sprite (slot n: entries n * 16..) */
void spal_load(unsigned long at);           /* 16 entries' R, G, B, for every slot */
void spal_slot(unsigned char n, unsigned long at);   /* for slot n (spal_show shows it) */
void spal_show(unsigned char level);

/* the sprites: 16-colour, 16 pixels wide, `rows' tall; frame n's image at
   SPR_LIN + n * 64 * blocks */
void spr_setup(unsigned char n, unsigned char expand);
void spr_frame(unsigned char n, unsigned int image);
void spr_flat(unsigned char n, unsigned char on);       /* X expanded, Y not: squashed */   /* image: its 64-byte block in bank 1 from SPR_LIN */
void spr_at(unsigned char n, signed int x, signed int y);   /* screen pixels: (0, 0) is the top left */
void spr_off(unsigned char n);
void spr_all_off(void);

/* far memory */
void far_copy(unsigned long dst, unsigned long src, unsigned long len);
void far_fill(unsigned long dst, unsigned char v, unsigned long len);
