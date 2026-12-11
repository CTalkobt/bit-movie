"""pictures.py — the full-colour pictures (320 x 200, 256 colours)

A picture is 1000 full-colour characters (FCM: 64 bytes each, 8 rows of 8
pixels, a byte a pixel), in rows of 40: the character for cell (x, y) is
PIC_CHAR + y * 40 + x, so the bytes go cell by cell. Its palette is 256
R, G, B (3 runs of 256 bytes).

The platter (act 2): the disk seen at a slant in the dark of the drive.
Its surface is drawn in palette indices by angle, not in colours: each of
64 angles round the disk has its own entry in each of three groups, and
act2.c turns the colours round the entries so the disk spins.
  64-127   the surface
  128-191  the surface in the light (where the lamp catches it)
  192-255  BIT's track: dark, until the head writes it
  1-63     what doesn't move: the drive, the hub, the rail, the rim
"""
import math

import numpy as np
from PIL import Image

PW, PH = 320, 200
ANGLES = 64

# the platter's geometry: act2.c needs some of it (CONSTANTS)
CX, CY = 150, 104
RX, RY = 146, 68
R_HUB = 0.24
R_TRACK0, R_TRACK1 = 0.62, 0.68
RAIL_Y = CY            # the head's rail runs along the disk's horizontal axis, right of the hub


def to_fcm(idx):
    """an index image (200 x 320) as 1000 characters"""
    out = bytearray()
    for cy in range(25):
        for cx in range(40):
            out += idx[cy * 8:cy * 8 + 8, cx * 8:cx * 8 + 8].astype(np.uint8).tobytes()
    return bytes(out)


def pal_bytes(pal):
    pal = [tuple(int(max(0, min(255, v))) for v in c) for c in pal]
    pal += [(0, 0, 0)] * (256 - len(pal))
    return bytes([c[0] for c in pal] + [c[1] for c in pal] + [c[2] for c in pal])


def preview(idx, pal, path):
    pal = [tuple(int(max(0, min(255, v))) for v in c) for c in pal] + [(0, 0, 0)] * 256
    lut = np.array(pal[:256], dtype=np.uint8)
    Image.fromarray(lut[idx]).resize((PW * 2, PH * 2), Image.NEAREST).save(path)


def bayer(x, y):
    m = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
    return (m[y & 3][x & 3] + 0.5) / 16


