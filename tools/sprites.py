"""sprites.py — BIT, NOTE and the other sprites, drawn by code

16-colour sprites (the VIC-IV's, SPRITE_WIDE): 16 pixels a row, the left
pixel in the high nibble, 21 rows; each frame takes 192 bytes (3 blocks of
64), so frame f's image is block 3f from SPR_LIN.

The palette (16 colours) is shared; a sprite slot can have its own
(SPAL_<name>: the same 16 with the body's three colours, 3-5, changed),
so one drawing is every file.
"""
from PIL import Image

W, H = 16, 21
FRAME_BYTES = 192

#             transparent  outline         white           body            shade           highlight
PALETTE = [(0, 0, 0), (16, 16, 28), (255, 255, 255), (74, 168, 255), (36, 96, 200), (176, 224, 255),
           #  cheek           yellow        dark yellow     red            orange          grey
           (255, 128, 160), (255, 216, 74), (200, 150, 32), (232, 48, 48), (255, 154, 48), (140, 146, 160),
           #  dark grey      green           glow            purple
           (70, 76, 92), (80, 208, 112), (255, 246, 176), (144, 96, 224)]

# the body's colours (3 body, 4 shade, 5 highlight) for each kind of file
TINTS = {
    "BIT":   [(74, 168, 255), (36, 96, 200), (176, 224, 255)],
    "NOTE":  [(255, 214, 80), (206, 150, 36), (255, 244, 180)],
    "RED":   [(236, 84, 84), (160, 36, 48), (255, 170, 160)],
    "GREEN": [(86, 200, 110), (36, 130, 70), (176, 240, 180)],
    "PURP":  [(160, 112, 232), (96, 60, 168), (214, 190, 255)],
    "GREY":  [(150, 156, 170), (90, 96, 112), (210, 214, 224)],
    "ORNG":  [(255, 160, 64), (196, 100, 30), (255, 214, 160)],
}

K, WH, B, D, L, P = 1, 2, 3, 4, 5, 6


def blank():
    return [[0] * W for _ in range(H)]


def rect(g, x0, y0, x1, y1, c):
    for y in range(max(0, y0), min(H, y1 + 1)):
        for x in range(max(0, x0), min(W, x1 + 1)):
            g[y][x] = c


def put(g, x, y, c):
    if 0 <= x < W and 0 <= y < H:
        g[y][x] = c


