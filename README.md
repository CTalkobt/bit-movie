# DISK FULL

A short wordless film for the MEGA65, written in C with the
[M65Compiler](https://github.com/CTalkobt/M65Compiler) tools (cc45, ca45, ln45, disk45, pack45,
tune45). The story and its plan are in [DESIGN.md](DESIGN.md).

BIT is the first file saved to an empty disk. It has the whole disk to
itself until a friend, NOTE, arrives, and then everyone else does. The disk
fills, the two are torn apart, and the biggest file of all comes down on
top of everything. `72,DISK FULL,00,00`. The unseen hand at the keyboard
starts to type `SCRATCH "BI`, then thinks better of it.

The only words on screen are the ones the computer itself would print.

## Screenshots

|   |   |   |
|:-:|:-:|:-:|
| <img src="docs/screenshots/0-title.png" width="260" alt="Title"> | <img src="docs/screenshots/1-boot.png" width="260" alt="Boot"> | <img src="docs/screenshots/2-platter.png" width="260" alt="The Platter"> |
| *Title* | *Boot* | *The Platter* |
| <img src="docs/screenshots/3-birth.png" width="260" alt="Birth"> | <img src="docs/screenshots/4-neighbours.png" width="260" alt="Neighbours"> | <img src="docs/screenshots/5-rush-hour.png" width="260" alt="Rush Hour"> |
| *Birth* | *Neighbours* | *Rush Hour* |
| <img src="docs/screenshots/6-full.png" width="260" alt="Full"> | <img src="docs/screenshots/6b-disk-full.png" width="260" alt="DISK FULL"> | <img src="docs/screenshots/7-scratch.png" width="260" alt="Scratch"> |
| *Full* | *DISK FULL* | *Scratch* |
| <img src="docs/screenshots/8-rescue.png" width="260" alt="Rescue"> | <img src="docs/screenshots/9-new-home.png" width="260" alt="New Home"> |   |
| *Rescue* | *New Home* |   |

## Build and run

```sh
make            # build/bitmovie.d81: BIT (the program, first on the disk), BIT.OV1 (the acts) and BITDATA1-3
make run        # build it and boot it in xemu-xmega65
make act ACT=6  # a build that starts at act 6 (0-9; 0 is the title), in xemu
make shot ACT=6 AT=300   # act 6's build held at frame 300, headless:
                         # build/shots/act6_300.png
make preview    # the art as PNGs: build/preview_*.png
make music      # the tunes as WAVs: build/music/*.wav
make clean
```

On a MEGA65, copy `build/bitmovie.d81` to the SD card, mount it and run the
first program: `RUN "BIT"` (or SHIFT+RUN/STOP).

**Keys:** SPACE skips to the next act. RUN/STOP ends the show and goes
back to BASIC.

**Requires:** the attic RAM (the 8 MB HyperRAM that every production
MEGA65 has). The data is unpacked there at the start.

## The acts and their techniques