def platter():
    idx = np.zeros((PH, PW), dtype=np.int32)
    # the static colours (1-63)
    stat = [(0, 0, 0)] * 64
    # 1-12: the drive's dark, a gradient from the lamp at the top left
    for i in range(12):
        t = i / 11
        stat[1 + i] = (10 + 34 * t, 12 + 38 * t, 20 + 48 * t)
    # 13-24: metal, dark to light (the hub, the rail)
    for i in range(12):
        t = i / 11
        stat[13 + i] = (40 + 200 * t, 44 + 200 * t, 52 + 196 * t)
    # 25-30: the disk's rim and its shadow
    for i in range(6):
        t = i / 5
        stat[25 + i] = (20 + 40 * t, 16 + 30 * t, 14 + 24 * t)
    stat[31] = (255, 220, 120)          # the lamp
    stat[32] = (90, 60, 30)             # (spare)

    for y in range(PH):
        for x in range(PW):
            # the drive: dark, lit from the top left, with panel lines
            d = math.hypot(x - 20, y - 0) / 360
            v = max(0.0, 1 - d) * 11
            if (x % 64) == 0 or (y % 50) == 0:
                v *= 0.5
            v += bayer(x, y) - 0.5
            idx[y, x] = 1 + int(max(0, min(11, v)))

    # the disk's thickness: its rim below the surface (4 pixels)
    for y in range(PH):
        for x in range(PW):
            for dy in range(1, 5):
                u = (x - CX) / RX
                w = (y - dy - CY) / RY
                if u * u + w * w <= 1:
                    t = 0.5 + 0.5 * u
                    idx[y, x] = 25 + int(max(0, min(4, t * 4 + bayer(x, y) - 0.5)))
                    break

    light_cx, light_cy = -0.45, -0.35     # where the lamp's light falls on the disk (disk units)
    for y in range(PH):
        for x in range(PW):
            u = (x - CX) / RX
            w = (y - CY) / RY
            r = math.hypot(u, w)
            if r > 1:
                continue
            a = (math.atan2(w, u) / (2 * math.pi)) % 1.0
            ai = int(a * ANGLES) % ANGLES
            if r < 0.07:
                idx[y, x] = 1                              # the spindle's hole
            elif r < R_HUB:
                # the hub: metal, lit from the top left, a ring at its edge
                lv = 0.55 - 0.45 * (u * 0.7 + w * 0.7) / max(r, 0.01) * min(1, r / R_HUB)
                if r > R_HUB - 0.03 or r < 0.10:
                    lv *= 0.55
                idx[y, x] = 13 + int(max(0, min(11, lv * 11 + bayer(x, y) - 0.5)))
            elif r > 0.985:
                idx[y, x] = 29
            elif R_TRACK0 <= r < R_TRACK1:
                idx[y, x] = 192 + ai
            else:
                # the light: a soft spot, dithered between the two groups
                ld = math.hypot(u - light_cx, w - light_cy)
                lit = max(0.0, 1 - ld / 0.55)
                if lit > bayer(x, y):
                    idx[y, x] = 128 + ai
                else:
                    idx[y, x] = 64 + ai
                # gaps between the tracks: thin dark rings
                if int(r * 60) % 3 == 0 and (r * 60) % 1 < 0.35:
                    idx[y, x] = 26
    # the rail the head rides: a rod from the right edge to past the track
    x0 = int(CX + RX * (R_TRACK0 - 0.12))
    for x in range(x0, PW):
        for dy, c in ((-3, 15), (-2, 21), (-1, 23), (0, 19), (1, 16), (2, 14), (3, 1)):
            idx[RAIL_Y + dy + 14, x] = c                   # (below the head's path, its shadow under)
    # the moving groups: the colours for disk angle 0 (act2.c turns them)
    pal = list(stat)
    surf = []
    rng = np.random.RandomState(7)
    noise = rng.uniform(-1, 1, ANGLES)
    for i in range(ANGLES):
        n = 0.5 * noise[i] + 0.5 * noise[(i + 1) % ANGLES]
        sector = 1.0 if i % 8 == 0 else 0.0               # the sectors' marks
        label = 1.0 if 20 <= i < 27 else 0.0              # a scuff, to see it turn
        b = 0.62 + 0.14 * n + 0.22 * sector + 0.30 * label
        surf.append((70 * b, 46 * b, 34 * b))
    pal += surf
    pal += [(min(255, r * 1.9 + 40), min(255, g * 1.9 + 32), min(255, b * 1.9 + 30)) for r, g, b in surf]
    pal += [(30, 22, 18)] * ANGLES                        # BIT's track: unwritten
    return idx, pal


HORIZON = 78
FOCAL = 160
CAM_H = 1.6
HOME_CELL = (0, 3)      # the sector BIT takes: x 0..1, z 3..4 (world units: a sector a unit)


def floor_at(x, y):
    """the floor's world (x, z) at a screen pixel below the horizon"""
    z = CAM_H * FOCAL / (y - HORIZON)
    return (x - 160) * z / FOCAL, z


def screen_of(wx, wz):
    return 160 + wx * FOCAL / wz, HORIZON + CAM_H * FOCAL / wz


