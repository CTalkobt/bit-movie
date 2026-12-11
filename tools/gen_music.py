#!/usr/bin/env python3
"""gen_music.py — the music: assets/music.txt, in tune45's text format,
made into src/sound.c's streams (after Sleepless's tools/gen_music.py)

    python3 tools/gen_music.py <build dir>

The text is the subset of tune45's format (doc/bin/tune45.md) the game's
player plays, so `tune45 play assets/music/music.txt --tune night` plays it
on the PC as it will sound (near enough: the player has no vibrato, slides,
filters or wave tables). Read here:
  instrument <name> <wave> <ad> <sr> <pulse> <vibrato> <gap>   (the rest ignored)
  pattern <name>: <tokens>
  tune <name> <frames per tick> loop|once [ticks a bar]
  v1: .. v3: <tokens>: @inst, note:ticks (c4 = MIDI 60), r:ticks, ~:ticks (a tie),
                       |, |: (the voice's loop point), *pattern[+n|-n][*times]

Writes, in the build directory: music.bin (the tunes, raw: tools/gen_assets.py
puts them in the data, at MUSIC_AT) and tunes.h.
The streams (music.c): n d a note, $80 d a rest, $81 i an instrument, $FE
back to the loop's start, $FF the end; the tunes' offsets first, 2 bytes
each.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets", "music.txt")
WAVES = {"tri": 0x10, "saw": 0x20, "pulse": 0x40, "noise": 0x80}
PC = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}


def fail(line, msg):
    raise SystemExit(f"{SRC}:{line}: {msg}")


def note(tok, line):
    m = re.fullmatch(r"([a-g])([#b]?)(-1|[0-9])", tok)
    if not m:
        fail(line, f"not a note: {tok}")
    n = 12 * (int(m.group(3)) + 1) + PC[m.group(1)] + {"#": 1, "b": -1, "": 0}[m.group(2)]
    if not 0 <= n <= 127:
        fail(line, f"out of range: {tok}")
    return n


def tokens(text, line, patterns, shift=0):
    """the voice's events: ("n", note, ticks), ("r", ticks), ("i", name), ("loop",)"""
    out = []
    for tok in text.split():
        if tok == "|":
            continue
        if tok == "|:":
            out.append(("loop",))
        elif tok.startswith("@"):
            out.append(("i", tok[1:]))
        elif tok.startswith("*"):
            m = re.fullmatch(r"\*(\w+)([+-]\d+)?(?:\*(\d+))?", tok)
            if not m or m.group(1) not in patterns:
                fail(line, f"no such pattern: {tok}")
            t = int(m.group(2) or 0)
            for _ in range(int(m.group(3) or 1)):
                out += tokens(patterns[m.group(1)], line, patterns, shift + t)
        else:
            what, _, d = tok.partition(":")
            if not d.isdigit() or not 1 <= int(d) <= 255:
                fail(line, f"bad ticks: {tok}")
            d = int(d)
            if what == "r":
                out.append(("r", d))
            elif what == "~":
                if not out or out[-1][0] not in "nr" or out[-1][-1] + d > 255:
                    fail(line, f"a tie with nothing to hold (or over 255 ticks): {tok}")
                out[-1] = out[-1][:-1] + (out[-1][-1] + d,)
            else:
                out.append(("n", note(what, line) + shift, d))
    return out


def read():
    instruments, patterns, tunes = {}, {}, []
    for ln, raw in enumerate(open(SRC), 1):
        s = raw.split(";")[0].strip()
        if not s:
            continue
        w = s.split()
        if w[0] == "instrument":
            if len(w) < 8:
                fail(ln, "instrument <name> <wave> <ad> <sr> <pulse> <vibrato> <gap>")
            wave = 0
            for part in w[2].split("+"):
                wave |= WAVES[part] if part in WAVES else int(part, 16)
            instruments[w[1]] = (wave, int(w[3], 16), int(w[4], 16), int(w[5], 16), int(w[7]))
        elif w[0] == "pattern":
            name, _, body = s[len("pattern"):].partition(":")
            patterns[name.strip()] = body
        elif w[0] == "tune":
            tunes.append({"name": w[1], "fpt": int(float(w[2])), "loop": w[3] == "loop", "voices": [], "line": ln})
        elif re.fullmatch(r"v[1-3]:", w[0]):
            if not tunes:
                fail(ln, "a voice before any tune")
            tunes[-1]["voices"].append(tokens(s[len(w[0]):], ln, patterns))
        elif re.fullmatch(r"v\d+:|d\d:|wavetable", w[0]):
            fail(ln, "the game's player has three voices and no samples or wave tables")
        else:
            fail(ln, f"what is {w[0]}?")
    return instruments, tunes


def build(t, instruments):
    used = []
    streams = []
    for ev in t["voices"]:
        b, loop = bytearray(), 0
        for e in ev:
            if e[0] == "loop":
                loop = len(b)
            elif e[0] == "i":
                if e[1] not in instruments:
                    fail(t["line"], f"no such instrument: {e[1]}")
                if e[1] not in used:
                    used.append(e[1])
                b += bytes([0x81, used.index(e[1])])
            elif e[0] == "r":
                b += bytes([0x80, e[1]])
            else:
                b += bytes([e[1], e[2]])
        b.append(0xFE if t["loop"] else 0xFF)
        streams.append((b, loop))
    lengths = [sum(e[-1] for e in ev if e[0] in "nr") for ev in t["voices"]]
    if len(set(lengths)) > 1:
        fail(t["line"], f"tune {t['name']}: the voices are not as long (ticks: {lengths})")
    nv = len(streams)
    if not 1 <= nv <= 3:
        fail(t["line"], f"tune {t['name']}: 1-3 voices")
    inst = b"".join(bytes([w, ad, sr, pw & 0xFF, pw >> 8, gap]) for w, ad, sr, pw, gap in
                    (instruments[n] for n in used))
    at = 14 + len(inst)
    head = bytearray([t["fpt"], nv])
    body = bytearray()
    for i in range(3):
        if i < nv:
            s, loop = streams[i]
            start = at + len(body)
            head += bytes([start & 0xFF, start >> 8, (start + loop) & 0xFF, (start + loop) >> 8])
            body += s
        else:
            head += bytes(4)
    return bytes(head) + inst + bytes(body), lengths[0]


def main():
    build_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build")
    os.makedirs(build_dir, exist_ok=True)
    instruments, tunes = read()
    blobs = [build(t, instruments) for t in tunes]
    data = bytearray()
    at = 2 * len(tunes)
    for b, _ in blobs:
        data += bytes([at & 0xFF, at >> 8])
        at += len(b)
    for b, _ in blobs:
        data += b
    if len(data) > 0x10000:
        raise SystemExit("gen_music: over 64 KB of music")
    open(os.path.join(build_dir, "music.bin"), "wb").write(bytes(data))
    h = ["/* tunes.h — made by tools/gen_music.py of assets/music.txt: do not edit */", "#pragma once", "",
         f"#define NTUNES {len(tunes)}"]
    for n, t in enumerate(tunes):
        h.append(f"#define TUNE_{t['name'].upper()} {n}")
    open(os.path.join(build_dir, "tunes.h"), "w").write("\n".join(h) + "\n")
    print(f"gen_music: {len(tunes)} tunes, {len(data)} bytes")
    for t, (b, ticks) in zip(tunes, blobs):
        print(f"  {t['name']:10s} {len(t['voices'])} voices {len(b):5d} bytes {ticks * t['fpt'] / 50:6.1f} s"
              f" {'loop' if t['loop'] else 'once'}")


if __name__ == "__main__":
    main()
