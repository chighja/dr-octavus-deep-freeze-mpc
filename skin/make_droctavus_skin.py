#!/usr/bin/env python3
"""Dr Octavus skin generator (MIT, BIG1990): one 1280x628 page, brushed-metal pedal look with colour-coded octave knobs.
    make_octavius_skin.py <params.json> <out dir>"""
import sys, os, inspect, math
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
import make_highlandc7_skin as hc
mc = hc.mc
from make_mellochonk_skin import font, tracked, rgba, S, W, H, BOLD, MED, REG

CREAM = (236, 230, 216); DIM = (150, 150, 156)
COL = {"dry": (235, 235, 238), "m2": (255, 70, 60), "m1": (255, 150, 40), "p1": (250, 214, 70), "p2": (90, 210, 235), "fx": (190, 190, 198)}


def background(page):
    rng = np.random.default_rng(7)
    ys = np.linspace(0, 1, H)[:, None]
    base = 34 + 14 * (1 - ys) + rng.normal(size=(H, 1)) * 2.2                      # horizontal brushing
    streak = np.convolve(rng.normal(size=H), np.ones(2) / 2, "same")[:, None] * 3.0
    arr = base + streak + rng.normal(size=(H, W)) * 1.4
    rgb = np.stack([arr * 0.98, arr * 1.0, arr * 1.06], -1)
    im = Image.fromarray(np.clip(rgb, 0, 255).astype("uint8"), "RGB").convert("RGBA")
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((16, 16, W - 17, H - 17), radius=22, outline=(12, 12, 14, 255), width=4)
    d.rounded_rectangle((22, 22, W - 23, H - 23), radius=18, outline=(90, 92, 100, 255), width=1)
    for x, y in ((40, 40), (W - 40, 40), (40, H - 40), (W - 40, H - 40)):                  # screws
        d.ellipse((x - 9, y - 9, x + 9, y + 9), fill=(70, 72, 78, 255), outline=(14, 14, 16, 255), width=2)
        d.line((x - 6, y - 2, x + 6, y + 2), fill=(20, 20, 22, 255), width=2)
    f = font(BOLD, 44)
    d.text((80, 62), "DR. OCTAVUS", font=f, fill=(12, 12, 14, 255), anchor="lm")
    d.text((79, 61), "DR. OCTAVUS", font=f, fill=(255, 168, 56, 255), anchor="lm")
    tracked(d, (W - 80, 62), "POLYPHONIC OCTAVE GENERATOR", font(MED, 15), CREAM, 0.32, "r")
    d.line((80, 100, W - 80, 100), fill=(255, 168, 56, 200), width=2)
    lg = Image.open(os.path.join(HERE, "big1990_logo.png")).convert("RGBA")
    a = np.array(lg); a[:, :, :3] = 235; a[:, :, 3] = (a[:, :, 3] * 0.5).astype("uint8")
    lg = Image.fromarray(a); lg = lg.resize((int(16 * lg.width / lg.height), 16), Image.LANCZOS)
    im.alpha_composite(lg, (80, 588))
    return im


hc.background = background


class Tab(hc.Tab):
    def oknob(self, param, x, y, size, label, sub, colkey):
        c = COL[colkey]
        self.ctl.append(dict(kind="strip", key="ok%d" % size, param=param, x=x - size // 2, y=y - size // 2, w=size, h=size, orient="Vertical",
                             frame=lambda v, s=size: hc.knob_frame(s, v)))
        for i in range(21):                                                                 # coloured level dots around the knob
            a = math.radians(135 + 270 * i / 20); r = size * 0.5 + 9
            rr = 2.6 if i % 5 == 0 else 1.7
            self.d.ellipse((x + math.cos(a) * r - rr, y + math.sin(a) * r - rr, x + math.cos(a) * r + rr, y + math.sin(a) * r + rr), fill=c)
        tracked(self.d, (x, y + size // 2 + 36), label, font(BOLD, 19), c, 0.12, "m")
        if sub: tracked(self.d, (x, y + size // 2 + 58), sub, font(MED, 11), DIM, 0.25, "m")


def tab_main():
    t = Tab("DR. OCTAVUS", "")
    d = t.d
    t.oknob("Dry", 200, 240, 96, "DRY", "ORIGINAL", "dry")
    d.line((300, 150, 300, 400), fill=(90, 92, 100), width=2)
    t.oknob("-2 Oct", 430, 240, 108, "-2 OCT", "TWO DOWN", "m2")
    t.oknob("-1 Oct", 650, 240, 108, "-1 OCT", "ONE DOWN", "m1")
    t.oknob("+1 Oct", 870, 240, 108, "+1 OCT", "ONE UP", "p1")
    t.oknob("+2 Oct", 1090, 240, 108, "+2 OCT", "TWO UP", "p2")
    d.line((80, 424, W - 80, 424), fill=(90, 92, 100), width=1)
    t.oknob("Filter", 250, 508, 72, "FILTER", "", "fx")
    t.oknob("Attack", 450, 508, 72, "ATTACK", "", "fx")
    t.oknob("Detune", 650, 508, 72, "DETUNE", "", "fx")
    t.oknob("Output", 1090, 508, 72, "OUTPUT", "", "fx")
    t.pillsw("Mode", 870, 500, (2, 1), (104, 48), ["Smooth", "Tight"], 14)
    tracked(d, (870, 548), "MODE", font(BOLD, 14), COL["fx"], 0.12, "m")
    t.q = ["Dry", "-2 Oct", "-1 Oct", "+1 Oct", "+2 Oct", "Filter", "Attack", "Detune", "Mode", "Output"]
    return t


src = inspect.getsource(mc.build).replace("[tab_synth(), tab_dual(), tab_fx()]", "[tab_main()]").replace("pm = {\"Q-Link %d\" % (k + 1): k for k in range(16)}", "pm = {\"Q-Link %d\" % (k + 1): (k if k < len(idx) else -1) for k in range(16)}")
ns = dict(vars(mc)); ns.update(tab_main=tab_main)
exec(src, ns)
if __name__ == "__main__":
    ns["build"](sys.argv[1], sys.argv[2])
