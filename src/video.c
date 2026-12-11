/* video.c — the display, the frame, the keys, the palettes (video.h)
 *
 * The VIC-IV setup is Sleepless's (m65_ThingsThatKeepMeUpAtNight/src/video.c)
 * without its edges: 320 x 200, CHR16 + FCLRHI, the screen at $C000.
 */
#include <dma.h>
#include <sprites.h>
#include "video.h"
#include "sound.h"

#define PAL_R(i) REG(0xD100 + (i))
#define PAL_G(i) REG(0xD200 + (i))
#define PAL_B(i) REG(0xD300 + (i))

/* $D070: characters in palette bank 1 (and their alternate), sprites in bank 2 */
#define PAL_SEL   (0x10 | 0x08 | 0x01)
#define EDIT_CHR  (0x40 | PAL_SEL)
#define EDIT_SPR  (0x80 | PAL_SEL)

unsigned int frame_no;
void (*freeze_hook)(void);
unsigned char key_skip, key_quit;
unsigned int row_bytes = 80;

unsigned char pal_r[256], pal_g[256], pal_b[256];
static unsigned char spr_r[128], spr_g[128], spr_b[128];   /* 8 slots of 16 */
static unsigned char saved[32];
static unsigned char held;                   /* the keys down last frame */

/* ---- far memory ---- */

void far_copy(unsigned long dst, unsigned long src, unsigned long len) {
    unsigned int n;
    while (len) {
        n = len > 0x8000UL ? 0x8000U : (unsigned int)len;
        dma_copy_far(dst, src, n);
        dst += n;
        src += n;
        len -= n;
    }
}

void far_fill(unsigned long dst, unsigned char v, unsigned long len) {
    unsigned int n;
    while (len) {
        n = len > 0x8000UL ? 0x8000U : (unsigned int)len;
        dma_fill_far(dst, n, v);
        dst += n;
        len -= n;
    }
}

/* ---- the frame ---- */

void wait_line(unsigned char line) {
    while (REG(0xD012) != line || (REG(0xD011) & 0x80)) {}
}

/* SPACE (row 7, bit 4) and RUN/STOP (row 7, bit 7), on CIA 1 */
static void keys(void) {
    unsigned char v, now;
    REG(0xDC02) = 0xFF;
    REG(0xDC03) = 0x00;
    REG(0xDC00) = 0x7F;
    v = REG(0xDC01);
    now = (unsigned char)(~v & 0x90);
    /* a press, not a key held from before */
    key_skip = (unsigned char)((now & ~held & 0x10) != 0);
    if (now & ~held & 0x80) key_quit = 1;
    held = now;
}

void frame(void) {
    while (REG(0xD012) == 252) {}
    wait_line(252);
    frame_no++;
#ifdef FREEZE                                   /* (tests: the picture held at frame FREEZE, for a screenshot) */
    if (frame_no >= FREEZE) {
        sound_off();
        for (;;) {
            if (freeze_hook) {                  /* (what a frame does in its raster time: still done) */
                wait_line(252);
                freeze_hook();
            }
        }
    }
#endif
    sound_frame();
    keys();
}

unsigned char wait(unsigned int n) {
    while (n--) {
        frame();
        if (ABORTED) return 1;
    }
    return 0;
}

/* ---- the screen ---- */

void scr_layout(unsigned char cells) {
    row_bytes = (unsigned int)cells * 2;
    REG(0xD058) = (unsigned char)row_bytes;
    REG(0xD059) = (unsigned char)(row_bytes >> 8);
    REG(0xD05E) = cells;
    REG(0xD063) = (unsigned char)(REG(0xD063) & 0xC0);
}

/* the VIC-IV's layout registers ($D048-$D05F), kept while in 80 columns */
static unsigned char narrow[24];

void scr_wide(unsigned char on) {
    unsigned char i;
    /* (the hot registers off: only the pixel width changes) */
    REG(0xD05D) = REG(0xD05D) & 0x7F;
    if (on) {
        for (i = 0; i < 24; i++) narrow[i] = REG(0xD048 + i);
        REG(0xD031) = REG(0xD031) | 0x80;
        scr_layout(80);
    } else {
        REG(0xD031) = REG(0xD031) & 0x7F;
        for (i = 0; i < 24; i++)
            if (i != 0x10 && i != 0x11 && i != 0x16) REG(0xD048 + i) = narrow[i];   /* (not the screen's row length or cells: set by the layout) */
        scr_layout(COLS);
    }
}

