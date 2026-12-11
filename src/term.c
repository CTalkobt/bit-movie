/* term.c — the BASIC screen (term.h)
 *
 * Technique (act 1, and the interludes between the acts): text mode. Every
 * cell a character of the ROM's font, the cursor a reversed space that
 * blinks; the "camera" dives into a word by drawing it again with each of
 * the font's pixels a block of cells, bigger each frame.
 */
#include <dma.h>
#include "video.h"
#include "sound.h"
#include "term.h"

static unsigned char cx, cy, rvs, fg = TERM_FG;
unsigned char term_cols = COLS;
static unsigned char cur_on, under;

static unsigned char code(unsigned char c) {
    if ((c >= 0x41 && c <= 0x5A) || (c >= 0xC1 && c <= 0xDA)) return (unsigned char)(c & 0x1F);
    if (c >= 0x20 && c <= 0x3F) return c;
    if (c == 0x40) return 0;
    return 32;
}

static unsigned char peek(unsigned char x, unsigned char y) {
    return SCREEN[(unsigned int)y * row_bytes + (unsigned int)x * 2];
}

void term_cursor(unsigned char on) {
    if (on == cur_on) return;
    if (on) {
        under = peek(cx, cy);
        scr_put(cx, cy, (unsigned int)(under ^ 0x80));
        col_put(cx, cy, fg);
    } else {
        scr_put(cx, cy, under);
    }
    cur_on = on;
}

void term_colour(unsigned char c) { fg = c; }
unsigned char term_row(void) { return cy; }

void term_open(void) {
    scr_layout(term_cols);
    border(TERM_BG);
    background(TERM_BG);
    scr_fill(32, fg);
    cx = cy = 0;
    rvs = 0;
    cur_on = 0;
}

void term_wide(unsigned char on) {
    term_cols = on ? 80 : COLS;
    scr_wide(on);
}

void term_at(unsigned char x, unsigned char y) {
    cx = x;
    cy = y;
}

static void scroll(void) {
    unsigned int n = (unsigned int)(ROWS - 1) * row_bytes;
    dma_copy((void *)SCREEN, (const void *)(SCREEN + row_bytes), n);
    far_copy(COLOR_LIN, COLOR_LIN + row_bytes, n);
    dma_fill_far(COLOR_LIN + n, row_bytes, 0);
    dma_fill_far_step(COLOR_LIN + n + 1, 2, term_cols, fg);
    {
        unsigned char x;
        for (x = 0; x < term_cols; x++) scr_put(x, ROWS - 1, 32);
    }
}

static void newline(void) {
    cx = 0;
    rvs = 0;
    if (cy < ROWS - 1) cy++;
    else scroll();
}

static void out(unsigned char c) {
    unsigned char was = cur_on;
    term_cursor(0);
    if (c == 0x0D || c == 0x0A) newline();
    else if (c == 0x12) rvs = 0x80;
    else if (c == 0x92) rvs = 0;
    else {
        scr_putc(cx, cy, (unsigned int)(code(c) | rvs), fg);
        if (++cx >= term_cols) newline();
    }
    if (was) term_cursor(1);
}

void term_print(const char *s) {
    while (*s) out((unsigned char)*s++);
}

/* a directory line: blocks, the name in quotes, the type in its column */
void term_dirline(unsigned int blocks, const char *name, const char *type) {
    char num[6];
    unsigned char n = 0, i, w = 0;
    do {
        num[n++] = (char)(0x30 + blocks % 10);
        blocks /= 10;
    } while (blocks);
    for (i = n; i < 4; i++) out(' ');            /* (right-aligned in 4 columns, then a space: BASIC 65's DIR) */
    while (n) out((unsigned char)num[--n]);
    out(' ');
    out('"');
    while (name[w]) out((unsigned char)name[w++]);
    out('"');
    for (; w < (type[0] == '*' ? 16 : 17); w++) out(' ');   /* (a splat: the file never closed, a '*' before its type) */
    term_print(type);
    out(0x0D);
}

unsigned char term_idle(unsigned int frames) {
    while (frames--) {
        term_cursor((unsigned char)((frame_no & 31) < 16));
        frame();
        if (ABORTED) return 1;
    }
    return 0;
}

unsigned char term_type(const char *s) {
    unsigned char c, d;
    term_cursor(1);
    while ((c = (unsigned char)*s++) != 0) {
        d = (unsigned char)(4 + (frame_rand() & 7));
        if (c == 0x0D || c == 0x0A) d += 12;      /* a breath before RETURN */
        if (c == 0x20) d += 3;
        if (wait(d)) return 1;
        sfx_click();
        term_cursor(0);
        out(c);
        term_cursor(1);
    }
    return 0;
}

unsigned char term_rub(unsigned char n) {
    while (n--) {
        if (wait((unsigned int)(10 + (frame_rand() & 7)))) return 1;
        sfx_click();
        term_cursor(0);
        if (cx) cx--;
        scr_put(cx, cy, 32);
        term_cursor(1);
    }
    return 0;
}

unsigned char term_drive(unsigned int frames) {
    unsigned char r;
    term_cursor(0);
    sfx_drive(1);
    r = wait(frames);
    sfx_drive(0);
    return r;
}

/* the word drawn at scale k (cells a font pixel), centred on (cx, cy) in
   half cells; the font is the ROM's, in bank 1 (FONT_LIN) */
static unsigned char glyph[8];

void term_big(const char *word, unsigned char k, unsigned char mx, unsigned char my, unsigned char colour) {
    unsigned char n = 0, i, r, b, x, y;
    signed int left, top, px, py;
    const char *w = word;
    while (*w++) n++;
    left = (signed int)mx - (signed int)((unsigned int)n * 8 * k / 2);
    top = (signed int)my - (signed int)(4 * k);
    scr_fill(32, colour);
    for (i = 0; i < n; i++) {
        dma_copy_far((unsigned long)(unsigned int)glyph, FONT_LIN + (unsigned int)code((unsigned char)word[i]) * 8, 8);
        for (r = 0; r < 8; r++) {
            for (b = 0; b < 8; b++) {
                if (!(glyph[r] & (0x80 >> b))) continue;
                px = left + (signed int)((unsigned int)(i * 8 + b) * k);
                py = top + (signed int)((unsigned int)r * k);
                for (y = 0; y < k; y++) {
                    if (py + (signed int)y < 0 || py + (signed int)y >= ROWS) continue;
                    for (x = 0; x < k; x++) {
                        if (px + (signed int)x < 0 || px + (signed int)x >= COLS) continue;
                        scr_put((unsigned char)(px + x), (unsigned char)(py + y), 160);
                    }
                }
            }
        }
    }
}

unsigned char term_zoom(const char *word, unsigned char zx, unsigned char zy) {
    unsigned char k;
    signed int mx = zx, my = zy;
    term_cursor(0);
    for (k = 1; k <= 24; k++) {
        /* the centre drifts to the screen's, the word grows past the edges */
        mx = mx + ((signed int)20 - mx) / 3;
        my = my + ((signed int)12 - my) / 3;
        term_big(word, k, (unsigned char)mx, (unsigned char)my, TERM_FG);
        if (wait(k < 4 ? 6 : 3)) return 1;
    }
    return 0;
}
