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
    ice = COL["p2"]
    tracked(d, (592, 63), "DEEP FREEZE", font(BOLD, 28), (6, 14, 24), 0.22, "m")
    tracked(d, (591, 62), "DEEP FREEZE", font(BOLD, 28), ice, 0.22, "m")
    tracked(d, (W - 80, 62), "POLYPHONIC OCTAVE GENERATOR", font(MED, 15), CREAM, 0.32, "r")
    d.line((80, 100, W - 80, 100), fill=(255, 168, 56, 200), width=2)
    lg = Image.open(os.path.join(HERE, "big1990_logo.png")).convert("RGBA")
    a = np.array(lg); a[:, :, :3] = 235; a[:, :, 3] = (a[:, :, 3] * 0.5).astype("uint8")
    lg = Image.fromarray(a); lg = lg.resize((int(16 * lg.width / lg.height), 16), Image.LANCZOS)
    im.alpha_composite(lg, (W // 2 - lg.width // 2, 596))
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


def stomp_img(size, on):
    n = size * S
    im = rgba(n, n); d = ImageDraw.Draw(im); c = n / 2
    if on:
        gl = rgba(n, n); ImageDraw.Draw(gl).ellipse((c - n * 0.5, c - n * 0.5, c + n * 0.5, c + n * 0.5), fill=(110, 200, 255, 150))
        im = Image.alpha_composite(im, gl.filter(ImageFilter.GaussianBlur(n * 0.07))); d = ImageDraw.Draw(im)
    d.ellipse((c - n * 0.42, c - n * 0.42, c + n * 0.42, c + n * 0.42), fill=(14, 14, 16, 255), outline=(120, 122, 130, 255), width=2 * S)
    for i in range(14):                                                                     # brushed dome
        k = i / 13; r = n * (0.36 - 0.2 * k); v = int((70 if not on else 120) + 60 * k)
        col = (v, v + 2, v + 8) if not on else (int(60 + 120 * k), int(140 + 90 * k), 255)
        d.ellipse((c - r, c - r + n * 0.01 * (1 - k), c + r, c + r + n * 0.01 * (1 - k)), fill=col + (255,))
    d.ellipse((c - n * 0.2, c - n * 0.3, c - n * 0.02, c - n * 0.16), fill=(255, 255, 255, 120 if on else 60))
    return im.resize((size, size), Image.LANCZOS)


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
    ice = (150, 220, 255)
    t.oknob("Filter", 150, 508, 64, "FILTER", "", "fx")
    t.ctl.append(dict(kind="toggle", key="stomp84", param="Freeze", x=270 - 42, y=496 - 42, w=84, h=84,
                      on=lambda: stomp_img(84, True), off=lambda: stomp_img(84, False)))
    tracked(d, (270, 560), "FREEZE", font(BOLD, 19), ice, 0.12, "m")
    t.pillsw("Freeze Mode", 400, 500, (2, 1), (68, 44), ["Latch", "Moment"], 12)
    tracked(d, (400, 548), "FREEZE MODE", font(BOLD, 12), ice, 0.12, "m")
    t.oknob("Release", 540, 508, 64, "RELEASE", "", "fx")
    t.oknob("Frz Level", 660, 508, 64, "FRZ LEVEL", "", "fx")
    d.line((205, 446, 235, 446), fill=ice, width=1); d.line((385, 446, 710, 446), fill=ice, width=1)
    tracked(d, (310, 446), "DEEP FREEZE", font(BOLD, 12), ice, 0.3, "m")
    d.line((205, 446, 205, 454), fill=ice, width=1); d.line((710, 446, 710, 454), fill=ice, width=1)
    t.oknob("Attack", 800, 508, 64, "ATTACK", "", "fx")
    t.oknob("Detune", 910, 508, 64, "DETUNE", "", "fx")
    t.pillsw("Mode", 1018, 500, (2, 1), (62, 44), ["Smooth", "Tight"], 12)
    tracked(d, (1018, 548), "MODE", font(BOLD, 12), COL["fx"], 0.12, "m")
    t.oknob("Output", 1130, 508, 64, "OUTPUT", "", "fx")
    t.q = ["Dry", "-2 Oct", "-1 Oct", "+1 Oct", "+2 Oct", "Filter", "Attack", "Detune", "Mode", "Output", "Freeze", "Freeze Mode", "Release", "Frz Level"]
    return t


src = inspect.getsource(mc.build).replace("[tab_synth(), tab_dual(), tab_fx()]", "[tab_main()]").replace("pm = {\"Q-Link %d\" % (k + 1): k for k in range(16)}", "pm = {\"Q-Link %d\" % (k + 1): (k if k < len(idx) else -1) for k in range(16)}")
ns = dict(vars(mc)); ns.update(tab_main=tab_main)
exec(src, ns)
if __name__ == "__main__":
    ns["build"](sys.argv[1], sys.argv[2])