void scr_put(unsigned char x, unsigned char y, unsigned int ch) {
    unsigned char *p = SCREEN + (unsigned int)y * row_bytes + (unsigned int)x * 2;
    p[0] = (unsigned char)ch;
    p[1] = (unsigned char)(ch >> 8);
}

void col_put(unsigned char x, unsigned char y, unsigned char colour) {
    dma_fill_far(COLOR_LIN + (unsigned int)y * row_bytes + (unsigned int)x * 2 + 1, 1, colour);
}

void scr_putc(unsigned char x, unsigned char y, unsigned int ch, unsigned char colour) {
    scr_put(x, y, ch);
    col_put(x, y, colour);
}

void col_row(unsigned char y, unsigned char colour) {
    unsigned long at = COLOR_LIN + (unsigned int)y * row_bytes;
    dma_fill_far(at, row_bytes, 0);
    dma_fill_far_step(at + 1, 2, row_bytes >> 1, colour);
}

void scr_fill(unsigned int ch, unsigned char colour) {
    unsigned char *p = SCREEN;
    unsigned int i, n = row_bytes * ROWS;
    for (i = 0; i < n; i += 2) {
        p[i] = (unsigned char)ch;
        p[i + 1] = (unsigned char)(ch >> 8);
    }
    dma_fill_far(COLOR_LIN, n, 0);
    dma_fill_far_step(COLOR_LIN + 1, 2, n >> 1, colour);
}

void pic_show(void) {
    unsigned char x, y;
    unsigned int ch = PIC_CHAR;
    unsigned char *p;
    scr_layout(COLS);
    for (y = 0; y < ROWS; y++) {
        p = SCREEN + (unsigned int)y * row_bytes;
        for (x = 0; x < COLS; x++) {
            p[0] = (unsigned char)ch;
            p[1] = (unsigned char)(ch >> 8);
            p += 2;
            ch++;
        }
    }
    dma_fill_far(COLOR_LIN, ROWS * COLS * 2, 0);
}

void border(unsigned char c) { REG(0xD020) = c; }
void background(unsigned char c) { REG(0xD021) = c; }

/* ---- the palettes ---- */

static unsigned char nib(unsigned char v) {
    return (unsigned char)(v << 4 | v >> 4);
}

void pal_set(unsigned char i, unsigned char r, unsigned char g, unsigned char b) {
    pal_r[i] = r;
    pal_g[i] = g;
    pal_b[i] = b;
}

void pal_load(unsigned long at, unsigned char first, unsigned int n) {
    dma_copy_far((unsigned long)(unsigned int)(pal_r + first), at, n);
    dma_copy_far((unsigned long)(unsigned int)(pal_g + first), at + n, n);
    dma_copy_far((unsigned long)(unsigned int)(pal_b + first), at + n + n, n);
}

void pal_range(unsigned char first, unsigned int n, unsigned char level) {
    unsigned int i, e = first + n;
    REG(0xD070) = EDIT_CHR;
    if (level >= 16) {
        for (i = first; i < e; i++) {
            PAL_R(i) = nib(pal_r[i]);
            PAL_G(i) = nib(pal_g[i]);
            PAL_B(i) = nib(pal_b[i]);
        }
    } else {
        for (i = first; i < e; i++) {
            PAL_R(i) = nib((unsigned char)((pal_r[i] * level) >> 4));
            PAL_G(i) = nib((unsigned char)((pal_g[i] * level) >> 4));
            PAL_B(i) = nib((unsigned char)((pal_b[i] * level) >> 4));
        }
    }
    REG(0xD070) = PAL_SEL;
}

/* every entry mixed towards (r, g, b), t/16 of the way */
void pal_mix(unsigned char t, unsigned char r, unsigned char g, unsigned char b) {
    unsigned int i;
    unsigned char u = (unsigned char)(16 - t);
    REG(0xD070) = EDIT_CHR;
    for (i = 0; i < 256; i++) {
        PAL_R(i) = nib((unsigned char)((pal_r[i] * u + r * t) >> 4));
        PAL_G(i) = nib((unsigned char)((pal_g[i] * u + g * t) >> 4));
        PAL_B(i) = nib((unsigned char)((pal_b[i] * u + b * t) >> 4));
    }
    REG(0xD070) = PAL_SEL;
}

