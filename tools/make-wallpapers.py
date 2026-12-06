#!/usr/bin/env python3
"""
Render the GOS wallpapers (original artwork, MIT licensed like the rest of GOS).

    python3 tools/make-wallpapers.py [OUTPUT_DIR]

Needs python3-numpy and python3-pil. Writes 2560x1600 JPEGs:
  aurora-light/-dark, dunes-light/-dark, tide-light/-dark   (switch with Light/Dark mode)
  nebula, mist, graphite                                    (single pictures)
"""
import os
import sys

import numpy as np
from PIL import Image

W, H = 2560, 1600
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
    os.path.dirname(__file__), "..", "distro", "config", "includes.chroot", "usr", "share", "gos", "wallpapers")
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
U, V = xx / W, yy / H          # 0..1 across and down
TAU = 2 * np.pi


def rgb(h):
    h = h.lstrip("#")
    return np.array([int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)], dtype=np.float32)


def gradient(t, stops):
    """Colour along t (array 0..1) through [(pos, '#hex'), ...]."""
    t = np.clip(t, 0, 1)
    out = np.zeros(t.shape + (3,), np.float32)
    for (p0, c0), (p1, c1) in zip(stops, stops[1:]):
        m = (t >= p0) & (t <= p1)
        k = ((t - p0) / max(p1 - p0, 1e-6))[..., None]
        k = k * k * (3 - 2 * k)  # smooth
        out = np.where(m[..., None], rgb(c0) * (1 - k) + rgb(c1) * k, out)
    return out


def blob(cx, cy, r, aspect=1.0):
    return np.exp(-(((U - cx) * W / H * aspect) ** 2 + (V - cy) ** 2) / (r * r))[..., None]


def save(img, name, seed=1):
    rng = np.random.default_rng(seed)
    img = img + rng.normal(0, 1.0 / 255, img.shape[:2] + (1,)).astype(np.float32)  # film grain: no banding
    img = (np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)
    os.makedirs(OUT, exist_ok=True)
    Image.fromarray(img).save(os.path.join(OUT, name + ".jpg"), quality=90, optimize=True, progressive=True)
    print("wrote", name)


# ------------------------------------------------------------------ aurora: silky ribbons of light
def aurora(dark):
    if dark:
        img = gradient(V, [(0, "#05081C"), (0.6, "#0B1033"), (1, "#170B33")])
        img += blob(0.5, 0.95, 0.55) * rgb("#3A2A8C") * 0.5
    else:
        img = gradient(V, [(0, "#EAF3FF"), (0.55, "#EFEAFF"), (1, "#FBE6F1")])
        img = img * (1 - blob(0.2, 1.0, 0.45) * 0.5) + rgb("#D9E6FF") * blob(0.2, 1.0, 0.45) * 0.5
    palette = [(0, "#4FD1FF"), (0.5, "#7B6CFF"), (1, "#FF5FA8")]
    ribbons = [  # base height, amplitude, frequency, phase, sharp width, soft width, strength
        (0.52, 0.10, 0.80, 0.00, 0.010, 0.16, 1.00),
        (0.60, 0.08, 1.10, 0.35, 0.008, 0.12, 0.85),
        (0.44, 0.07, 0.65, 0.70, 0.012, 0.20, 0.65),
        (0.70, 0.06, 1.40, 0.15, 0.006, 0.09, 0.55),
    ]
    for i, (b, a, f, p, ws, wl, s) in enumerate(ribbons):
        curve = b + a * np.sin(TAU * (f * U + p)) + 0.03 * np.sin(TAU * (2.3 * U + p * 3))
        d = V - curve
        # A sheet of light: crisp lower edge, long soft glow above it.
        inten = np.where(d > 0, np.exp(-(d / ws) ** 2), np.exp(-(d / wl) ** 2))
        inten *= 0.55 + 0.45 * np.sin(TAU * (0.6 * U + p + 0.2 * i)) ** 2
        col = gradient(np.clip(U * 0.9 + 0.1 * np.sin(TAU * (V + p)) + 0.05 * i, 0, 1), palette)
        a3 = (inten * s)[..., None]
        if dark:
            img = img + col * a3 * 0.85
        else:
            img = img * (1 - a3 * 0.72) + col * a3 * 0.72
    if dark:
        img = 1 - np.exp(-img * 1.25)  # soft tone-mapping of the glow
    return img


