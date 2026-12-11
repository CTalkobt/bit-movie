/* term.h — the BASIC screen the story's unseen hand types on (text mode)
 *
 * Strings are cc45's PETSCII: letters either case show as capitals; '\r' or
 * '\n' a new line; RVS_ON / RVS_OFF (as strings) reverse the characters
 * between them. Each function that takes time returns 1 when SPACE or
 * RUN/STOP cut it short.
 */
#pragma once

#define RVS_ON  "\x12"
#define RVS_OFF "\x92"

#define TERM_BG     6
#define TERM_FG     1

extern unsigned char term_cols;              /* 40, or 80 for the start-up screen */
void term_wide(unsigned char on);             /* 80 columns, or 40 */
void term_at(unsigned char x, unsigned char y);
void term_open(void);                         /* the blue screen, empty, the cursor top left */
void term_print(const char *s);               /* at once */
unsigned char term_type(const char *s);       /* typed, a key at a time */
unsigned char term_idle(unsigned int frames); /* the cursor blinking */
unsigned char term_rub(unsigned char n);      /* n characters deleted, slowly */
void term_dirline(unsigned int blocks, const char *name, const char *type);   /* 12   "NAME"   PRG */
void term_cursor(unsigned char on);
void term_colour(unsigned char c);
unsigned char term_row(void);
unsigned char term_drive(unsigned int frames);   /* the drive working: its light, its sound */
/* the screen cleared, then a word in blocks: each font pixel k x k cells, centred on (mx, my) */
void term_big(const char *word, unsigned char k, unsigned char mx, unsigned char my, unsigned char colour);
unsigned char term_zoom(const char *word, unsigned char cx, unsigned char cy);   /* a word grows to fill the screen */
