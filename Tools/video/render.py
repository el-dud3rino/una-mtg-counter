"""Mana Life hype video. Writes raw RGB frames to stdout.
python render.py land|vert [t ...]   (1920x1080 or 1080x1920, 30 fps; with times, writes preview PNGs)

The edit, captions and beat flashes follow the first Mana Life video, so the
cuts land on its music. The watch screen comes from screens.txt (timeline.py):
simulator frames upscaled 4x by Real-ESRGAN, set in the black UNA Watch render
from the SDK Figma kit, with a glow on each button while it is pressed."""
import hashlib, importlib.util, io, math, os, sys, zipfile
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

MODE = sys.argv[1]
W, H = (1920, 1080) if MODE == "land" else (1080, 1920)
VERT = MODE == "vert"
FPS = 30
NFRAMES = 1378                      # 45.93 s, the length of the music
DUR = NFRAMES / FPS
G = "/g"
REPO = G + "/una-mtg-counter"
SIMOUT = REPO + "/sim-out"
FIG = G + "/una-sdk/Docs/Templates/Figma-UI-Kit/UNA-Watch-UI-Resource-Pack.fig"
FONTS = G + "/una-sdk/Docs/Tutorials/Buttons/Software/Apps/TouchGFX-GUI/assets/fonts/"
HERE = os.path.dirname(os.path.abspath(__file__))

WHITE = (255, 255, 255)
GREY = (200, 204, 212)
# glow colours, one per mana colour (brighter than the watch palette)
C = dict(white=(230, 214, 150), blue=(47, 110, 230), black=(120, 110, 140),
         red=(235, 90, 20), green=(30, 170, 70))


def font(w, s):
    return ImageFont.truetype(FONTS + f"Poppins-{w}.ttf", s)


