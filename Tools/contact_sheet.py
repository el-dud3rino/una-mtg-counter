#!/usr/bin/env python3
"""Lay simulator runs' screenshots out on one sheet: python Tools/contact_sheet.py DIR [DIR...] OUT.png"""
import glob, os, sys
from PIL import Image, ImageDraw

shots = [p for d in sys.argv[1:-1] for p in sorted(glob.glob(os.path.join(d, "*.png")))]
cols = 3
rows = (len(shots) + cols - 1) // cols
sheet = Image.new("RGB", (cols * 250, rows * 268), "#202020")
d = ImageDraw.Draw(sheet)
for i, path in enumerate(shots):
    x, y = (i % cols) * 250 + 5, (i // cols) * 268 + 5
    sheet.paste(Image.open(path).convert("RGB"), (x, y))
    d.text((x, y + 243), os.path.basename(os.path.dirname(path)) + "/" + os.path.basename(path), fill="#CCCCCC")
sheet.save(sys.argv[-1])
