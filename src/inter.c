/* inter.c — the interludes: back out at the BASIC screen, where the unseen
 * hand types (text mode, term.c), between the acts inside the disk
 */
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "acts.h"
#include "term.h"
#include "bit.h"

/* (BASIC 65's DIR, as on the MEGA65: the blocks right-aligned in 4
   columns, the type in column 24, BLOCKS FREE without a full stop, and a
   blank line before READY.) */
#define HEADER  "   0 " RVS_ON "\"MY DISK         \" 01 3D" RVS_OFF "\r"
#define BIT_LN  "   1 \"BIT\"              PRG\r"
#define NOTE_LN "   1 \"NOTE\"             SEQ\r"

/* the BASIC screen as the MEGA65 has it: 80 columns */
static void basic_screen(void) {
    act_clear();
    term_wide(1);
    term_open();
}

/* after act 3: BIT is on the disk; and then a friend */
void inter_dir1(void) {
    basic_screen();
    term_print("SAVE \"BIT\"\r\rSAVING BIT\rREADY.\r");
    if (term_idle(80)) return;
    if (term_type("DIR\r")) return;
    if (term_drive(40)) return;
    term_print(HEADER BIT_LN "3159 BLOCKS FREE\r\rREADY.\r");
    if (term_idle(120)) return;
    /* (",S": the DOS makes it a sequential file; SAVE alone makes a PRG) */
    if (term_type("SAVE \"NOTE,S\"\r")) return;
    term_print("\rSAVING NOTE,S\r");
    if (term_drive(40)) return;
    term_print("READY.\r");
    term_idle(30);
}

/* the names the saves go by, quicker and quicker, in act 6's interlude */
static const char *const names[] = {
    "GAME", "PIC1", "PIC2", "TUNE", "LETTER", "GAME2", "PIC3", "BACKUP", "BACKUP2", "SCORES", "PIC4",
    "DEMO", "GAME3", "OLD", "NEW", "NEWER", "NEWEST", "FINAL", "FINAL2", "REALLYFINAL"};
#define NNAMES 20
/* what was saved before them (a disk holds a name once) */
static const char *const older[] = {
    "SPRITES", "MAP1", "MAP2", "INTRO", "NOTES2", "TEST", "TEST2", "COPY OF GAME", "LEVELS", "SOUNDS", "SHIP",
    "TITLE", "FONT", "HISCORE", "DRAFT", "DRAFT2", "TODO", "MUSIC", "LOGO", "WIP"};

/* after act 6: the disk is full; the hand looks at what's there, and
   starts to type the name it means to scratch */
void inter_full(void) {
    unsigned char i, k;
    basic_screen();
    for (i = 0; i < NNAMES; i++) {
        term_print("SAVE \"");
        term_print(names[i]);
        term_print("\"\r\rSAVING ");
        term_print(names[i]);
        term_print("\rREADY.\r");
        sfx_click();
        if (wait((unsigned int)(i < 6 ? 8 : 3))) return;
    }
    if (term_type("SAVE \"MEGAGAME\"\r")) return;
    term_print("\rSAVING MEGAGAME\r");
    if (term_drive(50)) return;
    sfx(0, 0x10, 0x0900, 0x0A, 0x00, 12);          /* (the error: a dull bonk) */
    /* (what BASIC 65 says when a SAVE runs out of disk, in its orange; the
       drive's own status says why) */
    term_colour(8);
    term_print("\r?FILE NOT OPEN ERROR\r");
    term_colour(TERM_FG);
    term_print("READY.\r");
    if (term_idle(100)) return;
    if (term_type("PRINT DS$\r")) return;
    term_print("72,DISK FULL,00,00\rREADY.\r");
    if (term_idle(150)) return;
    /* what is all this? */
    if (term_type("DIR\r")) return;
    if (term_drive(20)) return;
    term_print(HEADER BIT_LN NOTE_LN);
    for (k = 0; k < 2; k++)
        for (i = 0; i < NNAMES; i++) {
            term_dirline((unsigned int)(9 + (i + k * 3) * 7 % 40), k ? names[i] : older[i], "PRG");
            if (wait(2)) return;
        }
    term_dirline(0, "MEGAGAME", "*PRG");          /* (what's left of the save: a splat file) */
    term_print("   0 BLOCKS FREE\r\rREADY.\r");
    if (term_idle(120)) return;
    /* something has to go */
    if (term_type("SCRATCH \"BI")) return;
    term_idle(60);
}

/* after act 7: the name rubbed out, and a second drive */
void inter_copy(void) {
    basic_screen();
    term_print("   0 BLOCKS FREE\r\rREADY.\rSCRATCH \"BI");
    if (term_idle(100)) return;
    if (term_rub(1)) return;
    if (term_idle(60)) return;
    if (term_rub(10)) return;
    if (term_idle(80)) return;
    if (term_type("COPY \"BIT\",U8 TO U9\r")) return;
    if (term_drive(50)) return;
    term_print("READY.\r");
    if (term_idle(70)) return;
    /* and BIT's not going alone */
    if (term_type("COPY \"NOTE\",U8 TO U9\r")) return;
    if (term_drive(50)) return;
}

/* the end: the new disk's directory */
void inter_end(void) {
    unsigned int t;
    basic_screen();
    term_print("READY.\r");
    if (term_idle(60)) return;
    if (term_type("DIR U9\r")) return;
    if (term_drive(40)) return;
    term_print("   0 " RVS_ON "\"NEW DISK        \" 02 3D" RVS_OFF "\r" BIT_LN NOTE_LN "3158 BLOCKS FREE\r\rREADY.\r");
    if (term_idle(100)) return;
    /* and the two of them peep out beside their names */
    spal_load(SPAL_BIT_AT);
    spal_slot(NOTE_SPR, SPAL_NOTE_AT);
    spal_show(16);
    spr_setup(BIT_SPR, 0);
    spr_setup(NOTE_SPR, 0);
    /* (the listing's lines: BIT's on row 3, NOTE's on row 4; a body's
       bottom row is the sprite's 18th) */
    for (t = 0; t < 400; t++) {
        if (t == 0 || t == 40) sfx(2, 0x10, t ? 0x2B00 : 0x2200, 0x0A, 0x00, 3);
        spr_frame(BIT_SPR, (t > 120 && t < 170) ? SPR_BIT_HAPPY : SPR_BIT_IDLE);
        spr_at(BIT_SPR, 116, 3 * 8 + 9 - 18);   /* (just past the type column: 80 columns, 4 pixels each) */
        if (t >= 40) {
            spr_frame(NOTE_SPR, (t > 150 && t < 200) ? SPR_NOTE_HAPPY : SPR_NOTE_IDLE);
            spr_at(NOTE_SPR, 136, 4 * 8 + 9 - 18);
        }
        term_cursor((unsigned char)((frame_no & 31) < 16));
        frame();
        if (ABORTED) return;
    }
    fade_out(4);
    spr_all_off();
}