# ------------------------------------------------------------------ layered hills (dunes, tide)
def layers(sky, sky_glow, cols, rim, waves, dark, seed):
    rng = np.random.default_rng(seed)
    img = gradient(V, sky)
    gx, gy, gr, gc, gs = sky_glow
    img = img + blob(gx, gy, gr) * rgb(gc) * gs
    n = len(cols)
    for i, col in enumerate(cols):
        base = 0.42 + 0.11 * i
        f1, f2 = rng.uniform(0.5, 0.9), rng.uniform(1.4, 2.4)
        p1, p2 = rng.uniform(0, 1), rng.uniform(0, 1)
        amp = 0.05 + 0.012 * i
        h = base + amp * (np.sin(TAU * (f1 * U + p1)) * 0.7 + np.sin(TAU * (f2 * U + p2)) * 0.3)
        if waves:  # sharper crests, like swells
            h = h - amp * 0.35 * np.abs(np.sin(TAU * (f2 * 1.7 * U + p1)))
        d = V - h
        inside = np.clip(d * H / 1.6, 0, 1)[..., None]                      # anti-aliased edge
        shade = 1 - 0.30 * np.clip(d / 0.30, 0, 1)                         # darker further down
        c = rgb(col) * shade[..., None]
        c = c + rgb(rim) * (np.exp(-np.clip(d, 0, None) / 0.010) * (0.22 if dark else 0.30))[..., None] * (d > 0)[..., None]
        # Haze: farther layers fade into the sky.
        haze = (1 - i / n) * (0.35 if not dark else 0.25)
        c = c * (1 - haze) + img * haze
        img = img * (1 - inside) + c * inside
    return img


def dunes(dark):
    if dark:
        return layers([(0, "#0D0B2A"), (0.5, "#2A1650"), (1, "#5A2A5E")], (0.72, 0.30, 0.18, "#FF8A65", 0.35),
                      ["#3B2468", "#4A2A6E", "#5B2F6A", "#6B3260", "#7A3655"], "#FFB38A", False, True, 7)
    return layers([(0, "#FFE9D6"), (0.5, "#FFD3B8"), (1, "#FFB79A")], (0.70, 0.30, 0.13, "#FFF1D0", 0.32),
                  ["#F6A57E", "#EE8E6C", "#E2775F", "#D06253", "#B84E4A"], "#FFE6C8", False, False, 7)


def tide(dark):
    if dark:
        return layers([(0, "#03101F"), (0.5, "#062A44"), (1, "#0B3B5A")], (0.30, 0.25, 0.16, "#4FD1FF", 0.30),
                      ["#0A3556", "#0A3F63", "#09496E", "#075378", "#055C80"], "#7FE3FF", True, True, 11)
    return layers([(0, "#E4F6FF"), (0.5, "#C9ECFF"), (1, "#A9E1FF")], (0.30, 0.27, 0.13, "#FFFFFF", 0.30),
                  ["#7CCBF2", "#5DB6EA", "#3E9EDD", "#2A86CC", "#1E6FB8"], "#E8FBFF", True, False, 11)


# ------------------------------------------------------------------ single pictures
def nebula():
    img = gradient(V, [(0, "#04050F"), (1, "#0A0820")])
    for cx, cy, r, c, s in ((0.30, 0.40, 0.30, "#4FD1FF", 0.45), (0.62, 0.55, 0.36, "#7B6CFF", 0.55),
                            (0.80, 0.30, 0.22, "#FF5FA8", 0.40), (0.45, 0.75, 0.25, "#3A2A8C", 0.50)):
        img = img + blob(cx, cy, r, 0.8) * rgb(c) * s
    rng = np.random.default_rng(3)
    stars = (rng.random((H, W)) > 0.9993).astype(np.float32) * rng.uniform(0.4, 1.0, (H, W)).astype(np.float32)
    img = img + stars[..., None] * 0.9
    return 1 - np.exp(-img * 1.3)


def mist():
    img = gradient(V, [(0, "#F7F9FF"), (1, "#FDF7FB")])
    for cx, cy, r, c, s in ((0.20, 0.25, 0.35, "#BFE9FF", 0.55), (0.75, 0.30, 0.40, "#D9D2FF", 0.55),
                            (0.55, 0.85, 0.40, "#FFD6E8", 0.50), (0.10, 0.90, 0.30, "#D4F5EC", 0.45)):
        a = blob(cx, cy, r, 0.8) * s
        img = img * (1 - a) + rgb(c) * a
    return img


def graphite():
    img = gradient(V, [(0, "#2A2C33"), (1, "#15161A")])
    img = img + blob(0.5, -0.1, 0.6, 0.7) * rgb("#5A6070") * 0.35
    img = img + blob(0.85, 1.0, 0.45, 0.7) * rgb("#3A3550") * 0.30
    return img


if __name__ == "__main__":
    for name, fn in (("aurora", aurora), ("dunes", dunes), ("tide", tide)):
        save(fn(False), name + "-light")
        save(fn(True), name + "-dark")
    save(nebula(), "nebula")
    save(mist(), "mist")
    save(graphite(), "graphite")
