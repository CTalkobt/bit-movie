# DISK FULL — a wordless story for the MEGA65

A short animated film, about 4½ minutes, told in pictures. The only words
on screen are the ones the computer itself would print: directory
listings, `SAVING`, `BLOCKS FREE`, and one error message. Each act uses a
different animation technique, so the film doubles as a tour of the
VIC-IV. The tone is warm, with slapstick in the crowded middle.

## The characters

- **BIT**: a one-block PRG file, a small blue square with a folded corner,
  big eyes and little feet. It's the first file saved to the disk. The
  program itself is called `BIT` and is the first file on the real disk.
- **NOTE**: a yellow SEQ file, taller, with lines of text on it. It's the
  second file saved, and BIT's friend.
- **The crowd**: red, green, purple and orange files. They're mostly
  harmless, but they're many and they're grumpy.
- **The mega-file**: a huge grey wall of a file with an angry face.
- **The hand**: never seen; only its typing.
- **The head**: the drive's read/write head, the hand's agent on the disk.
  It does every write, and it's what comes for BIT. Its pad's glow says what
  it's doing: bright for writing, red for erasing, green for reading.

## The story

| # | Act | What happens | Technique |
|---|-----|--------------|-----------|
| 0 | **Title** | `BIT` in big blocks; BIT itself below, waving; *A Love Story...* typed beneath. | Text mode (the ROM's lower-case set for the line) and a sprite. |
| 1 | **Boot** | The MEGA65's start-up screen (80 columns, its ROM version made up), and `READY.` The hand types `DIR`: an empty disk, `3160 BLOCKS FREE` It types `SAVE "BIT"`, and while the drive works the camera dives into the word `BIT`. | **Text mode.** Typing with key clicks and a blinking cursor. The dive redraws the word with each font pixel as a block of cells, bigger each frame. |
| 2 | **The Platter** | Inside the drive the disk spins up. The head slides in and writes, a ring of light growing round the track. The head leaves, the ring glows, and a spark lifts off it into white. | **Palette cycling.** A still full-colour picture whose disk surface is drawn in palette entries by angle. Turning the colours spins it. Writing lights the entry under the head, and the turning carries the light round. |
| 3 | **Birth** | An empty grid to the horizon. The head comes over and writes; a spark falls from it and flickers into BIT, who lands with a squash and stretch, blinks, looks left, right and up at all that room, hops for joy, and walks to its sector, which lights up. | **Sprite animation.** A 16-colour expanded sprite with frame-flipped poses, over a still perspective picture with stars twinkling by palette. |
| — | *DIR* | `1 "BIT" PRG`, `3159 BLOCKS FREE`. Then `SAVE "NOTE,S"`: a sequential file. | Text. |
| 4 | **Neighbours** | The map of sectors. The head writes NOTE in beside BIT, startling it. They wave, and a heart rises. Then the head writes the others, slowly at first, then sweeping row by row, while `BLOCKS FREE` counts down. Every file blinks at once, then every file turns to stare at BIT, then grins. At the end they're crowded and cross. | **Character-set animation.** Every file of a colour shares four full-colour characters. One DMA copy of a frame changes all of them. Falling files are sprites until they land and become characters. |
| 5 | **Rush Hour** | Lanes of files stream past at different speeds, out of the head working at the right edge. BIT runs on the spot against the flow. NOTE is swept by in the lane below; BIT jumps down and grabs its hand. A big red file barrels between them: BIT is thrown up two lanes, and NOTE is carried away. BIT reaches after it, is sad, and is swept off too. | **RRB parallax.** Every row starts with a GOTOX cell. Six bands each have their own fine scroll and speed, with cells rewritten only when a whole tile passes. No raster interrupt is needed. |
| 6 | **Full** | The head writes the last sectors: `0 BLOCKS FREE`. Then it drags the mega-file down from the top, row by row, straining, with the screen shaking and the faces squeezing shut. It lands on BIT, who goes flat; the head is thrown aside, jammed, its light red. Everything turns red. | **Raster effects.** Background and border colours are set line by line, following the raster, from a red ramp that pulses faster. The shake moves the character generator (TEXTXPOS/TEXTYPOS). The squash uses the sprite's X-expand without Y-expand. |
| — | *DISK FULL* | A flurry of saves (`GAME`, `BACKUP2`, `REALLYFINAL`...), then `SAVE "MEGAGAME"` and BASIC 65's `?FILE NOT OPEN ERROR`. The hand types `PRINT DS$`: `72,DISK FULL,00,00`. `DIR` scrolls a long list, ending in the failed save's splat file (`0 "MEGAGAME" *PRG`), to `0 BLOCKS FREE`. The hand types `SCRATCH "BI`... | Text. |
| 7 | **Scratch** | The lights go down on the files, and they crumble to nothing. NOTE comes to BIT in the dark; they hold on. The head comes down, the cursor blinking on its pad, red between blinks. BIT looks up, terrified, arms up. NOTE steps in front of BIT, arm raised: no. The cursor stops blinking, thinks, and the head goes back up. | **Palette fade and dissolve.** The characters' palette fades while the sprites' stays lit. The tiles' pixels are cleared in 12-bit LFSR order, so every file crumbles at once. |
| — | *COPY* | The hand rubs out `"BI`... then the whole line. It types `COPY "BIT",U8 TO U9`, and then, because BIT isn't going alone, `COPY "NOTE",U8 TO U9`. | Text. |
| 8 | **Rescue** | A head comes over BIT and NOTE, its pad green: reading. A thread of light comes down from it and widens into a beam. They rise, holding hands, through rushing streaks of light, scared at first and then glad, until the light fills everything. | **DMA drawing.** Two full-colour canvases laid out by columns, double-buffered by swapping the screen pointer. Each streak and each line of the beam is one DMA fill with a destination step of 8. |
| 9 | **New Home** | A new, golden, empty disk. The new drive's head writes, and two sparks fall together and become BIT and NOTE. They look round as BIT did the first time, but together. They hop, and a glow ripples out to the horizon. Their sector lights up, and a heart rises. | **Everything, gently.** Act 3's picture recoloured, palette cycling by distance, palette-twinkled stars, and sprites. |
| — | *DIR U9* | `0 "NEW DISK" 02 3D`, `1 "BIT" PRG`, `1 "NOTE" SEQ`, `3158 BLOCKS FREE`. The two peep out beside their names. | Text and sprites. |

The opening's `3160` and the ending's `3158` bookend the film: two files,
together.

## Sound

Each act has its own tune (`assets/music.txt`, original), and every one
carries BIT's theme:

- 2: a low turning figure under the drive's hum.
- 3: the theme alone on a music box.
- 4: the theme with more voices, quicker.
- 5: the theme in A minor, driven.
- 6: a rising cluster.
- 7: the theme's first notes in minor, alone.
- 8: the theme rising.
- 9: the theme with its echo an octave down.

The effects are SID sounds: key clicks, the drive's motor and its stepping
head, landings, the crash, and the error's buzz.

## Technical plan (as built)

- **Toolchain:** cc45/ca45/ln45/disk45/pack45/tune45 from `../m65compiler`.
- **Structure:** one program (`BIT`, about 15 KB resident in bank 0) with
  one file per act, each a code overlay kept in attic RAM (`BIT.OV1`), and
  shared modules: `video` (display, palettes, sprites,
  frame), `sound`, `term` (the BASIC screen) and `map` (acts 4, 6 and 7).
  The acts run in turn from `main.c`. `-DFIRST_ACT=n` starts at act n (0 is the title).
- **Data:** everything is drawn by Python (`tools/`), placed in one image
  for attic RAM, cut into 60 KB files, and packed by pack45 (about 30 KB
  on disk). It's unpacked at the start and copied by DMA to banks 4 and 5
  as each act needs it.
- **Timing:** 50 Hz frames by polling the raster, with interrupts off for
  the whole show. SPACE skips an act, and RUN/STOP quits.
- **Testing:** `make shot ACT=n AT=f` builds with `-DFREEZE=f` (the picture
  held at frame f) and screenshots it headless in xemu.
