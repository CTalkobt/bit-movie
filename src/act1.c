/* act1.c — act 1, BOOT: the empty disk, and BIT saved to it
 *
 * Technique: text mode (term.c). The unseen hand types DIR, then
 * SAVE "BIT"; while the drive works, the camera dives into the word.
 */
#include "video.h"
#include "sound.h"
#include "term.h"
#include "acts.h"
#include "hw.h"

/* ---- the MEGA65's start-up screen (80 columns) ---- */

/* the rainbow's stripes, top to bottom: their colours (palette 16-21), and
   how many solid cells each has before its slanted end (3 cells) */
static const unsigned char stripe_rgb[18] = {
    255, 0, 0,   255, 110, 0,   255, 240, 0,   0, 230, 0,   150, 150, 240,   240, 0, 240};
static const unsigned char stripe_w[6] = {19, 16, 13, 10, 8, 6};
#define LOGO_CHAR PIC_CHAR                 /* 4 full-colour characters a stripe: solid, then the slant's 3 */

static unsigned char cell[64];

static void logo(void) {
    unsigned char s, k, x, y;
    for (s = 0; s < 6; s++) {
        pal_set((unsigned char)(16 + s), stripe_rgb[s * 3], stripe_rgb[s * 3 + 1], stripe_rgb[s * 3 + 2]);
        for (k = 0; k < 4; k++) {
            /* k 0: solid; 1-3: the slant, its edge 3 pixels further left each line */
            for (y = 0; y < 8; y++)
                for (x = 0; x < 8; x++)
                    cell[y * 8 + x] = (unsigned char)((k == 0 || (unsigned char)((k - 1) * 8 + x) < (unsigned char)(24 - 3 * y)) ? 16 + s : 0);
            far_copy(PIC_LIN + (unsigned int)(s * 4 + k) * 64, (unsigned long)(unsigned int)cell, 64);
        }
        for (x = 0; x < stripe_w[s]; x++) scr_putc(x, s, LOGO_CHAR + s * 4, 0);
        for (k = 1; k < 4; k++) scr_putc((unsigned char)(stripe_w[s] + k - 1), s, LOGO_CHAR + s * 4 + k, 0);
    }
    pal_show(16);
}

static void startup(void) {
    term_wide(1);
    term_open();
    logo();
    term_at(26, 1);
    term_print("THE MEGA65 PERSONAL COMPUTER SYSTEM");
    term_at(21, 3);
    term_print("(C) 2021 MEGA, 1991 COMMODORE, 1977 MICROSOFT");
    term_at(23, 5);
    term_print("BASIC 65 V95-86053209 10-DEC-2026 08:00:00");
    term_at(0, 7);
}

void act1_boot(void) {
    unsigned char row;
    act_clear();
    if (wait(40)) return;
    startup();
    term_print("READY.\r");
    if (term_idle(100)) return;
    if (term_type("DIR\r")) return;
    if (term_drive(60)) return;
    term_print("   0 " RVS_ON "\"MY DISK         \" 01 3D" RVS_OFF "\r");
    term_print("3160 BLOCKS FREE\r\rREADY.\r");
    if (term_idle(150)) return;
    if (term_type("SAVE \"BIT\"\r")) return;
    if (wait(10)) return;
    term_print("\rSAVING BIT\r");
    row = (unsigned char)(term_row() - 1);
    sfx_drive(1);
    if (term_idle(70)) return;
    term_cursor(0);
    term_wide(0);                               /* (the dive: in 40 columns, the word's blocks bigger) */
    if (term_zoom("BIT", 4, row)) return;
    /* through the word's white into the dark of the drive */
    border(1);
    background(1);
    scr_fill(32, 1);
    if (wait(4)) return;
    border(0);
    background(0);
    wait(20);
}
