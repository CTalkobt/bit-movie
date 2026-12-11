/* acts.h — the story's acts (DESIGN.md), each its own technique
 *
 * Each runs to its end, or until SPACE (key_skip: on to the next act) or
 * RUN/STOP (key_quit: out of the show).
 */
#pragma once

void act0_title(void);      /* the title: BIT, and "A Love Story..." */
void act1_boot(void);       /* text mode: DIR, SAVE "BIT", the dive into the word */
void act2_platter(void);    /* palette cycling: the disk spinning, the head writing */
void act3_birth(void);      /* sprite animation: BIT appears on the empty disk */
void inter_dir1(void);      /* text: DIR, "BIT" is there; then the saves begin */
void act4_neighbours(void); /* character-set animation: the files arrive */
void act5_rush(void);       /* RRB parallax: rush hour */
void act6_full(void);       /* raster bars, shake, squash: the disk is full */
void inter_full(void);      /* text: ?DISK FULL ERROR; SCRATCH "BI... */
void act7_scratch(void);    /* palette fade, dissolve: the cursor comes for BIT */
void inter_copy(void);      /* text: the name rubbed out; COPY "BIT",U8 TO U9 */
void act8_rescue(void);     /* DMA drawing: carried across */
void act9_home(void);       /* everything, gently: the new disk */
void inter_end(void);       /* text: DIR on the new disk */

/* shared by the acts */
void act_clear(void);       /* the screen black and empty, the sprites off, the effects quiet */
void fade_out(unsigned char frames_per_step);   /* the characters' and sprites' palettes to black */
void fade_in(unsigned char frames_per_step);
