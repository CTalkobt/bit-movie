#!/usr/bin/env python3
"""gen_assets.py — DISK FULL's data: the pictures, tiles, sprites, palettes
and the music, in one image for attic RAM

    python3 tools/gen_assets.py <build dir> [--preview]

Every asset is made here (art.py draws them) and placed in the image at a
256-byte boundary; build/assets.h names each one's attic address (<NAME>_AT)
and length. The image is cut into 60 KB chunks, each packed by pack45 to
load at $40000 and unpack to its place in attic RAM: build/bitdata<n>.prg,
on the disk as BITDATA<n> (build/data.lst: the disk's list).

--preview writes the pictures as PNGs too (build/preview_*.png).
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import art  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ATTIC = 0x8000000
CHUNK = 0xF000
PACK45 = os.environ.get("PACK45", os.path.join(ROOT, "..", "m65compiler", "bin", "pack45"))


def main():
    build = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "build")
    preview = "--preview" in sys.argv
    os.makedirs(build, exist_ok=True)
    music = open(os.path.join(build, "music.bin"), "rb").read()

    assets = art.make_all(build if preview else None)
    assets.append(("MUSIC", music, "the tunes (tools/gen_music.py)"))

    image = bytearray()
    defs = []
    for name, data, what in assets:
        while len(image) % 256:
            image.append(0)
        defs.append(f"#define {name}_AT 0x{ATTIC + len(image):07X}UL   /* {what} */")
        defs.append(f"#define {name}_LEN {len(data)}UL")
        image += data
    for name, value, what in art.CONSTANTS:
        defs.append(f"#define {name} {value}   /* {what} */")

    chunks = [image[i:i + CHUNK] for i in range(0, len(image), CHUNK)]
    lst = []
    total = 0
    for k, c in enumerate(chunks):
        raw = os.path.join(build, f"bitdata{k + 1}.bin")
        prg = os.path.join(build, f"bitdata{k + 1}.prg")
        old = open(raw, "rb").read() if os.path.exists(raw) else None
        if old != bytes(c) or not os.path.exists(prg):
            open(raw, "wb").write(c)
            subprocess.run([PACK45, "--best", "--raw", "-d", hex(ATTIC + k * CHUNK), raw, prg + ".raw"],
                           check=True, stdout=subprocess.DEVNULL)
            body = open(prg + ".raw", "rb").read()
            open(prg, "wb").write(bytes([0x00, 0x00]) + body)   # loads at $0000 of bank 4
            os.remove(prg + ".raw")
        total += os.path.getsize(prg)
        lst.append(f"{prg} BITDATA{k + 1}")
    open(os.path.join(build, "data.lst"), "w").write("\n".join(lst) + "\n")

    h = ["/* assets.h — made by tools/gen_assets.py: do not edit */", "#pragma once", "",
         f"#define DATA_FILES {len(chunks)}   /* BITDATA1.. */"] + defs
    out = "\n".join(h) + "\n"
    hp = os.path.join(build, "assets.h")
    if not os.path.exists(hp) or open(hp).read() != out:
        open(hp, "w").write(out)
    print(f"gen_assets: {len(assets)} assets, {len(image)} bytes in {len(chunks)} files, {total} packed")


if __name__ == "__main__":
    main()