def grid(tint=(0.35, 0.95, 1.0), sky=((4, 6, 22), (40, 22, 70)), seed=3):
    """the empty disk from inside (acts 3 and 9): a floor of sectors to the horizon
      1-40   the sky, top to the horizon
      41-56  the floor between the lines, near to far
      64-95  the lines, by how much of a pixel they cover and how far
      100    BIT's sector's floor, 101 its lines (lit when it's taken)
      110-117 the stars (act3.c twinkles them)"""
    idx = np.zeros((PH, PW), dtype=np.int32)
    pal = [(0, 0, 0)] * 256
    for i in range(40):
        t = i / 39
        pal[1 + i] = tuple(sky[0][k] * (1 - t) + sky[1][k] * t for k in range(3))
    for i in range(16):
        t = i / 15                                     # 0 near, 1 far
        pal[41 + i] = (6 + 20 * t, 10 + 14 * t, 26 + 30 * t)
    for i in range(32):
        cov = (i % 8 + 1) / 8                          # how much of the pixel is line
        fog = 1 - (i // 8) / 4                         # near .. far
        k = cov * fog
        base = pal[41 + int((i // 8) * 15 / 3)]
        pal[64 + i] = tuple(base[c] * (1 - k) + 255 * tint[c] * k for c in range(3))
    pal[100] = pal[41]
    pal[101] = pal[64 + 7]
    for i in range(8):
        pal[110 + i] = (120, 120, 160)
    rng = np.random.RandomState(seed)
    hx, hz = HOME_CELL
    for y in range(PH):
        for x in range(PW):
            if y <= HORIZON:
                t = y / HORIZON
                v = t * 39 + bayer(x, y) - 0.5
                idx[y, x] = 1 + int(max(0, min(39, v)))
                continue
            # 3 x 3 samples: how much of the pixel is a line
            hits = 0
            home = False
            zc = 0
            for sy in (0.17, 0.5, 0.83):
                for sx in (0.17, 0.5, 0.83):
                    wx, wz = floor_at(x + sx, y + sy)
                    zc = wz
                    fx, fz = wx - math.floor(wx), wz - math.floor(wz)
                    lw = 0.04 + wz * 0.004
                    if fx < lw or fx > 1 - lw or fz < lw or fz > 1 - lw:
                        hits += 1
                    if math.floor(wx) == hx and math.floor(wz) == hz:
                        home = True
            far = max(0, min(3, int(math.log2(max(1, zc / 2.5)))))
            if home:
                idx[y, x] = 101 if hits >= 3 else 100
            elif hits == 0 or zc > 60:
                t = min(1, zc / 40)
                idx[y, x] = 41 + int(max(0, min(15, t * 15 + bayer(x, y) - 0.5)))
            else:
                cov = max(1, min(8, round(hits * 8 / 9)))
                idx[y, x] = 64 + far * 8 + cov - 1
    for _ in range(70):                                # the stars
        x, y = rng.randint(0, PW), rng.randint(0, HORIZON - 6)
        idx[y, x] = 110 + rng.randint(0, 8)
    return idx, pal


def make(preview_dir, constants):
    gidx, gpal = grid()
    if preview_dir:
        preview(gidx, gpal, f"{preview_dir}/preview_grid.png")
    hx, hz = HOME_CELL
    sx, sy = screen_of(hx + 0.5, hz + 0.5)
    constants += [("GRID_HOME_X", int(sx), "the middle of BIT's sector (pixels)"),
                  ("GRID_HOME_Y", int(sy), ""),
                  ("GRID_HORIZON", HORIZON, "")]
    out = [("GRID", to_fcm(gidx), "acts 3 and 9: the empty disk, 1000 full-colour characters"),
           ("GRID_PAL", pal_bytes(gpal), "its palette")]
    idx, pal = platter()
    if preview_dir:
        preview(idx, pal, f"{preview_dir}/preview_platter.png")
    constants += [("PLATTER_CX", CX, "the platter's centre (pixels)"),
                  ("PLATTER_CY", CY, ""),
                  ("PLATTER_HEAD_X", int(CX + RX * (R_TRACK0 + R_TRACK1) / 2), "the head over BIT's track"),
                  ("PLATTER_RAIL_Y", RAIL_Y, "the head's row")]
    return out + [("PLATTER", to_fcm(idx), "act 2's picture: 1000 full-colour characters"),
                  ("PLATTER_PAL", pal_bytes(pal), "its palette (the moving groups at angle 0)")]