| # | Act | Technique | Source |
|---|-----|-----------|--------|
| 0 | Title | `BIT` in blocks from the ROM font, BIT itself, and *A Love Story...* typed in the ROM's lower-case set | `title.c` |
| 1 | Boot | Text mode: typing, a blinking cursor, and a dive into the word `BIT` drawn from the ROM font's pixels as blocks of cells | `act1.c`, `term.c` |
| 2 | The Platter | Palette cycling: a still picture whose disk is drawn in palette entries by angle (64 round it, in 3 groups). Turning the colours spins it, and the head writes BIT's track by lighting the entry under it | `act2.c`, `tools/pictures.py` |
| 3 | Birth | Sprite animation: 16-colour sprites with squash and stretch, blinks, looks and hops, over a full-colour picture | `act3.c`, `bit.c`, `tools/sprites.py` |
| — | *DIR* | Text: BIT's in the directory, then `SAVE "NOTE,S"` (a sequential file) | `inter.c` |
| 4 | Neighbours | Character-set animation: every file of a colour shares four full-colour characters. One DMA copy of a frame changes them all, so 200 files blink together and all turn to stare at BIT | `act4.c`, `map.c`, `tools/tiles.py` |
| 5 | Rush Hour | RRB parallax: every row starts with a GOTOX cell, and six bands scroll at six speeds with no raster interrupt | `act5.c` |
| 6 | Full | Raster effects: background and border colours set line by line from a red ramp, a shake through TEXTXPOS/TEXTYPOS, and a squash from the sprite's X-expand with no Y-expand | `act6.c` |
| — | *DISK FULL* | Text: the saves, `?FILE NOT OPEN ERROR`, `PRINT DS$` (`72,DISK FULL,00,00`), the listing with its splat file, `SCRATCH "BI` | `inter.c` |
| 7 | Scratch | Palette fade and dissolve: the characters' palette fades while the sprites' stays lit, then the tiles' pixels are cleared in LFSR order | `act7.c` |
| — | *COPY* | Text: the name rubbed out; `COPY "BIT",U8 TO U9`, then `COPY "NOTE",U8 TO U9` | `inter.c` |
| 8 | Rescue | DMA drawing: two full-colour canvases laid out by columns, swapped each frame. Each streak and each line of the beam is one DMA fill with a step of 8 | `act8.c` |
| 9 | New Home | All of them, gently: act 3's picture in gold, a glow cycled out to the horizon, the stars, and the sprites | `act9.c` |
| — | *DIR U9* | Text: the new disk, with `"BIT"` *and* `"NOTE"` | `inter.c` |

It runs about 4 minutes.

The drive's read/write head is a recurring character: it writes BIT in
acts 2 and 3, writes every file in act 4 (faster and faster), works the
lanes in act 5, drags the mega-file in and jams in act 6, comes for BIT in
act 7 with the cursor on its pad and an eraser's red glow, reads the two of
them up its beam in act 8, and writes them onto the new disk in act 9. Its
pad shows what it's doing: dark (idle), bright (writing), red (erasing),
green (reading).

## Faithful to the MEGA65

The BASIC screens copy BASIC 65 (ROM 920413, checked in xemu): the start-up
screen, 80 columns, `DIR`'s layout (blocks right-aligned, `BLOCKS FREE`
with no full stop, a blank line before `READY.`), `SAVE` making a PRG
unless the name ends `,S`, a full disk answering `SAVE` with an orange
`?FILE NOT OPEN ERROR` and `DS$` with `72,DISK FULL,00,00`, a save that
ran out partway leaving a splat file (`*PRG`), and `COPY "BIT",U8 TO U9`
as the MEGA65 book gives it. Only the ROM version is made up.

## How it's made

- The acts are code overlays (ln45 `-foverlay`), kept in attic RAM
  (`BIT.OV1`, packed) and copied into bank 0 as each one is called; the
  resident part is about 15 KB.
- `src/main.c` loads BITDATA1..n into attic RAM (pack45 streams, unpacked
  by DMA), saves BASIC's bank 1, then plays the acts with interrupts off.
  `frame()` waits for the raster at line 252, steps the sound and reads
  SPACE and RUN/STOP straight from the CIA.
- `src/video.c` sets up the display: 320 × 200, 16-bit characters (font
  characters 0–255 from the ROM's font, full-colour characters from $1000
  in banks 4 and 5), the palettes (characters in bank 1, sprites in bank 2,
  16 colours per sprite slot), and the sprites.
- `src/sound.c` holds the effects on SIDs 1 and 3, and the music on SIDs 2
  and 4. The music player is Sleepless's, reading its streams from attic
  RAM.
- `tools/gen_assets.py` draws everything (`art.py`, `pictures.py`,
  `sprites.py`, `tiles.py`), lays it out for attic RAM (`build/assets.h`)
  and packs it into 60 KB files. `tools/gen_music.py` turns
  `assets/music.txt` into the music data.
- All of the art and music is original and drawn in code.

## Known issues

- xemu does not show colour changes made partway down a frame. Act 6's
  raster bars appear there as a whole-screen red pulse; on a MEGA65 they
  are bars.
- cc45: `sizeof` of an array of function pointers that is sized by its
  initializer is 0 (`static const fn t[] = {a, b};`). `main.c` gives the
  size explicitly.
