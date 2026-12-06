#!/usr/bin/env python3
"""
Render the GOS intro video (1920x1080, 30 fps, ~27 s, H.264 + AAC).

    python3 tools/make-intro.py OUTPUT.mp4 [--assets DIR]

Needs python3-cairo, python3-numpy, python3-pil, ffmpeg and the Inter font.
Everything is drawn here from the GOS logo geometry and wallpapers; the
optional --assets folder can hold app icons (cove.png, writer.png, calc.png,
impress.png) for the feature scenes. The soundtrack is synthesized too, so the
whole film is original GOS material (MIT licence).
"""
import math
import os
import subprocess
import sys
import wave

import cairo
import numpy as np
from PIL import Image

W, H, FPS = 1920, 1080, 30
DURATION = 27.0
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
WALL = os.path.join(ROOT, "distro", "config", "includes.chroot", "usr", "share", "gos", "wallpapers")
FONT = "Inter"

RING = [(0, "#4FD1FF"), (0.5, "#7B6CFF"), (1, "#FF5FA8")]
ACCENTS = ["#0A84FF", "#BF5AF2", "#FF375F", "#FF453A", "#FF9F0A", "#FFD60A", "#30D158", "#8E8E93"]


# ------------------------------------------------------------------ helpers
def hexc(h, a=1.0):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)) + (a,)


def clamp(x, lo=0.0, hi=1.0):
    return max(lo, min(hi, x))


def prog(t, start, dur):
    return clamp((t - start) / dur)


def ease_out(x):
    return 1 - (1 - x) ** 3


def ease_in_out(x):
    return 4 * x ** 3 if x < 0.5 else 1 - (-2 * x + 2) ** 3 / 2


def ease_back(x):
    c1, c3 = 1.70158, 2.70158
    return 1 + c3 * (x - 1) ** 3 + c1 * (x - 1) ** 2


def fade(t, start, end, fin=0.6, fout=0.6):
    """1 inside [start, end], fading in/out at the edges."""
    return min(prog(t, start, fin), 1 - prog(t, end - fout, fout))


def load_cover(path, w=W, h=H):
    img = Image.open(path).convert("RGB")
    s = max(w / img.width, h / img.height)
    img = img.resize((int(img.width * s + 0.5), int(img.height * s + 0.5)), Image.LANCZOS)
    l, t = (img.width - w) // 2, (img.height - h) // 2
    return to_surface(img.crop((l, t, l + w, t + h)))


_BUFFERS = []