void pal_show(unsigned char level) {
    pal_range(0, 256, level);
}

void pal_hw(unsigned char i, unsigned char r, unsigned char g, unsigned char b) {
    REG(0xD070) = EDIT_CHR;
    PAL_R(i) = nib(r);
    PAL_G(i) = nib(g);
    PAL_B(i) = nib(b);
    REG(0xD070) = PAL_SEL;
}

/* the C64's colours (Pepto's), the text's */
static const unsigned char c64[48] = {
    0x00, 0x00, 0x00,  0xFF, 0xFF, 0xFF,  0x88, 0x39, 0x32,  0x67, 0xB6, 0xBD,
    0x8B, 0x3F, 0x96,  0x55, 0xA0, 0x49,  0x40, 0x31, 0x8D,  0xBF, 0xCE, 0x72,
    0x8B, 0x54, 0x29,  0x57, 0x42, 0x00,  0xB8, 0x69, 0x62,  0x50, 0x50, 0x50,
    0x78, 0x78, 0x78,  0x94, 0xE0, 0x89,  0x78, 0x69, 0xC4,  0x9F, 0x9F, 0x9F};

static unsigned char sys_r[16], sys_g[16], sys_b[16], sys_ok;

/* the MEGA65's own 16 (the system palette, bank 3), read once: the text's
   colours look as BASIC's do */
static void sys_read(void) {
    unsigned char i;
    REG(0xD070) = 0xC0 | PAL_SEL;
    for (i = 0; i < 16; i++) {
        sys_r[i] = nib(PAL_R(i));
        sys_g[i] = nib(PAL_G(i));
        sys_b[i] = nib(PAL_B(i));
    }
    REG(0xD070) = PAL_SEL;
    sys_ok = (unsigned char)((sys_r[1] | sys_g[1] | sys_b[1]) != 0);
}

void pal_text(void) {
    unsigned char i;
    for (i = 0; i < 16; i++) {
        if (sys_ok) pal_set(i, sys_r[i], sys_g[i], sys_b[i]);
        else pal_set(i, c64[i * 3], c64[i * 3 + 1], c64[i * 3 + 2]);
    }
}

void spal_slot(unsigned char n, unsigned long at) {
    unsigned char o = (unsigned char)(n * 16);
    dma_copy_far((unsigned long)(unsigned int)(spr_r + o), at, 16);
    dma_copy_far((unsigned long)(unsigned int)(spr_g + o), at + 16, 16);
    dma_copy_far((unsigned long)(unsigned int)(spr_b + o), at + 32, 16);
}

void spal_load(unsigned long at) {
    unsigned char n;
    for (n = 0; n < 8; n++) spal_slot(n, at);
}

void spal_show(unsigned char level) {
    unsigned char i;
    REG(0xD070) = EDIT_SPR;
    for (i = 0; i < 128; i++) {
        PAL_R(i) = nib((unsigned char)((spr_r[i] * level) >> 4));
        PAL_G(i) = nib((unsigned char)((spr_g[i] * level) >> 4));
        PAL_B(i) = nib((unsigned char)((spr_b[i] * level) >> 4));
    }
    REG(0xD070) = PAL_SEL;
}

/* ---- the sprites ---- */

void spr_setup(unsigned char n, unsigned char expand) {
    sprite_mode(n, SPRITE_16COLOR);
    sprite_color(n, 0);
    sprite_size(n, (unsigned char)(SPRITE_WIDE | (expand ? (SPRITE_EXPAND_X | SPRITE_EXPAND_Y) : 0)));
}

/* squashed flat: twice as wide, as tall as it is (or back to normal) */
void spr_flat(unsigned char n, unsigned char on) {
    sprite_size(n, (unsigned char)(SPRITE_WIDE | (on ? SPRITE_EXPAND_X : 0)));
}

void spr_frame(unsigned char n, unsigned int image) {
    sprite_image(n, SPR_LIN + (unsigned long)image * 64);
}

void spr_at(unsigned char n, signed int x, signed int y) {
    sprite_pos(n, (unsigned int)(x + SPRITE_X0), (unsigned int)(y + SPRITE_Y0));
    sprite_show(n);
}

void spr_off(unsigned char n) { sprite_hide(n); }

void spr_all_off(void) {
    unsigned char n;
    for (n = 0; n < 8; n++) sprite_hide(n);
}

