#!/usr/bin/env python3
"""montage.py — screenshots side by side, half size: montage.py out.png a.png b.png ..."""
import sys
from PIL import Image

ims = [Image.open(p).convert("RGB") for p in sys.argv[2:]]
w, h = ims[0].size
cols = min(3, len(ims))
rows = (len(ims) + cols - 1) // cols
out = Image.new("RGB", (cols * w // 2, rows * h // 2))
for i, im in enumerate(ims):
    out.paste(im.resize((w // 2, h // 2)), ((i % cols) * w // 2, (i // cols) * h // 2))
out.save(sys.argv[1])