def to_surface(img):
    img = img.convert("RGBA")
    arr = np.array(img, dtype=np.uint8)
    a = arr[..., 3:4].astype(np.uint16)
    bgra = np.concatenate([(arr[..., 2:3] * a // 255), (arr[..., 1:2] * a // 255),
                           (arr[..., 0:1] * a // 255), a], axis=2).astype(np.uint8)  # premultiplied
    bgra = np.ascontiguousarray(bgra)
    surf = cairo.ImageSurface.create_for_data(memoryview(bgra), cairo.FORMAT_ARGB32, img.width, img.height,
                                              cairo.ImageSurface.format_stride_for_width(cairo.FORMAT_ARGB32, img.width))
    _BUFFERS.append(bgra)  # cairo does not own the pixels: keep them alive
    return surf


def load_icon(name, assets):
    if not assets:
        return None
    p = os.path.join(assets, name)
    return to_surface(Image.open(p)) if os.path.exists(p) else None


def paint_bg(cr, surf, alpha, zoom=1.0, dx=0.0):
    if alpha <= 0:
        return
    cr.save()
    cr.translate(W / 2 + dx, H / 2)
    cr.scale(zoom, zoom)
    cr.translate(-W / 2, -H / 2)
    cr.set_source_surface(surf, 0, 0)
    cr.get_source().set_filter(cairo.FILTER_GOOD)
    cr.paint_with_alpha(alpha)
    cr.restore()


def rounded(cr, x, y, w, h, r):
    cr.new_sub_path()
    cr.arc(x + w - r, y + r, r, -math.pi / 2, 0)
    cr.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
    cr.arc(x + r, y + h - r, r, math.pi / 2, math.pi)
    cr.arc(x + r, y + r, r, math.pi, 3 * math.pi / 2)
    cr.close_path()


def text(cr, s, x, y, size, color, alpha=1.0, weight=cairo.FONT_WEIGHT_BOLD, align="center", spacing=0):
    if alpha <= 0:
        return
    cr.save()
    cr.select_font_face(FONT, cairo.FONT_SLANT_NORMAL, weight)
    cr.set_font_size(size)
    ext = cr.text_extents(s)
    width = ext.x_advance + spacing * (len(s) - 1)
    x0 = x - width / 2 if align == "center" else x
    cr.set_source_rgba(*hexc(color, alpha))
    if spacing:
        for ch in s:
            cr.move_to(x0, y)
            cr.show_text(ch)
            x0 += cr.text_extents(ch).x_advance + spacing
    else:
        cr.move_to(x0, y)
        cr.show_text(s)
    cr.restore()


def glass(cr, x, y, w, h, r, dark, alpha):
    cr.save()
    rounded(cr, x, y, w, h, r)
    cr.set_source_rgba(*(hexc("#1C1C24", 0.55 * alpha) if dark else hexc("#FFFFFF", 0.62 * alpha)))
    cr.fill_preserve()
    cr.set_line_width(1.5)
    cr.set_source_rgba(1, 1, 1, (0.18 if dark else 0.7) * alpha)
    cr.stroke()
    cr.restore()


# ------------------------------------------------------------------ the GOS mark
R, CX, CY = 132.0, 256.0, 256.0
A1 = math.radians(-35)
SWEEP = math.radians(322.4)
BAR = 110.0


def draw_mark(cr, x, y, size, p_ring, p_dot, alpha=1.0, glow=0.0):
    """The G at (x, y) centre, `size` px; p_ring/p_dot animate it drawing itself."""
    if alpha <= 0:
        return
    cr.save()
    s = size / 512.0
    cr.translate(x - size / 2, y - size / 2)
    cr.scale(s, s)
    grad = cairo.LinearGradient(124, 124, 388, 388)
    for off, c in RING:
        grad.add_color_stop_rgba(off, *hexc(c))

    def ring_path(p):
        arc_len = R * SWEEP
        d = (arc_len + BAR) * p
        cr.new_path()
        if d <= arc_len:
            cr.arc_negative(CX, CY, R, A1, A1 - d / R)
        else:
            cr.arc_negative(CX, CY, R, A1, A1 - SWEEP)
            cr.line_to(388 - (d - arc_len), 262)

    cr.set_line_cap(cairo.LINE_CAP_ROUND)
    cr.set_line_join(cairo.LINE_JOIN_ROUND)
    if p_ring > 0:
        for extra, a in ((60, 0.07), (34, 0.12), (16, 0.2)):   # soft glow
            ring_path(p_ring)
            cr.set_line_width(54 + extra)
            cr.push_group()
            cr.set_source(grad)
            cr.stroke()
            cr.pop_group_to_source()
            cr.paint_with_alpha(a * alpha * (0.6 + glow))
        ring_path(p_ring)
        cr.set_line_width(54)
        cr.push_group()
        cr.set_source(grad)
        cr.stroke()
        cr.pop_group_to_source()
        cr.paint_with_alpha(alpha)
    if p_dot > 0:
        r = 21 * ease_back(p_dot)
        cr.arc(408, 122, max(r, 0), 0, 2 * math.pi)
        cr.set_source_rgba(1, 1, 1, alpha)
        cr.fill()
    cr.restore()


# ------------------------------------------------------------------ scenes
class Film:
    def __init__(self, assets):
        bg = lambda n: load_cover(os.path.join(WALL, n + ".jpg"))
        self.bg = {n: bg(n) for n in ("nebula", "aurora-light", "aurora-dark", "mist", "tide-dark",
                                      "dunes-light", "graphite")}
        self.icons = {n: load_icon(n + ".png", assets) for n in ("cove", "writer", "calc", "impress")}

    def frame(self, cr, t):
        cr.set_source_rgb(0, 0, 0)
        cr.paint()
        self.opening(cr, t)
        self.feature_theme(cr, t, 6.0, 9.6)
        self.feature_custom(cr, t, 9.4, 13.0)
        self.feature_cove(cr, t, 12.8, 16.4)
        self.feature_office(cr, t, 16.2, 19.8)
        self.feature_light(cr, t, 19.6, 23.2)
        self.ending(cr, t)

    # 0 - 6.2 s: the G draws itself, then the name and the promise
    def opening(self, cr, t):
        a = fade(t, 0, 6.2, 1.0, 0.7)
        if a <= 0:
            return
        paint_bg(cr, self.bg["nebula"], 0.85 * a, 1.0 + 0.03 * t / 6)
        cr.set_source_rgba(0, 0, 0, 0.35 * a)
        cr.paint()
        up = ease_in_out(prog(t, 2.6, 1.0))
        size = 300 - 80 * up
        draw_mark(cr, W / 2, H / 2 - 110 * up, size, ease_in_out(prog(t, 0.4, 1.7)), prog(t, 1.95, 0.45),
                  a, glow=0.6 * math.exp(-((t - 2.2) / 0.5) ** 2))
        k = ease_out(prog(t, 3.0, 0.7))
        text(cr, "GOS", W / 2, H / 2 + 120 + 20 * (1 - k), 120, "#FFFFFF", k * a, spacing=14)
        k2 = ease_out(prog(t, 3.7, 0.7))
        text(cr, "Simple. Fast. Yours.", W / 2, H / 2 + 200 + 16 * (1 - k2), 40, "#C9CEF0", k2 * a,
             weight=cairo.FONT_WEIGHT_NORMAL)

    def feature_frame(self, cr, t, start, end, bg, dark, title, sub, zoom_dir=1, title_size=78):
        a = fade(t, start, end, 0.6, 0.6)
        if a <= 0:
            return 0, 0
        local = t - start
        paint_bg(cr, self.bg[bg], a, 1.04 + 0.03 * zoom_dir * local / (end - start), -20 * local)
        # Readability veil on the left.
        g = cairo.LinearGradient(0, 0, W * 0.65, 0)
        veil = (0, 0, 0) if dark else (1, 1, 1)
        g.add_color_stop_rgba(0, *veil, (0.45 if dark else 0.55) * a)
        g.add_color_stop_rgba(1, *veil, 0)
        cr.set_source(g)
        cr.paint()
        k = ease_out(prog(t, start + 0.25, 0.7))
        col, col2 = ("#FFFFFF", "#D5D9F2") if dark else ("#14141A", "#3C3C48")
        text(cr, title, 160 - 40 * (1 - k), H / 2 - 10, title_size, col, k * a, align="left")
        k2 = ease_out(prog(t, start + 0.55, 0.7))
        text(cr, sub, 160 - 40 * (1 - k2), H / 2 + 60, 34, col2, k2 * a, weight=cairo.FONT_WEIGHT_NORMAL, align="left")
        return a, local

    def feature_theme(self, cr, t, s, e):
        a = fade(t, s, e, 0.6, 0.6)
        if a <= 0:
            return
        local = t - s
        # Light, then a wipe to Dark, like switching the appearance.
        paint_bg(cr, self.bg["aurora-light"], a, 1.04 + 0.02 * local)
        w = ease_in_out(prog(t, s + 1.5, 1.0))
        if w > 0:
            cr.save()
            cr.rectangle(0, 0, W * w, H)
            cr.clip()
            paint_bg(cr, self.bg["aurora-dark"], a, 1.04 + 0.02 * local)
            cr.restore()
            cr.set_source_rgba(1, 1, 1, 0.6 * a * (1 - abs(2 * w - 1)))
            cr.rectangle(W * w - 2, 0, 4, H)
            cr.fill()
        dark = w > 0.5
        k = ease_out(prog(t, s + 0.25, 0.7))
        text(cr, "Light and Dark,", W / 2, H / 2 - 30, 82, "#FFFFFF" if dark else "#14141A", k * a)
        text(cr, "beautifully.", W / 2, H / 2 + 60, 82, "#FFFFFF" if dark else "#14141A", k * a)
        k2 = ease_out(prog(t, s + 0.6, 0.7))
        text(cr, "Your whole desktop switches with one click.", W / 2, H / 2 + 140, 34,
             "#D5D9F2" if dark else "#3C3C48", k2 * a, weight=cairo.FONT_WEIGHT_NORMAL)

    def feature_custom(self, cr, t, s, e):
        a, local = self.feature_frame(cr, t, s, e, "mist", False, "Make it yours.",
                                      "Accent colours, wallpapers, Dock, animations and more.")
        if a <= 0:
            return
        cx, cy = W * 0.74, H / 2
        glass(cr, cx - 300, cy - 170, 600, 340, 36, False, a)
        for i, c in enumerate(ACCENTS):
            p = ease_back(prog(t, s + 0.5 + i * 0.12, 0.45))
            col, row = i % 4, i // 4
            x, y = cx - 195 + col * 130, cy - 60 + row * 130
            cr.arc(x, y, max(0, 40 * p), 0, 2 * math.pi)
            cr.set_source_rgba(*hexc(c, a))
            cr.fill()
            if i == int(local * 2.2) % 8 and p >= 1:
                cr.arc(x, y, 50, 0, 2 * math.pi)
                cr.set_line_width(5)
                cr.set_source_rgba(*hexc("#14141A", 0.8 * a))
                cr.stroke()

    def icon_card(self, cr, t, s, icons, a, dark):
        cx, cy = W * 0.74, H / 2
        n = len(icons)
        width = 180 * n + 80
        glass(cr, cx - width / 2, cy - 150, width, 300, 40, dark, a)
        for i, ic in enumerate(icons):
            p = ease_back(prog(t, s + 0.5 + 0.15 * i, 0.5))
            x = cx - width / 2 + 40 + 180 * i + 90
            size = 150 * p
            if ic is not None and size > 1:
                cr.save()
                cr.translate(x - size / 2, cy - size / 2)
                cr.scale(size / ic.get_width(), size / ic.get_height())
                cr.set_source_surface(ic, 0, 0)
                cr.get_source().set_filter(cairo.FILTER_BEST)
                cr.paint_with_alpha(a)
                cr.restore()

    def feature_cove(self, cr, t, s, e):
        a, _ = self.feature_frame(cr, t, s, e, "tide-dark", True, "Browse with Cove.",
                                  "The fast, private web browser - built in.")
        if a > 0:
            if self.icons["cove"] is not None:
                self.icon_card(cr, t, s, [self.icons["cove"]], a, True)
            else:
                draw_mark(cr, W * 0.74, H / 2, 260, 1, 1, a)

    def feature_office(self, cr, t, s, e):
        a, _ = self.feature_frame(cr, t, s, e, "dunes-light", False, "Office, ready to go.",
                                  "LibreOffice opens Word, Excel and PowerPoint files.")
        icons = [self.icons[n] for n in ("writer", "calc", "impress") if self.icons[n] is not None]
        if a > 0 and icons:
            self.icon_card(cr, t, s, icons, a, False)

    def feature_light(self, cr, t, s, e):
        a, local = self.feature_frame(cr, t, s, e, "graphite", True, "Light enough for every PC.",
                                      "Smooth on new machines. Snappy on old ones.", title_size=64)
        if a <= 0:
            return
        pills = ["Low-end mode", "Lightweight XFCE core", "Runs from a USB stick", "Installs in minutes"]
        for i, label in enumerate(pills):
            p = ease_out(prog(t, s + 0.6 + 0.18 * i, 0.5))
            x, y = W * 0.66 + 40 * (1 - p), H / 2 - 150 + i * 88
            glass(cr, x, y, 470, 66, 33, True, a * p)
            cr.arc(x + 36, y + 33, 9, 0, 2 * math.pi)
            cr.set_source_rgba(*hexc(RING[i % 3][1], a * p))
            cr.fill()
            text(cr, label, x + 64, y + 44, 30, "#FFFFFF", a * p, weight=cairo.FONT_WEIGHT_NORMAL, align="left")

    # 23 - 27 s: the logo and a welcome
    def ending(self, cr, t):
        a = min(prog(t, 23.0, 0.8), 1 - prog(t, 26.0, 1.0))
        if a <= 0:
            return
        paint_bg(cr, self.bg["aurora-dark"], a, 1.08 - 0.03 * prog(t, 23, 4))
        cr.set_source_rgba(0, 0, 0, 0.30 * a)
        cr.paint()
        draw_mark(cr, W / 2, H / 2 - 90, 230, 1, 1, a, glow=0.3)
        k = ease_out(prog(t, 23.5, 0.8))
        text(cr, "Welcome to GOS", W / 2, H / 2 + 110 + 14 * (1 - k), 76, "#FFFFFF", k * a)
        k2 = ease_out(prog(t, 24.0, 0.8))
        text(cr, "Version 1.0", W / 2, H / 2 + 175, 32, "#C9CEF0", k2 * a, weight=cairo.FONT_WEIGHT_NORMAL)


# ------------------------------------------------------------------ soundtrack
def soundtrack(path, rate=48000):
    n = int(DURATION * rate)
    t = np.arange(n) / rate
    out = np.zeros(n)

    def env(start, attack, hold, release):
        e = np.clip((t - start) / attack, 0, 1)
        e *= np.clip(1 - (t - start - attack - hold) / release, 0, 1)
        return e * (t >= start)

    # Warm pad: a slowly breathing Dmaj9 voicing, then Bm11, then back home.
    chords = [(0.0, 9.5, [146.83, 220.0, 277.18, 329.63, 369.99]),
              (9.0, 7.5, [123.47, 185.0, 246.94, 293.66, 329.63]),
              (16.0, 11.0, [146.83, 220.0, 277.18, 329.63, 440.0])]
    for start, length, freqs in chords:
        e = env(start, 2.0, length - 4.0, 2.5)
        for i, f in enumerate(freqs):
            vib = 1 + 0.002 * np.sin(2 * np.pi * (0.2 + 0.05 * i) * t)
            out += e * 0.06 * (np.sin(2 * np.pi * f * vib * t) + 0.3 * np.sin(4 * np.pi * f * vib * t))
    # Chimes when the logo completes and at the welcome.
    for start, base in ((2.15, 880.0), (23.4, 659.25), (23.65, 987.77)):
        dt = np.clip(t - start, 0, None)
        e = np.exp(-dt * 2.2) * (t >= start)
        out += e * 0.16 * (np.sin(2 * np.pi * base * t) + 0.4 * np.sin(2 * np.pi * base * 2.01 * t))
    out *= np.clip(1 - (t - (DURATION - 2.0)) / 2.0, 0, 1)   # fade out
    out /= max(1e-6, np.abs(out).max()) / 0.7
    stereo = np.stack([out, np.roll(out, int(0.012 * rate))], axis=1)  # a little width
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes((stereo * 32767).astype("<i2").tobytes())


def main():
    args = sys.argv[1:]
    if not args:
        print(__doc__)
        return 2
    out = args[0]
    assets = args[args.index("--assets") + 1] if "--assets" in args else None
    if "--stills" in args:  # preview: OUTPUT is a folder, render a few moments as PNG
        film = Film(assets)
        surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
        cr = cairo.Context(surf)
        os.makedirs(out, exist_ok=True)
        for t in [float(x) for x in args[args.index("--stills") + 1].split(",")]:
            film.frame(cr, t)
            surf.write_to_png(os.path.join(out, "t%05.1f.png" % t))
        return 0
    wav = out + ".wav"
    soundtrack(wav)
    film = Film(assets)
    ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "bgra",
                           "-s", "%dx%d" % (W, H), "-r", str(FPS), "-i", "-", "-i", wav,
                           "-c:v", "libx264", "-preset", "slow", "-crf", "19", "-pix_fmt", "yuv420p",
                           "-c:a", "aac", "-b:a", "160k", "-shortest", "-movflags", "+faststart", out],
                          stdin=subprocess.PIPE)
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    cr = cairo.Context(surf)
    frames = int(DURATION * FPS)
    for i in range(frames):
        film.frame(cr, i / FPS)
        surf.flush()
        ff.stdin.write(bytes(surf.get_data()))
        if i % 90 == 0:
            print("frame %d/%d" % (i, frames), flush=True)
    ff.stdin.close()
    rc = ff.wait()
    os.remove(wav)
    print("wrote", out if rc == 0 else "FAILED")
    return rc


if __name__ == "__main__":
    sys.exit(main())
