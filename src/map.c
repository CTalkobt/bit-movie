/* map.c — the disk's map (map.h) */
#include <dma.h>
#include "video.h"
#include "sound.h"
#include "assets.h"
#include "map.h"

unsigned char sec[MAP_H][MAP_W];
unsigned int blocks_free;
unsigned char map_used;

void map_set(unsigned char i, unsigned char j, unsigned char v) {
    unsigned int ch;
    unsigned char x = (unsigned char)(i * 2), y = (unsigned char)(j * 2 + 1);
    unsigned char k = (unsigned char)((v & 0x0F) - 1);
    if (sec[j][i] == S_EMPTY && v != S_EMPTY) map_used++;
    if (sec[j][i] != S_EMPTY && v == S_EMPTY) map_used--;
    sec[j][i] = v;
    if (v == S_EMPTY || v == S_HELD) ch = TILE_EMPTY;
    else if (v == S_WALL) ch = TILE_WALL;
    else if (v & S_LAND) ch = TILE_LAND + k * 4;
    else ch = TILE_LIVE + k * 4;
    scr_put(x, y, ch);
    scr_put((unsigned char)(x + 1), y, ch + 1);
    scr_put(x, (unsigned char)(y + 1), ch + 2);
    scr_put((unsigned char)(x + 1), (unsigned char)(y + 1), ch + 3);
}

void map_faces(unsigned char f) {
    dma_copy_far(TILE_LIN, TILE_FRAMES + (unsigned long)f * 0x400, 0x400);
}

/* "230 BLOCKS FREE" as BASIC 65 prints it: the number, no leading zeros, no full stop */
void map_count(void) {
    unsigned int v = blocks_free;
    unsigned char d[5], n = 0, x = 0, i;
    static const unsigned char tail[] = {32, 2, 12, 15, 3, 11, 19, 32, 6, 18, 5, 5, 32, 32, 32, 32};
    do {
        d[n++] = (unsigned char)(v % 10);
        v /= 10;
    } while (v);
    while (n) scr_putc(x++, 24, (unsigned int)(48 + d[--n]), 1);
    for (i = 0; i < sizeof(tail); i++) scr_putc(x++, 24, tail[i], 1);
}

unsigned char map_free_sector(unsigned char *pi, unsigned char *pj) {
    unsigned char i, j, n;
    if (map_used >= MAP_W * MAP_H) return 0;
    for (n = 0; n < 200; n++) {
        i = (unsigned char)(frame_rand() % MAP_W);
        j = (unsigned char)(frame_rand() % MAP_H);
        if (sec[j][i] == S_EMPTY) {
            *pi = i;
            *pj = j;
            return 1;
        }
    }
    for (j = 0; j < MAP_H; j++)
        for (i = 0; i < MAP_W; i++)
            if (sec[j][i] == S_EMPTY) {
                *pi = i;
                *pj = j;
                return 1;
            }
    return 0;
}

void map_open(void) {
    unsigned char i, j;
    far_copy(TILE_LIN, TILES_AT, TILES_LEN);
    pal_load(TILE_PAL_AT, 0, 256);
    pal_text();
    scr_layout(COLS);
    scr_fill(32, 1);
    map_used = 0;
    for (j = 0; j < MAP_H; j++)
        for (i = 0; i < MAP_W; i++) {
            sec[j][i] = 0xFF;
            map_set(i, j, S_EMPTY);
        }
    map_used = 0;
    map_faces(TF_IDLE);
}

void in_sector(unsigned char n, unsigned int img, signed int x, signed int y) {
    spr_frame(n, img);
    spr_at(n, x, y - 3);
}