def body(g, w, h, bottom=18, ear=True, lines=False, dx=0):
    """a file: a rounded box w x h, its bottom at row `bottom', a folded corner"""
    x0 = (W - w) // 2 + dx
    x1 = x0 + w - 1
    y1 = bottom
    y0 = y1 - h + 1
    rect(g, x0 + 1, y0, x1 - 1, y1, K)
    rect(g, x0, y0 + 1, x1, y1 - 1, K)
    rect(g, x0 + 1, y0 + 1, x1 - 1, y1 - 1, B)
    rect(g, x1 - 1, y0 + 2, x1 - 1, y1 - 1, D)          # the shaded side
    rect(g, x0 + 2, y1 - 1, x1 - 1, y1 - 1, D)          # and bottom
    if h > 5:
        rect(g, x0 + 1, y0 + 1, x0 + 3, y0 + 1, L)      # the light on its top left
        put(g, x0 + 1, y0 + 2, L)
    if ear and h > 6 and w > 6:                          # the folded corner, top right
        put(g, x1, y0, 0)
        put(g, x1, y0 + 1, 0)
        put(g, x1 - 1, y0, 0)
        put(g, x1 - 1, y0 + 1, K)
        put(g, x1 - 2, y0, K)
        put(g, x1, y0 + 2, K)
        put(g, x1 - 2, y0 + 1, L)
        put(g, x1 - 1, y0 + 2, L)
    if lines and h > 8:                                  # a text file's lines
        for yy in range(y0 + h // 2 + 2, y1 - 1, 2):
            rect(g, x0 + 2, yy, x1 - 3, yy, D)
    return x0, y0, x1, y1


def eyes(g, x0, y0, w, h, kind="open", look=0, up=0):
    """two eyes on the box; look -1 left, 1 right; up -1 up, 1 down"""
    cx = x0 + w // 2
    ey = y0 + max(2, h // 3) - (1 if h > 10 else 0)
    lx, rx = cx - 3, cx + 1
    for ex in (lx, rx):
        if kind == "blink":
            rect(g, ex, ey + 2, ex + 1, ey + 2, K)
        elif kind == "happy":
            put(g, ex, ey + 2, K)
            put(g, ex + 1, ey + 1, K)
            put(g, ex + 2, ey + 2, K) if ex == rx else put(g, ex - 1, ey + 2, B)
        elif kind == "shut":                             # squeezed shut: > <
            put(g, ex, ey + 1, K)
            put(g, ex + 1, ey + 2, K)
            put(g, ex, ey + 3, K)
        elif kind == "wide":
            rect(g, ex - (1 if ex == lx else 0), ey, ex + 1 + (1 if ex == rx else 0), ey + 3, WH)
            px = ex + (0 if look <= 0 else 1) - (1 if (look < 0 and ex == lx) else 0)
            rect(g, px, ey + 1 + up, px, ey + 2 + up, K)
        else:
            rect(g, ex, ey, ex + 1, ey + 3, WH)
            px = ex + (1 if look > 0 else 0)
            if look == 0:
                px = ex + (1 if ex == lx else 0)        # (looking at us: a little cross-eyed)
            rect(g, px, ey + 1 + up, px, ey + 2 + up, K)
    return ey


def mouth(g, x0, y0, w, h, ey, kind="smile"):
    cx = x0 + w // 2
    my = min(ey + 5, y0 + h - 3)
    if kind == "smile":
        put(g, cx - 2, my, K)
        rect(g, cx - 1, my + 1, cx, my + 1, K)
        put(g, cx + 1, my, K)
    elif kind == "grin":
        rect(g, cx - 2, my, cx + 1, my, K)
        rect(g, cx - 1, my + 1, cx, my + 1, P)
    elif kind == "o":
        rect(g, cx - 1, my, cx, my + 1, K)
    elif kind == "flat":
        rect(g, cx - 2, my, cx + 1, my, K)
    elif kind == "wobble":
        put(g, cx - 2, my + 1, K)
        put(g, cx - 1, my, K)
        put(g, cx, my + 1, K)
        put(g, cx + 1, my, K)
    elif kind == "frown":
        rect(g, cx - 1, my, cx, my, K)
        put(g, cx - 2, my + 1, K)
        put(g, cx + 1, my + 1, K)


def cheeks(g, x0, y0, w, h, ey):
    if w >= 10 and h >= 10:
        put(g, x0 + 2, ey + 4, P)
        put(g, x0 + w - 3, ey + 4, P)


def feet(g, x0, x1, bottom, phase=0):
    """two feet under the box: 0 standing, 1 and 2 the walk's steps"""
    lx, rx = x0 + 2, x1 - 3
    if phase == 1:
        lx -= 1
        rx += 0
    elif phase == 2:
        lx += 0
        rx += 1
    for fx, up in ((lx, phase == 2), (rx, phase == 1)):
        y = bottom + 1 - (1 if up else 0)
        rect(g, fx, y, fx + 1, y + 1, K)


def arm(g, x0, x1, y0, h, side=1, pose=0):
    """an arm on side 1 (right) or -1 (left): pose 0 down, 1 out, 2 up (a wave)"""
    ax = x1 + 1 if side > 0 else x0 - 1
    ay = y0 + h // 2
    if pose == 0:
        rect(g, ax, ay, ax, ay + 2, K)
    elif pose == 1:
        put(g, ax, ay, K)
        put(g, ax + side, ay, K)
        put(g, ax + 2 * side, ay - 1, K)
    else:
        put(g, ax, ay - 1, K)
        put(g, ax + side, ay - 2, K)
        put(g, ax + side, ay - 3, K)


def sweat(g, x1, y0):
    put(g, x1 + 1, y0 + 1, 5)
    put(g, x1 + 1, y0 + 2, 5)
    put(g, x1 + 2, y0 + 2, 2)


def file_frame(w=12, h=12, eye="open", look=0, up=0, mo="smile", ft=0, arms=None, sw=False, lines=False,
               cheek=True, bottom=18, dx=0):
    g = blank()
    x0, y0, x1, y1 = body(g, w, h, bottom, ear=True, lines=lines, dx=dx)
    if ft is not None:
        feet(g, x0, x1, y1, ft)
    ey = eyes(g, x0, y0, w, h, eye, look, up)
    mouth(g, x0, y0, w, h, ey, mo)
    if cheek:
        cheeks(g, x0, y0, w, h, ey)
    if arms:
        for side, pose in arms:
            arm(g, x0, x1, y0, h, side, pose)
    if sw:
        sweat(g, x1, y0)
    return g


def spark(r):
    g = blank()
    cx, cy = 7, 10
    for i in range(-r, r + 1):
        put(g, cx + i, cy, 14 if abs(i) < r else 7)
        put(g, cx, cy + i, 14 if abs(i) < r else 7)
    if r > 2:
        for i in range(-(r // 2), r // 2 + 1):
            put(g, cx + i, cy + i, 7)
            put(g, cx + i, cy - i, 7)
    rect(g, cx - 1, cy - 1, cx + 1, cy + 1, 14)
    put(g, cx, cy, 2)
    return g


def heart():
    rows = ["..kk...kk..",
            ".krrk.krrk.",
            "krwrrkrrrrk",
            "krrrrrrrrrk",
            ".krrrrrrrk.",
            "..krrrrrk..",
            "...krrrk...",
            "....krk....",
            ".....k....."]
    g = blank()
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            c = {"k": K, "r": 9, "w": WH}.get(ch, 0)
            if c:
                put(g, x + 2, y + 6, c)
    return g


def cursor():
    g = blank()
    rect(g, 0, 0, 15, 15, 5)
    return g


def head(pad=12, big=False):
    """the drive's read/write head: a slider with the head's pad; pad is the
    pad's colour (12 idle, 14 writing, 9 erasing, 13 reading, 2 the cursor)"""
    rows = ["..kkkkkkkkkkkk..",
            ".kggggggggggggk.",
            ".kgGGGGGGGGGGgk.",
            ".kgGkkkkkkkkGgk.",
            ".kgGkwwwwwwkGgk.",
            ".kgGkwyyyywkGgk.",
            ".kgGkwwwwwwkGgk.",
            ".kgGkkkkkkkkGgk.",
            ".kgGGGGGGGGGGgk.",
            ".kggggggggggggk.",
            "..kkkkkkkkkkkk.."]
    if big:                              # the cursor: the pad's whole window lit
        rows[4] = ".kgGkyyyyyykGgk."
        rows[6] = ".kgGkyyyyyykGgk."
    g = blank()
    for y, row in enumerate(rows):
        for x, ch in enumerate(row):
            c = {"k": K, "g": 12, "G": 11, "w": WH, "y": pad}.get(ch, 0)
            if c:
                put(g, x, y + 5, c)
    if pad != 12:                        # a glow under the pad, onto what it works on
        for x in range(5, 11):
            put(g, x, 16, pad)
        for x in range(6, 10):
            put(g, x, 17, pad)
        put(g, 7, 18, pad)
        put(g, 8, 18, pad)
    return g


def pack(g):
    out = bytearray()
    for row in g:
        for x in range(0, W, 2):
            out.append((row[x] & 15) << 4 | (row[x + 1] & 15))
    out += bytes(FRAME_BYTES - len(out))
    return bytes(out)


def frames():
    """[(NAME, grid)]: the order is the sheet's"""
    f = []
    # BIT (the NOTE drawings are the same creature, taller, with lines)
    f.append(("BIT_IDLE", file_frame()))
    f.append(("BIT_BLINK", file_frame(eye="blink")))
    f.append(("BIT_LOOKL", file_frame(look=-1)))
    f.append(("BIT_LOOKR", file_frame(look=1)))
    f.append(("BIT_LOOKU", file_frame(up=-1, mo="o")))
    f.append(("BIT_HAPPY", file_frame(eye="happy", mo="grin")))
    f.append(("BIT_WALK1", file_frame(ft=1, look=1, bottom=17)))
    f.append(("BIT_WALK2", file_frame(ft=2, look=1, bottom=17)))
    f.append(("BIT_SQUASH", file_frame(w=14, h=9, eye="happy", mo="grin")))
    f.append(("BIT_STRETCH", file_frame(w=10, h=15, eye="wide", mo="o", ft=None)))
    f.append(("BIT_WAVE1", file_frame(eye="happy", mo="grin", arms=[(1, 1)])))
    f.append(("BIT_WAVE2", file_frame(eye="happy", mo="grin", arms=[(1, 2)])))
    f.append(("BIT_WORRY", file_frame(eye="wide", mo="wobble", sw=True)))
    f.append(("BIT_SCARED", file_frame(eye="wide", up=-1, mo="o", sw=True)))
    f.append(("BIT_SHUT", file_frame(eye="shut", mo="flat")))
    f.append(("BIT_FLAT", file_frame(w=16, h=5, eye="shut", mo="flat", ft=None, cheek=False)))
    f.append(("BIT_SAD", file_frame(eye="open", up=1, mo="frown")))
    f.append(("BIT_GHOST1", file_frame(w=12, h=12, ft=None, bottom=15)))
    f.append(("BIT_ARMSUP", file_frame(eye="wide", mo="o", arms=[(1, 2), (-1, 2)], sw=True)))
    f.append(("BIT_HOLD", file_frame(arms=[(-1, 1)], look=-1, mo="smile")))
    f.append(("BIT_WALKL1", file_frame(ft=1, look=-1, bottom=17)))
    f.append(("BIT_WALKL2", file_frame(ft=2, look=-1, bottom=17)))
    # NOTE: a text file, the friend
    f.append(("NOTE_IDLE", file_frame(w=10, h=13, lines=True)))
    f.append(("NOTE_BLINK", file_frame(w=10, h=13, lines=True, eye="blink")))
    f.append(("NOTE_WAVE", file_frame(w=10, h=13, lines=True, eye="happy", mo="grin", arms=[(-1, 2)])))
    f.append(("NOTE_SCARED", file_frame(w=10, h=13, lines=True, eye="wide", mo="o", sw=True)))
    f.append(("NOTE_HAPPY", file_frame(w=10, h=13, lines=True, eye="happy", mo="grin")))
    f.append(("NOTE_HOLD", file_frame(w=10, h=13, lines=True, arms=[(1, 1)], look=1)))
    # the crowd: small files that walk by, look and grumble
    f.append(("FILE_A", file_frame(w=10, h=10, look=-1, mo="flat")))
    f.append(("FILE_B", file_frame(w=10, h=10, look=-1, mo="flat", ft=1, bottom=17)))
    f.append(("FILE_C", file_frame(w=14, h=14, look=-1, mo="frown")))
    f.append(("FILE_D", file_frame(w=14, h=14, look=-1, mo="frown", ft=1, bottom=17)))
    f.append(("FILE_FALL", file_frame(w=14, h=14, eye="wide", mo="o", ft=None)))
    # the rest
    f.append(("SPARK1", spark(2)))
    f.append(("SPARK2", spark(4)))
    f.append(("SPARK3", spark(6)))
    f.append(("HEART", heart()))
    f.append(("CURSOR", cursor()))
    f.append(("HEAD", head()))
    f.append(("HEAD_WRITE", head(14)))
    f.append(("HEAD_ERASE", head(9)))
    f.append(("HEAD_READ", head(13)))
    f.append(("HEAD_CUR", head(2, big=True)))
    return f


def tint_palette(name):
    pal = list(PALETTE)
    pal[3], pal[4], pal[5] = TINTS[name]
    return bytes([c[0] for c in pal] + [c[1] for c in pal] + [c[2] for c in pal])


def make(preview_dir, constants):
    fr = frames()
    sheet = bytearray()
    for i, (name, g) in enumerate(fr):
        constants.append((f"SPR_{name}", i * 3, "its image's block (sprites.py)"))
        sheet += pack(g)
    constants.append(("SPR_FRAMES", len(fr), "sprite frames"))
    out = [("SPRITES", bytes(sheet), "the sprites' images: 192 bytes each, to SPR_LIN")]
    for name in TINTS:
        out.append((f"SPAL_{name}", tint_palette(name), f"the sprites' 16 colours, {name}'s body"))
    if preview_dir:
        scale = 6
        cols = 10
        rows = (len(fr) + cols - 1) // cols
        im = Image.new("RGB", (cols * (W + 2) * scale, rows * (H + 2) * scale), (60, 60, 80))
        for i, (name, g) in enumerate(fr):
            ox, oy = (i % cols) * (W + 2) * scale, (i // cols) * (H + 2) * scale
            tint = "NOTE" if name.startswith("NOTE") else ("RED" if name.startswith("FILE") else "BIT")
            pal = list(PALETTE)
            pal[3], pal[4], pal[5] = TINTS[tint]
            for y in range(H):
                for x in range(W):
                    if g[y][x]:
                        for yy in range(scale):
                            for xx in range(scale):
                                im.putpixel((ox + x * scale + xx, oy + y * scale + yy), pal[g[y][x]])
        im.save(f"{preview_dir}/preview_sprites.png")
    return out
