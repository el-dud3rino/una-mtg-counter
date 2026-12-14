"""Upscale 240x240 sim screenshots 4x with Real-ESRGAN (spandrel, CPU).
python upscale.py MODEL in.png [in2.png ...] -o OUTDIR"""
import sys, os
import numpy as np, torch
from PIL import Image
from spandrel import ModelLoader

args = sys.argv[1:]
out = args[args.index("-o") + 1]
args = args[: args.index("-o")]
model = ModelLoader().load_from_file(args[0]).model.eval()
os.makedirs(out, exist_ok=True)
for p in args[1:]:
    im = np.asarray(Image.open(p).convert("RGB"), np.float32) / 255
    # pad so edge pixels upscale cleanly
    x = torch.from_numpy(np.pad(im, ((8, 8), (8, 8), (0, 0)), mode="edge")).permute(2, 0, 1)[None]
    with torch.no_grad():
        y = model(x)[0].permute(1, 2, 0).clamp(0, 1).numpy()
    y = y[32:-32, 32:-32]
    Image.fromarray((y * 255 + 0.5).astype(np.uint8)).save(os.path.join(out, os.path.basename(p)))
    print(p)
