"""art.py — DISK FULL's pictures, tiles and sprites, drawn in code

make_all(preview_dir) returns [(NAME, bytes, what)]; CONSTANTS are
[(NAME, value, what)] for assets.h.
"""
import pictures
import sprites
import tiles

CONSTANTS = []


def make_all(preview_dir=None):
    out = []
    out += sprites.make(preview_dir, CONSTANTS)
    out += pictures.make(preview_dir, CONSTANTS)
    out += tiles.make(preview_dir, CONSTANTS)
    return out