# ---------- watch ----------
HCX, HCY, HD = 999.5, 1010.5, 734.0
_z = zipfile.ZipFile(FIG)
_render = Image.open(io.BytesIO(_z.read(next(n for n in _z.namelist() if n.endswith("7214c36d"))))).convert("RGBA")
SCREEN_D = 640 if VERT else 560
FRAME_S = (238 * SCREEN_D / 240.0) / HD
FRAME = _render.resize((round(_render.width * FRAME_S), round(_render.height * FRAME_S)), Image.LANCZOS)
FCX, FCY = HCX * FRAME_S, HCY * FRAME_S
WATCH_C = (W // 2, 690) if VERT else (1350, 540)
# button faces in the 2000 px render (outer edge of each button)
BTN = {"L1": (452, 735), "L2": (452, 1290), "R1": (1548, 735), "R2": (1548, 1290)}

# sim frames are upscaled once per distinct picture (vid-uniq/4x/<md5>.png)
_screen_cache, _digest = {}, {}


def screen(name):
    if name not in _digest:
        _digest[name] = hashlib.md5(open(f"{SIMOUT}/{name}.png", "rb").read()).hexdigest()
    h = _digest[name]
    if h not in _screen_cache:
        im = Image.open(f"{SIMOUT}/vid-uniq/4x/{h}.png").convert("RGB")
        big = im.resize((SCREEN_D, SCREEN_D), Image.LANCZOS)
        m = Image.new("L", (SCREEN_D * 4, SCREEN_D * 4), 0)
        ImageDraw.Draw(m).ellipse((0, 0, SCREEN_D * 4 - 1, SCREEN_D * 4 - 1), fill=255)
        sp = big.convert("RGBA")
        sp.putalpha(m.resize((SCREEN_D, SCREEN_D), Image.LANCZOS))
        _screen_cache[h] = sp
    return _screen_cache[h]


SCREENS = {}
for line in open(os.path.join(HERE, "screens.txt")):
    t, name, btn = line.split()
    SCREENS[round(float(t) * FPS)] = (name, [] if btn == "-" else btn.split(","))
WATCH_IN, WATCH_OUT = min(SCREENS) / FPS, (max(SCREENS) + 1) / FPS


def glow_sprite(r, col):
    s = r * 4
    yy, xx = np.mgrid[0:s, 0:s].astype(np.float32) - s / 2
    a = np.exp(-(xx ** 2 + yy ** 2) / (2 * (r * 0.55) ** 2))
    sp = Image.new("RGBA", (s, s), col + (0,))
    sp.putalpha(Image.fromarray((a * 255).astype(np.uint8)))
    return sp


PRESS = glow_sprite(int(SCREEN_D * 0.07), (255, 250, 235))


# ---------- helpers ----------
def ease(x):
    x = min(max(x, 0.0), 1.0)
    return 1 - (1 - x) ** 3


def with_alpha(sp, a):
    if a >= 0.999:
        return sp
    sp = sp.copy()
    sp.putalpha(sp.getchannel("A").point(lambda v: int(v * a)))
    return sp


def paste(canvas, sp, x, y, a=1.0):
    if a <= 0.001:
        return
    x, y = int(round(x)), int(round(y))
    l, t = max(0, -x), max(0, -y)
    r, b = min(sp.width, W - x), min(sp.height, H - y)
    if r <= l or b <= t:
        return
    part = sp.crop((l, t, r, b)) if (l, t, r, b) != (0, 0, sp.width, sp.height) else sp
    canvas.alpha_composite(with_alpha(part, a), (x + l, y + t))


def text_sprite(lines, size, weight="SemiBold", align="left", spacing=1.08, maxw=None):
    f = font(weight, size)
    asc, desc = f.getmetrics()
    lh = int(size * spacing)
    out = []
    for txt, col in lines:
        if maxw is None:
            out.append((txt, col))
            continue
        cur = ""
        for word in txt.split(" "):
            test = (cur + " " + word).strip()
            if f.getlength(test) <= maxw or not cur:
                cur = test
            else:
                out.append((cur, col))
                cur = word
        out.append((cur, col))
    wmax = int(max(f.getlength(t) for t, _ in out)) + 8
    sp = Image.new("RGBA", (wmax, lh * (len(out) - 1) + asc + desc + 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(sp)
    for i, (t, col) in enumerate(out):
        x = 0 if align == "left" else (wmax - f.getlength(t)) / 2
        d.text((x, i * lh), t, font=f, fill=col)
    return sp


def bar(col, w=72, h=6):
    sp = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(sp).rounded_rectangle((0, 0, w - 1, h - 1), h // 2, fill=col)
    return sp


# the five pips, from the app's own art script, drawn large and smoothed
_spec = importlib.util.spec_from_file_location("make_art", REPO + "/Tools/make_art.py")
_art = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_art)


def pips(size, gap):
    out = []
    for name, pal in _art.MANA:
        out.append(_art.pip(name, pal, size * 4).resize((size, size), Image.LANCZOS))
    return out, gap


# ---------- background ----------
LW, LH = W // 4, H // 4
_yy, _xx = np.mgrid[0:LH, 0:LW].astype(np.float32)
_dither = (np.random.default_rng(1).random((H, W, 1)) * 2 - 1).astype(np.float32) * 1.2
BASE = np.array([7, 8, 12], np.float32)


def background(t, cols):
    img = np.zeros((LH, LW, 3), np.float32) + BASE
    anchors = [(0.22, 0.28), (0.8, 0.72), (0.65, 0.18)] if not VERT else [(0.25, 0.2), (0.78, 0.62), (0.3, 0.85)]
    for i, (col, inten) in enumerate(cols):
        if inten <= 0:
            continue
        ax, ay = anchors[i % 3]
        cx = (ax + 0.05 * math.sin(t * 0.35 + i * 2.1)) * LW
        cy = (ay + 0.05 * math.cos(t * 0.29 + i * 1.3)) * LH
        sig = 0.21 * max(LW, LH)
        g = np.exp(-((_xx - cx) ** 2 + (_yy - cy) ** 2) / (2 * sig * sig))
        img += g[..., None] * np.array(col, np.float32) * 0.24 * inten
    full = np.asarray(Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).resize((W, H), Image.BILINEAR), np.float32)
    full += _dither
    return Image.fromarray(np.clip(full, 0, 255).astype(np.uint8)).convert("RGBA")


# ---------- scenes (times from the first video, on its beats) ----------
SC = []


def scene(a, b, kind, **kw):
    SC.append(dict(a=a, b=b, kind=kind, **kw))


R, B, Gn, Wh, Bk = C["red"], C["blue"], C["green"], C["white"], C["black"]
scene(0.0, 1.9, "words", steps=[(0.0, "GAME"), (0.5, "GAME\nNIGHT.")], glow=[])
scene(1.9, 2.367, "words", steps=[(0, "NO PHONES.")], glow=[])
scene(2.367, 2.833, "words", steps=[(0, "NO DICE.")], glow=[])
scene(2.833, 3.3, "words", steps=[(0, "NO PAPER.")], glow=[])
scene(3.3, 7.5, "logo", pip_at=[0.47, 0.7, 0.95, 1.2, 1.45], name_at=1.9, sub_at=2.6, glow=[(B, 0.9), (Gn, 0.8), (R, 0.6)])
scene(7.5, 10.5, "feat", accent=R, title=["PICK YOUR", "COLOURS"],
      body="Five colours, five pips. Each player chooses with their own buttons.", glow=[(R, 0.9), (B, 0.7)])
scene(10.5, 15.0, "feat", accent=R, title=["TWO PLAYERS.", "ONE WATCH."],
      body="Set it between you. Your side, your buttons, your total.", glow=[(R, 1.0), (B, 0.7)])
scene(15.0, 17.5, "feat", accent=R, title=["HOLD FOR", "FIVES"],
      body="Big hit? Hold the button and it counts 5, 10, 15...", glow=[(B, 1.0), (R, 0.4)])
scene(17.5, 21.1, "feat", accent=B, title=["EVERY", "CHANGE,", "LOGGED"],
      body="The last three changes sit under each total. No more arguments.", glow=[(R, 1.0), (B, 0.6)])
scene(21.1, 23.467, "feat", accent=Gn, title=["UP TO FOUR", "PLAYERS"],
      body="Two, three or four at the table. Start at 20, 30 or 40.", glow=[(Wh, 0.9), (Gn, 0.8)])
scene(23.467, 25.333, "feat", accent=Gn, title=["A SEAT FOR", "EVERY COLOUR"],
      body="Each corner of the table in its player's colour.", glow=[(Gn, 1.0), (B, 0.7), (Wh, 0.5)])
scene(25.333, 30.0, "feat", accent=R, title=["PASS IT ROUND", "THE TABLE"],
      body="Pick a seat, tap its life. Every seat keeps its own log.", glow=[(Gn, 0.9), (R, 0.7), (Wh, 0.5)])
scene(30.0, 35.167, "feat", accent=R, title=["COMMANDER", "DAMAGE.", "BUILT IN."],
      body="Counted per commander, per player, apart from life.", glow=[(R, 0.9), (B, 0.8)])
scene(35.167, 37.5, "feat", accent=R, title=["21 FROM ONE", "COMMANDER?"],
      body="You're out. Mana Life marks it in red.", glow=[(R, 1.0), (B, 0.4)])
MONTAGE = [(37.5, "PICK.", [(B, 0.9)]), (38.0, "TAP.", [(B, 0.9), (R, 0.4)]), (38.467, "HOLD.", [(B, 0.8)]),
           (38.933, "LOG.", [(R, 0.9)]), (39.4, "PASS.", [(Wh, 0.8), (Gn, 0.6)]),
           (39.867, "TRACK.", [(R, 0.8), (B, 0.6)]), (40.333, "WIN.", [(R, 0.9), (Gn, 0.6)])]
for i, (a, word, gl) in enumerate(MONTAGE):
    b = MONTAGE[i + 1][0] if i + 1 < len(MONTAGE) else 40.8
    scene(a, b, "beat", word=word, glow=gl)
scene(40.8, DUR, "end", pip_at=[0.4, 0.5, 0.6, 0.7, 0.8], name_at=0.7, sub_at=0.95, tag_at=1.1, out=(43.9, 44.9),
      glow=[(B, 0.9), (Wh, 0.6), (R, 0.6)])
FLASH = [(3.3, 0.9, 0.14)] + [(a, 0.5, 0.1) for a, _, _ in MONTAGE] + [(40.8, 1.0, 0.4)]

TS = 92 if VERT else 84
BS = 38 if VERT else 36
CARD = 150 if VERT else 140
TEXT_W = 960 if VERT else 640
PIPS, PIP_GAP = pips(96 if VERT else 84, 22)
for s in SC:
    k = s["kind"]
    if k == "words":
        s["sps"] = [(u, text_sprite([(l, WHITE) for l in txt.split("\n")], CARD, "SemiBold", align="center", spacing=1.02))
                    for u, txt in s["steps"]]
    elif k == "feat":
        al = "center" if VERT else "left"
        title = [" ".join(s["title"])] if VERT else s["title"]
        s["bar"] = bar(s["accent"])
        s["tsp"] = text_sprite([(l, WHITE) for l in title], TS, "SemiBold", align=al, spacing=1.05, maxw=TEXT_W if VERT else None)
        s["bsp"] = text_sprite([(s["body"], GREY)], BS, "Regular", align=al, spacing=1.4, maxw=TEXT_W - 20)
    elif k == "beat":
        s["sp"] = text_sprite([(s["word"], WHITE)], 190 if VERT else 170, "SemiBold", align="center")
    elif k in ("logo", "end"):
        s["name"] = text_sprite([("MANA LIFE", WHITE)], 150 if VERT else 140, "SemiBold", align="center")
        s["sub_sp"] = text_sprite([("The life counter for the UNA Watch", GREY)], 44 if VERT else 40, "Regular", align="center")
        if k == "end":
            s["tag"] = text_sprite([("2-4 players  ·  commander damage  ·  no phone on the table", (150, 154, 166))],
                                   30 if VERT else 28, "Regular", align="center", maxw=W - 120)


def fade_io(u, D, fin=0.45, fout=0.3, delay=0.0):
    return ease((u - delay) / fin) * min(1.0, max(0.0, (D - u) / fout))


def glow_at(t):
    cur = next((s for s in SC if s["a"] <= t < s["b"]), SC[-1])
    i = SC.index(cur)
    cols = list(cur["glow"])
    if i > 0 and t - cur["a"] < 0.6:
        k = (t - cur["a"]) / 0.6
        cols = [(c, v * k) for c, v in cols] + [(c, v * (1 - k)) for c, v in SC[i - 1]["glow"]]
    return cols


def draw_watch(cv, t, n):
    if n not in SCREENS:
        return
    a = ease((t - WATCH_IN) / 0.5)
    slide = (1 - ease((t - WATCH_IN) / 0.7)) * 60
    cx, cy = WATCH_C[0], WATCH_C[1] + slide
    name, down = SCREENS[n]
    paste(cv, screen(name), cx - SCREEN_D / 2, cy - SCREEN_D / 2, a)
    paste(cv, FRAME, cx - FCX, cy - FCY, a)
    for b in down:
        bx, by = BTN[b]
        x, y = cx - FCX + bx * FRAME_S, cy - FCY + by * FRAME_S
        paste(cv, PRESS, x - PRESS.width / 2, y - PRESS.height / 2, a * 0.85)


def logo_block(cv, s, u):
    """pips row, MANA LIFE, subtitle (and the end card's tag line), centred"""
    pw = PIPS[0].width
    row_w = 5 * pw + 4 * PIP_GAP
    parts_h = pw + 34 + s["name"].height + 14 + s["sub_sp"].height + (18 + s["tag"].height if "tag" in s else 0)
    y = (H - parts_h) / 2 - (60 if VERT else 20)
    x0 = (W - row_w) / 2
    for i, p in enumerate(PIPS):
        k = ease((u - s["pip_at"][i]) / 0.3)
        if k <= 0:
            continue
        sc = 0.6 + 0.4 * k + 0.12 * math.sin(min(1, k) * math.pi)
        sp = p.resize((max(1, int(pw * sc)), max(1, int(pw * sc))), Image.LANCZOS)
        paste(cv, sp, x0 + i * (pw + PIP_GAP) + (pw - sp.width) / 2, y + (pw - sp.height) / 2, min(1, k * 1.5))
    y += pw + 34
    for key, at, gap in (("name", "name_at", 14), ("sub_sp", "sub_at", 18), ("tag", "tag_at", 0)):
        if key not in s:
            continue
        sp = s[key]
        a = ease((u - s[at]) / 0.4)
        off = (1 - ease((u - s[at]) / 0.5)) * 30
        paste(cv, sp, (W - sp.width) / 2, y + off, a)
        y += sp.height + gap


def frame(n):
    t = n / FPS
    cv = background(t, glow_at(t))
    for s in SC:
        if not (s["a"] <= t < s["b"]):
            continue
        u, D = t - s["a"], s["b"] - s["a"]
        k = s["kind"]
        if k == "words":
            u0, sp = [x for x in s["sps"] if x[0] <= u][-1]
            uu = u - u0
            sc = 1.0 + 0.06 * (1 - ease(uu / 0.35))
            if sc > 1.001:
                sp = sp.resize((int(sp.width * sc), int(sp.height * sc)), Image.BILINEAR)
            a = ease(uu / 0.12) if u0 == 0 else 1.0
            paste(cv, sp, (W - sp.width) / 2, (H - sp.height) / 2, a)
        elif k == "feat":
            if VERT:
                y = 1420
                for sp, dl, gap in ((s["bar"], 0.05, 34), (s["tsp"], 0.12, 26), (s["bsp"], 0.3, 0)):
                    a = fade_io(u, D, delay=dl)
                    off = (1 - ease((u - dl) / 0.5)) * 36
                    paste(cv, sp, (W - sp.width) / 2, y + off, a)
                    y += sp.height + gap
            else:
                th = s["bar"].height + 30 + s["tsp"].height + 24 + s["bsp"].height
                y, x = (H - th) / 2, 150
                for sp, dl, gap in ((s["bar"], 0.05, 30), (s["tsp"], 0.12, 24), (s["bsp"], 0.3, 0)):
                    a = fade_io(u, D, delay=dl)
                    off = (1 - ease((u - dl) / 0.5)) * 36
                    paste(cv, sp, x, y + off, a)
                    y += sp.height + gap
        elif k == "beat":
            sp = s["sp"]
            sc = 1.0 + 0.08 * (1 - ease(u / 0.3))
            sp = sp.resize((int(sp.width * sc), int(sp.height * sc)), Image.BILINEAR) if sc > 1.001 else sp
            if VERT:
                paste(cv, sp, (W - sp.width) / 2, 1460 - (sp.height - s["sp"].height) / 2)
            else:
                paste(cv, sp, 150 - (sp.width - s["sp"].width) / 2, (H - sp.height) / 2)
        elif k in ("logo", "end"):
            logo_block(cv, s, u)
    draw_watch(cv, t, n)
    out = cv.convert("RGB")
    # flashes on the beats
    fl = 0.0
    for a, amp, dec in FLASH:
        if a <= t < a + dec * 3:
            fl = max(fl, amp * math.exp(-(t - a) / dec))
    if fl > 0.01:
        out = Image.blend(out, Image.new("RGB", (W, H), (235, 235, 240)), min(fl, 1.0))
    # fade in from black at the start, out at the end card
    g = min(1.0, t / 0.15)
    end = SC[-1]["out"]
    if t > end[0]:
        g = min(g, max(0.0, (end[1] - t) / (end[1] - end[0])))
    if g < 1:
        out = Image.blend(Image.new("RGB", (W, H)), out, g)
    return out


if __name__ == "__main__":
    only = sys.argv[2:]
    if only:
        os.makedirs("/s/preview", exist_ok=True)
        for ts in only:
            frame(round(float(ts) * FPS)).save(f"/s/preview/{MODE}-{ts}.png")
        sys.exit()
    o = sys.stdout.buffer
    for n in range(NFRAMES):
        o.write(frame(n).tobytes())
