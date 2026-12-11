"""tiles.py — the map's tiles (acts 4-7): files as full-colour characters

A sector is 2 x 2 characters (16 x 16 pixels). A file's block in it is a
small face (sprites.py's drawing, its body's rows 4-19), in one of four
colours. Every file of a colour shows the same four characters, so
rewriting them (a DMA copy of a frame) moves every file at once: that is
act 4's technique.

Bank 5 (TILE_LIN), from its start (character TILE_CHAR):
  $0000  the live set: 4 colours x 4 characters (TL, TR, BL, BR)  TILE_LIVE
  $0400  the landing set (squashed), the same layout            TILE_LAND
  $0800  the empty sector                                        TILE_EMPTY
  $0900  the wall: a full block of disk, no face                 TILE_WALL
  $0A00  the road (act 5): its top, its top with a dash, its edge  TILE_ROAD
  $1000  the live set's frames, $400 each (TF_*)
Palette: 0-15 the text's (kept), 16 + 16k + c colour k's c (sprites.py's
palette with its body tinted), 80-95 the empty floor.
"""
import numpy as np

import sprites

TINT_NAMES = ["RED", "GREEN", "PURP", "ORNG"]
FRAMES = [  # (name, file_frame arguments)
    ("IDLE", dict()),
    ("BLINK", dict(eye="blink")),
    ("LOOKL", dict(look=-1)),
    ("LOOKR", dict(look=1)),
    ("HAPPY", dict(eye="happy", mo="grin")),
    ("WORRY", dict(eye="wide", mo="wobble")),
    ("SHUT", dict(eye="shut", mo="flat")),
    ("ANGRY", dict(eye="open", up=1, mo="frown")),
]


def face(**kw):
    """a 16 x 16 face: the sprite drawing's rows 4-19, feet left off"""
    kw.setdefault("ft", None)
    kw.setdefault("bottom", 18)
    g = sprites.file_frame(w=14, h=14, **kw)
    return [row[:] for row in g[5:21]]


def squashed():
    g = sprites.file_frame(w=16, h=9, eye="happy", mo="grin", ft=None, bottom=18)
    return [row[:] for row in g[5:21]]


def tile_chars(grid16, k):
    """a 16 x 16 face as four characters in colour k's entries"""
    out = bytearray()
    for cy in (0, 8):
        for cx in (0, 8):
            for y in range(8):
                for x in range(8):
                    c = grid16[cy + y][cx + x]
                    out.append(16 + 16 * k + c if c else 0)
    return bytes(out)


def set_of(grid16):
    return b"".join(tile_chars(grid16, k) for k in range(4))


def empty_chars():
    """the empty sector: a dark floor, its edge a little lighter"""
    out = bytearray()
    g = np.zeros((16, 16), dtype=np.int32)
    for y in range(16):
        for x in range(16):
            v = 80 + 1
            if x == 0 or y == 0:
                v = 80 + 4
            elif x == 15 or y == 15:
                v = 80 + 0
            elif (x + y) % 7 == 0:
                v = 80 + 2
            g[y, x] = v
    for cy in (0, 8):
        for cx in (0, 8):
            out += g[cy:cy + 8, cx:cx + 8].astype(np.uint8).tobytes()
    return bytes(out)


def wall_chars():
    out = bytearray()
    for cy in (0, 8):
        for cx in (0, 8):
            for y in range(8):
                for x in range(8):
                    out.append(80 + 6 + ((x + cx + y + cy) % 5 == 0))
    return bytes(out)


def road_chars():
    out = bytearray()
    for kind in range(3):
        for y in range(8):
            for x in range(8):
                if kind < 2:
                    v = 96 + (1 if (x * 3 + y * 5) % 11 == 0 else 0)
                    if kind == 1 and 3 <= y <= 4:
                        v = 98                       # the dash
                    if y == 0:
                        v = 99                       # the lane's lip
                else:
                    v = 96 if y < 5 else (100 if y < 7 else 0)
                out.append(v)
    return bytes(out)


def palette():
    pal = [(0, 0, 0)] * 256
    for k, name in enumerate(TINT_NAMES):
        p = list(sprites.PALETTE)
        p[3], p[4], p[5] = sprites.TINTS[name]
        for c in range(16):
            pal[16 + 16 * k + c] = p[c]
    floor = [(10, 14, 32), (16, 22, 46), (22, 30, 60), (28, 38, 72), (36, 50, 92), (0, 0, 0),
             (40, 44, 60), (60, 66, 84)]
    for i, c in enumerate(floor):
        pal[80 + i] = c
    for i, c in enumerate([(26, 28, 40), (34, 36, 50), (200, 190, 120), (70, 76, 100), (14, 14, 22)]):
        pal[96 + i] = c
    return pal


def make(preview_dir, constants):
    from pictures import pal_bytes
    blob = bytearray(0x1000)
    blob[0:0x400] = set_of(face())
    blob[0x400:0x800] = set_of(squashed())
    blob[0x800:0x900] = empty_chars()
    blob[0x900:0xA00] = wall_chars()
    blob[0xA00:0xAC0] = road_chars()
    for i, (name, kw) in enumerate(FRAMES):
        blob += set_of(face(**kw))
        constants.append((f"TF_{name}", i, "a frame of the files' faces (tiles.py)"))
    constants += [("TILE_LIVE", "(TILE_CHAR + 0)", "the live faces: colour k's 4 at + k * 4"),
                  ("TILE_LAND", "(TILE_CHAR + 16)", "the landing faces"),
                  ("TILE_EMPTY", "(TILE_CHAR + 32)", "the empty sector's 4"),
                  ("TILE_WALL", "(TILE_CHAR + 36)", "a block of solid disk"),
                  ("TILE_ROAD", "(TILE_CHAR + 40)", "the road: top, top with a dash, edge"),
                  ("TILE_FRAMES", "0x51000UL", "the faces' frames: $400 each")]
    if preview_dir:
        from PIL import Image
        pal = palette()
        im = Image.new("RGB", (16 * len(FRAMES) * 4, 16 * 4))
        for f, (name, kw) in enumerate(FRAMES):
            g = face(**kw)
            for k in range(4):
                for y in range(16):
                    for x in range(16):
                        c = g[y][x]
                        im.putpixel((f * 16 + x, k * 16 + y), pal[16 + 16 * k + c] if c else (20, 26, 52))
        im.crop((0, 0, 16 * len(FRAMES), 64)).resize((16 * len(FRAMES) * 5, 64 * 5), Image.NEAREST).save(
            f"{preview_dir}/preview_tiles.png")
    return [("TILES", bytes(blob), "the map's tiles: to bank 5 (TILE_LIN)"),
            ("TILE_PAL", pal_bytes(palette()), "their palette (entries 0-15: the text's, replaced)")]
