/* hw.h — registers, the memory map, the screen
 *
 * cc45's plain char/int/long are unsigned: signed values say so.
 *
 * Memory:
 *   bank 0  $2001-$BFFF  the program (the stack below $C000: load.s45)
 *           $C000-$CFFF  the screen: 16-bit cells, 25 rows (video.c)
 *   bank 1  $10000-$1F7FF the sprites' images and the font (BASIC's,
 *                         saved to attic RAM while the show runs)
 *   bank 4  $40000-$4FFFF a full-colour picture: 1000 characters (or a
 *                         DMA canvas, act 8's first)
 *   bank 5  $50000-$5FFFF the acts' tiles (or act 8's second canvas)
 *   attic   $8000000      the data (BITDATA1..n, unpacked at the start)
 *           $87E0000      bank 1, saved
 */
#pragma once

#define REG(a) (*(volatile unsigned char *)(a))

#define COLOR_LIN   0xFF80000UL       /* colour RAM: 2 bytes a cell */
#define SCREEN      ((unsigned char *)0xC000)

#define PIC_LIN     0x40000UL         /* the full-colour picture's characters */
#define PIC_CHAR    0x1000U           /* its first character: $40000 / 64 */
#define TILE_LIN    0x50000UL         /* the tiles */
#define TILE_CHAR   0x1400U           /* $50000 / 64 */
#define CANVAS2_CHAR 0x1400U

#define SPR_LIN     0x12000UL         /* the sprites' images (64-byte aligned) */
#define FONT_LIN    0x1E000UL         /* the 8 x 8 font (2 KB): characters 0-255 */

#define ATTIC       0x8000000UL
#define ATTIC_BANK1 0x87E0000UL

#define COLS        40
#define ROWS        25