/* ---- on and off ---- */

void video_on(void) {
    unsigned int scr = (unsigned int)SCREEN;
    REG(0xD02F) = 0x47;
    REG(0xD02F) = 0x53;
    saved[0] = REG(0xD031); saved[1] = REG(0xD054); saved[2] = REG(0xD058); saved[3] = REG(0xD059);
    saved[5] = REG(0xD05E); saved[6] = REG(0xD060); saved[7] = REG(0xD061);
    saved[8] = REG(0xD062); saved[9] = REG(0xD063); saved[10] = REG(0xD064); saved[11] = REG(0xD065);
    saved[12] = REG(0xD020); saved[13] = REG(0xD021); saved[14] = REG(0xD070); saved[15] = REG(0xD07B);
    saved[16] = REG(0xD068); saved[17] = REG(0xD069); saved[18] = REG(0xD06A);
    saved[19] = REG(0xD04E); saved[20] = REG(0xD04F);
    saved[4] = REG(0xD030);
    REG(0xD015) = 0;
    REG(0xD030) = saved[4] & 0xDF;              /* RAM at $C000-$CFFF: the screen */
    REG(0xD020) = 0;
    REG(0xD021) = 0;
    saved[24] = REG(0xD05D);
    saved[25] = REG(0xD016);
    saved[21] = REG(0xD011);
    /* 320 wide, 40 columns, with the hot registers on: the VIC-IV sets its
       side borders for it */
    REG(0xD05D) = REG(0xD05D) | 0x80;
    REG(0xD031) = (REG(0xD031) & 0x57) | 0x40;
    REG(0xD016) = REG(0xD016) | 0x08;
    REG(0xD05D) = REG(0xD05D) & 0x7F;
    saved[26] = REG(0xD04C);
    saved[27] = REG(0xD04D);
    REG(0xD04C) = REG(0xD05C);
    REG(0xD04D) = (REG(0xD04D) & 0xF0) | (REG(0xD05D) & 0x0F);
    REG(0xD031) = (REG(0xD031) & 0x57) | 0x40;  /* 320 x 200, FAST, no VIC-III attributes */
    REG(0xD054) = (REG(0xD054) & 0xEF) | 0x45;  /* CHR16 + FCLRHI, VFAST */
    scr_layout(COLS);
    REG(0xD07B) = ROWS;
    REG(0xD060) = (unsigned char)scr;
    REG(0xD061) = (unsigned char)(scr >> 8);
    REG(0xD062) = 0;
    REG(0xD064) = 0;
    REG(0xD065) = 0;
    REG(0xD068) = (unsigned char)FONT_LIN;      /* the font, copied from the ROM's ($2D000) */
    REG(0xD069) = (unsigned char)(FONT_LIN >> 8);
    REG(0xD06A) = (unsigned char)(FONT_LIN >> 16);
    far_copy(FONT_LIN, 0x2D000UL, 0x800);
    scr_fill(32, 0);
    sys_read();
    sprite_init();
    sprite_palette_bank(2);
    REG(0xD070) = PAL_SEL;
    pal_text();
    pal_show(16);
    held = 0xFF;                                /* (the RETURN of RUN still down) */
}

void video_off(void) {
    sprite_done();
    REG(0xD015) = 0;
    REG(0xD070) = saved[14];
    REG(0xD054) = saved[1];
    REG(0xD058) = saved[2]; REG(0xD059) = saved[3];
    REG(0xD05E) = saved[5];
    REG(0xD060) = saved[6]; REG(0xD061) = saved[7]; REG(0xD062) = saved[8]; REG(0xD063) = saved[9];
    REG(0xD064) = saved[10]; REG(0xD065) = saved[11];
    REG(0xD068) = saved[16]; REG(0xD069) = saved[17]; REG(0xD06A) = saved[18];
    REG(0xD04E) = saved[19]; REG(0xD04F) = saved[20];
    REG(0xD07B) = saved[15];
    REG(0xD016) = saved[25];
    REG(0xD011) = saved[21];
    REG(0xD04C) = saved[26];
    REG(0xD04D) = saved[27];
    REG(0xD05D) = saved[24];
    REG(0xD031) = saved[0];
    REG(0xD020) = saved[12]; REG(0xD021) = saved[13];
    REG(0xD030) = saved[4];
    dma_fill_far(COLOR_LIN, 4000, 1);
}
