/* map.h — the disk's map (acts 4, 6 and 7): 20 x 11 sectors of 2 x 2
 * full-colour characters (tools/tiles.py), on rows 1-22; the blocks free
 * counted on row 24
 */
#pragma once

#define MAP_W 20
#define MAP_H 11

#define S_EMPTY 0
#define S_FILE  1             /* 1-4: a file's block in colour 0-3 */
#define S_LAND  0x10          /* (or'd: still landing, squashed) */
#define S_WALL  6
#define S_HELD  7             /* BIT's and NOTE's sectors: taken, drawn by their sprites */

extern unsigned char sec[MAP_H][MAP_W];
extern unsigned int blocks_free;
extern unsigned char map_used;            /* sectors taken */

void map_open(void);                      /* the tiles, the palette, every sector empty */
void map_set(unsigned char i, unsigned char j, unsigned char v);
void map_faces(unsigned char f);          /* every file's face: frame TF_* */
void map_count(void);                     /* the counter shown */
unsigned char map_free_sector(unsigned char *i, unsigned char *j);   /* a random empty one: 0 when none */

/* the pixel of a sector's top left */
#define SEC_X(i) ((signed int)(i) * 16)
#define SEC_Y(j) ((signed int)(j) * 16 + 8)

/* a small (unexpanded) sprite in a sector: its body over the sector's 16 x 16 */
void in_sector(unsigned char n, unsigned int img, signed int x, signed int y);
