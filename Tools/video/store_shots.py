"""Store screenshots: each 4x upscaled screen set in the black UNA Watch render.

    python store_shots.py SRC_DIR OUT_DIR

SRC_DIR holds the Real-ESRGAN 4x screens (960x960). Writes 1200x1200 PNGs on a
dark background, each under the store's 1 MB limit.
"""
import io
import os
import sys
import zipfile

from PIL import Image, ImageDraw

G = "/g"
FIG = G + "/una-sdk/Docs/Templates/Figma-UI-Kit/UNA-Watch-UI-Resource-Pack.fig"
HCX, HCY, HD = 999.5, 1010.5, 734.0      # screen hole centre and diameter in the 2000 px render
SCREEN_D = 600
SIZE = 1200
BG = (12, 12, 16)

src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
z = zipfile.ZipFile(FIG)
render = Image.open(io.BytesIO(z.read(next(n for n in z.namelist() if n.endswith("7214c36d"))))).convert("RGBA")
s = (238 * SCREEN_D / 240.0) / HD
frame = render.resize((round(render.width * s), round(render.height * s)), Image.LANCZOS)
fcx, fcy = HCX * s, HCY * s

mask = Image.new("L", (SCREEN_D * 4, SCREEN_D * 4), 0)
ImageDraw.Draw(mask).ellipse((0, 0, SCREEN_D * 4 - 1, SCREEN_D * 4 - 1), fill=255)
mask = mask.resize((SCREEN_D, SCREEN_D), Image.LANCZOS)

for f in sorted(os.listdir(src)):
    if not f.endswith(".png"):
        continue
    scr = Image.open(os.path.join(src, f)).convert("RGB").resize((SCREEN_D, SCREEN_D), Image.LANCZOS).convert("RGBA")
    scr.putalpha(mask)
    cv = Image.new("RGBA", (SIZE, SIZE), BG + (255,))
    cx = cy = SIZE // 2
    cv.alpha_composite(scr, (cx - SCREEN_D // 2, cy - SCREEN_D // 2))
    cv.alpha_composite(frame, (round(cx - fcx), round(cy - fcy)))
    cv.convert("RGB").save(os.path.join(out, f), optimize=True)
    print(f, os.path.getsize(os.path.join(out, f)))
