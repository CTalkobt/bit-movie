/* main.c — DISK FULL: a wordless story for the MEGA65 (DESIGN.md)
 *
 * The data (BITDATA1..n) loads into attic RAM first, with the KERNAL; then
 * the show takes the machine (interrupts off) and plays the acts in turn.
 * SPACE skips to the next act, RUN/STOP ends the show. At the end the
 * machine goes back to BASIC as it was.
 *
 * -DFIRST_ACT=n starts at act n (0-9: the interludes go with the act
 * before them), for working on one.
 */
#include <dma.h>
#include <unpack.h>
#include <stdio.h>
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "term.h"

#ifndef FIRST_ACT
#define FIRST_ACT 0
#endif

extern unsigned char load_name[16];
extern unsigned char load_len;
extern unsigned char load_bank;
unsigned char load_file(void);

static unsigned char load_data(void) {
    unsigned char k;
    static const unsigned char base[7] = {0x42, 0x49, 0x54, 0x44, 0x41, 0x54, 0x41};   /* BITDATA (PETSCII) */
    for (k = 0; k < 7; k++) load_name[k] = base[k];
    load_len = 8;
    load_bank = 4;
    for (k = 1; k <= DATA_FILES; k++) {
        load_name[7] = (unsigned char)(0x30 + k);
        if (!load_file()) return 0;
        unpack(0x40000UL);
    }
    return 1;
}

/* attic RAM is there when what's written to it reads back */
static unsigned char attic_check(void) {
    unsigned char probe[4], i;
    for (i = 0; i < 4; i++) probe[i] = (unsigned char)(0xA5 ^ (i * 0x3B));
    dma_copy_far(0x87FFFF0UL, (unsigned long)(unsigned int)probe, 4);
    for (i = 0; i < 4; i++) probe[i] = 0;
    dma_copy_far((unsigned long)(unsigned int)probe, 0x87FFFF0UL, 4);
    for (i = 0; i < 4; i++)
        if (probe[i] != (unsigned char)(0xA5 ^ (i * 0x3B))) return 0;
    return 1;
}

/* ---- shared by the acts ---- */

void act_clear(void) {
    if (term_cols != COLS) term_wide(0);        /* (40 columns again, after act 1's start-up screen) */
    spr_all_off();
    pal_text();
    pal_show(16);
    scr_layout(COLS);
    border(0);
    background(0);
    scr_fill(32, 0);
    sfx_drive(0);
}

void fade_out(unsigned char fps) {
    signed char l;
    for (l = 15; l >= 0; l--) {
        pal_show((unsigned char)l);
        spal_show((unsigned char)l);
        if (wait(fps)) break;
    }
    pal_show(0);
    spal_show(0);
}

void fade_in(unsigned char fps) {
    unsigned char l;
    for (l = 1; l <= 16; l++) {
        pal_show(l);
        spal_show(l);
        if (wait(fps)) break;
    }
    pal_show(16);
    spal_show(16);
}

typedef void (*act_fn)(void);
#define NACTS 14   /* (cc45: sizeof an array of function pointers sized by its initializer is 0) */
static const act_fn acts[NACTS] = {
    act0_title, act1_boot, act2_platter, act3_birth, inter_dir1, act4_neighbours, act5_rush, act6_full, inter_full,
    act7_scratch, inter_copy, act8_rescue, act9_home, inter_end};
/* where act n (0-9) starts in acts[] */
static const unsigned char act_at[10] = {0, 1, 2, 3, 5, 6, 7, 9, 11, 12};

int main(void) {
    unsigned char i;
    if (!attic_check()) {
        puts("DISK FULL NEEDS THE MEGA65'S ATTIC RAM.");
        return 1;
    }
    puts("LOADING...");
    if (!load_data()) {
        puts("?FILE NOT FOUND: BITDATA");
        return 1;
    }
    __asm__("sei");
    far_copy(ATTIC_BANK1, 0x10000UL, 0xF800UL);  /* BASIC's bank 1, for the way out */
    far_copy(SPR_LIN, SPRITES_AT, SPRITES_LEN);
    video_on();
    sound_init();
    spal_load(SPAL_BIT_AT);
    spal_show(16);
    for (i = act_at[FIRST_ACT]; i < NACTS; i++) {
        key_skip = 0;
        acts[i]();
        if (key_quit) break;
    }
    sound_off();
    video_off();
    far_copy(0x10000UL, ATTIC_BANK1, 0xF800UL);
    __asm__("cli");
    putchar(147);
    return 0;
}
