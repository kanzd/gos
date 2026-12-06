/*
 * GOS kernel - 2D graphics library.
 * All shapes are anti-aliased using signed distance functions.
 */
#include "kernel.h"

Rect rect_intersect(Rect a, Rect b) {
    int x0 = imax(a.x, b.x), y0 = imax(a.y, b.y);
    int x1 = imin(a.x + a.w, b.x + b.w), y1 = imin(a.y + a.h, b.y + b.h);
    Rect r = {x0, y0, x1 - x0, y1 - y0};
    if (r.w < 0) r.w = 0;
    if (r.h < 0) r.h = 0;
    return r;
}
Rect rect_union(Rect a, Rect b) {
    if (rect_empty(a)) return b;
    if (rect_empty(b)) return a;
    int x0 = imin(a.x, b.x), y0 = imin(a.y, b.y);
    int x1 = imax(a.x + a.w, b.x + b.w), y1 = imax(a.y + a.h, b.y + b.h);
    Rect r = {x0, y0, x1 - x0, y1 - y0};
    return r;
}

Surface *surface_create(int w, int h) {
    Surface *s = calloc(1, sizeof(Surface));
    if (!s) return 0;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    s->px = malloc((size_t)w * h * 4);
    if (!s->px) { free(s); return 0; }
    s->w = w; s->h = h; s->stride = w;
    surface_reset_clip(s);
    return s;
}
void surface_free(Surface *s) { if (s) { free(s->px); free(s); } }
void surface_reset_clip(Surface *s) { s->cx0 = 0; s->cy0 = 0; s->cx1 = s->w; s->cy1 = s->h; s->ox = 0; s->oy = 0; }
void surface_set_clip(Surface *s, int x, int y, int w, int h) {
    x += s->ox; y += s->oy;
    s->cx0 = imax(0, x); s->cy0 = imax(0, y);
    s->cx1 = imin(s->w, x + w); s->cy1 = imin(s->h, y + h);
    if (s->cx1 < s->cx0) s->cx1 = s->cx0;
    if (s->cy1 < s->cy0) s->cy1 = s->cy0;
}

/* ------------------------------------------------------------ colors */
static inline uint32_t mix(uint32_t d, uint32_t s, uint32_t a) {
    a += a >> 7; /* 0..256 */
    uint32_t rb = (((s & 0xFF00FF) * a + (d & 0xFF00FF) * (256 - a)) >> 8) & 0xFF00FF;
    uint32_t g = (((s & 0x00FF00) * a + (d & 0x00FF00) * (256 - a)) >> 8) & 0x00FF00;
    return 0xFF000000 | rb | g;
}
gos_color color_blend(gos_color d, gos_color s) { return mix(d, s, s >> 24); }
gos_color color_mix(gos_color a, gos_color b, int t) { return mix(a, b, (uint32_t)iclamp(t, 0, 255)); }
gos_color color_alpha(gos_color c, int a) { return (c & 0xFFFFFF) | ((uint32_t)iclamp(a, 0, 255) << 24); }
gos_color color_lighten(gos_color c, int amt) {
    if (amt >= 0) return (c & 0xFF000000) | (mix(c, 0xFFFFFFFF, amt) & 0xFFFFFF);
    return (c & 0xFF000000) | (mix(c, 0xFF000000, -amt) & 0xFFFFFF);
}

static inline void put(Surface *s, int x, int y, gos_color c, int cov) {
    /* x,y absolute; cov 0..255 */
    if (x < s->cx0 || y < s->cy0 || x >= s->cx1 || y >= s->cy1) return;
    uint32_t a = ((c >> 24) * (uint32_t)cov + 127) / 255;
    if (!a) return;
    uint32_t *p = &s->px[y * s->stride + x];
    *p = a >= 255 ? (c | 0xFF000000) : mix(*p, c, a);
}

void gfx_blend_px(Surface *s, int x, int y, gos_color c, int alpha) { put(s, x + s->ox, y + s->oy, c, alpha); }

void gfx_fill(Surface *s, int x, int y, int w, int h, gos_color c) {
    x += s->ox; y += s->oy;
    int x0 = imax(x, s->cx0), y0 = imax(y, s->cy0);
    int x1 = imin(x + w, s->cx1), y1 = imin(y + h, s->cy1);
    if (x0 >= x1 || y0 >= y1) return;
    uint32_t a = c >> 24;
    if (!a) return;
    for (int yy = y0; yy < y1; yy++) {
        uint32_t *p = &s->px[yy * s->stride + x0];
        int n = x1 - x0;
        if (a == 255) { while (n--) *p++ = c; }
        else { while (n--) { *p = mix(*p, c, a); p++; } }
    }
}

static inline int cov_from_sd(float sd) {
    /* sd = signed distance (negative inside); 1px AA band */
    float v = 0.5f - sd;
    if (v <= 0) return 0;
    if (v >= 1) return 255;
    return (int)(v * 255.0f + 0.5f);
}

static inline float rr_sdf(float px, float py, float cx, float cy, float hw, float hh, float r) {
    float qx = fabs(px - cx) - (hw - r), qy = fabs(py - cy) - (hh - r);
    float mx = qx > 0 ? qx : 0, my = qy > 0 ? qy : 0;
    float out = (float)sqrt(mx * mx + my * my);
    float in = qx > qy ? qx : qy; if (in > 0) in = 0;
    return out + in - r;
}

void gfx_fill_round(Surface *s, int x, int y, int w, int h, int r, gos_color c) {
    if (w <= 0 || h <= 0) return;
    if (r <= 0) { gfx_fill(s, x, y, w, h, c); return; }
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    /* middle band */
    gfx_fill(s, x, y + r, w, h - 2 * r, c);
    /* top & bottom bands: straight center part + AA corners */
    gfx_fill(s, x + r, y, w - 2 * r, r, c);
    gfx_fill(s, x + r, y + h - r, w - 2 * r, r, c);
    int ax = x + s->ox, ay = y + s->oy;
    float cx = ax + w / 2.0f, cy = ay + h / 2.0f;
    for (int j = 0; j < r; j++) {
        for (int i = 0; i < r; i++) {
            float px = ax + i + 0.5f, py = ay + j + 0.5f;
            int cov = cov_from_sd(rr_sdf(px, py, cx, cy, w / 2.0f, h / 2.0f, (float)r));
            if (!cov) continue;
            put(s, ax + i, ay + j, c, cov);
            put(s, ax + w - 1 - i, ay + j, c, cov);
            put(s, ax + i, ay + h - 1 - j, c, cov);
            put(s, ax + w - 1 - i, ay + h - 1 - j, c, cov);
        }
    }
}

void gfx_stroke_round(Surface *s, int x, int y, int w, int h, int r, gos_color c) {
    if (w <= 1 || h <= 1) return;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    /* straight edges */
    gfx_fill(s, x + r, y, w - 2 * r, 1, c);
    gfx_fill(s, x + r, y + h - 1, w - 2 * r, 1, c);
    gfx_fill(s, x, y + r, 1, h - 2 * r, c);
    gfx_fill(s, x + w - 1, y + r, 1, h - 2 * r, c);
    if (r <= 0) return;
    int ax = x + s->ox, ay = y + s->oy;
    float cx = ax + w / 2.0f, cy = ay + h / 2.0f;
    for (int j = 0; j < r; j++)
        for (int i = 0; i < r; i++) {
            float sd = rr_sdf(ax + i + 0.5f, ay + j + 0.5f, cx, cy, w / 2.0f, h / 2.0f, (float)r);
            int cov = cov_from_sd(sd) - cov_from_sd(sd + 1.0f);
            if (cov <= 0) continue;
            put(s, ax + i, ay + j, c, cov);
            put(s, ax + w - 1 - i, ay + j, c, cov);
            put(s, ax + i, ay + h - 1 - j, c, cov);
            put(s, ax + w - 1 - i, ay + h - 1 - j, c, cov);
        }
}

void gfx_line(Surface *s, float x0, float y0, float x1, float y1, float thick, gos_color c) {
    x0 += s->ox; x1 += s->ox; y0 += s->oy; y1 += s->oy;
    float hr = thick / 2.0f;
    int bx0 = (int)floor((x0 < x1 ? x0 : x1) - hr - 1), bx1 = (int)ceil((x0 > x1 ? x0 : x1) + hr + 1);
    int by0 = (int)floor((y0 < y1 ? y0 : y1) - hr - 1), by1 = (int)ceil((y0 > y1 ? y0 : y1) + hr + 1);
    bx0 = imax(bx0, s->cx0); by0 = imax(by0, s->cy0); bx1 = imin(bx1, s->cx1); by1 = imin(by1, s->cy1);
    float dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
    for (int y = by0; y < by1; y++)
        for (int x = bx0; x < bx1; x++) {
            float px = x + 0.5f - x0, py = y + 0.5f - y0;
            float t = len2 > 0 ? (px * dx + py * dy) / len2 : 0;
            if (t < 0) t = 0; else if (t > 1) t = 1;
            float ex = px - t * dx, ey = py - t * dy;
            float d = (float)sqrt(ex * ex + ey * ey) - hr;
            int cov = cov_from_sd(d);
            if (cov) put(s, x, y, c, cov);
        }
}

void gfx_circle(Surface *s, float cx, float cy, float r, gos_color c) {
    cx += s->ox; cy += s->oy;
    int x0 = imax((int)(cx - r - 1), s->cx0), x1 = imin((int)(cx + r + 2), s->cx1);
    int y0 = imax((int)(cy - r - 1), s->cy0), y1 = imin((int)(cy + r + 2), s->cy1);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            int cov = cov_from_sd((float)sqrt(dx * dx + dy * dy) - r);
            if (cov) put(s, x, y, c, cov);
        }
}

void gfx_ring(Surface *s, float cx, float cy, float r, float thick, gos_color c) {
    cx += s->ox; cy += s->oy;
    float ro = r + thick / 2 + 1;
    int x0 = imax((int)(cx - ro), s->cx0), x1 = imin((int)(cx + ro + 1), s->cx1);
    int y0 = imax((int)(cy - ro), s->cy0), y1 = imin((int)(cy + ro + 1), s->cy1);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float d = fabs((float)sqrt(dx * dx + dy * dy) - r) - thick / 2;
            int cov = cov_from_sd(d);
            if (cov) put(s, x, y, c, cov);
        }
}

static float atan2f_(float y, float x) {
    float ax = fabs(x), ay = fabs(y);
    float mn = ax < ay ? ax : ay, mx = ax > ay ? ax : ay;
    if (mx == 0) return 0;
    float a = mn / mx, s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = 1.57079637f - r;
    if (x < 0) r = 3.14159274f - r;
    if (y < 0) r = -r;
    return r;
}

void gfx_arc(Surface *s, float cx, float cy, float r, float thick, float a0, float a1, gos_color c) {
    /* angles in degrees, 0 = right, counter-clockwise positive (screen y down -> we flip) */
    cx += s->ox; cy += s->oy;
    float ro = r + thick / 2 + 1;
    int x0 = imax((int)(cx - ro), s->cx0), x1 = imin((int)(cx + ro + 1), s->cx1);
    int y0 = imax((int)(cy - ro), s->cy0), y1 = imin((int)(cy + ro + 1), s->cy1);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float ang = atan2f_(-dy, dx) * 57.2957795f;
            if (ang < 0) ang += 360;
            float A0 = a0, A1 = a1;
            int inside;
            while (A0 < 0) { A0 += 360; A1 += 360; }
            if (A1 - A0 >= 360) inside = 1;
            else {
                float t = ang; if (t < A0) t += 360;
                inside = t <= A1;
            }
            if (!inside) continue;
            float d = fabs((float)sqrt(dx * dx + dy * dy) - r) - thick / 2;
            int cov = cov_from_sd(d);
            if (cov) put(s, x, y, c, cov);
        }
}

static inline float fmin3(float a, float b, float c) { float m = a < b ? a : b; return m < c ? m : c; }
static inline float fmax3(float a, float b, float c) { float m = a > b ? a : b; return m > c ? m : c; }

void gfx_tri(Surface *s,float x0, float y0, float x1, float y1, float x2, float y2, gos_color c) {
    x0 += s->ox; x1 += s->ox; x2 += s->ox; y0 += s->oy; y1 += s->oy; y2 += s->oy;
    float area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    if (area == 0) return;
    if (area < 0) { float t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t; }
    float ex[3] = {x1 - x0, x2 - x1, x0 - x2}, ey[3] = {y1 - y0, y2 - y1, y0 - y2};
    float vx[3] = {x0, x1, x2}, vy[3] = {y0, y1, y2};
    float ln[3];
    for (int i = 0; i < 3; i++) ln[i] = (float)sqrt(ex[i] * ex[i] + ey[i] * ey[i]);
    int bx0 = (int)floor(fmin3(x0, x1, x2)) - 1;
    int bx1 = (int)ceil(fmax3(x0, x1, x2)) + 1;
    int by0 = (int)floor(fmin3(y0, y1, y2)) - 1;
    int by1 = (int)ceil(fmax3(y0, y1, y2)) + 1;
    bx0 = imax(bx0, s->cx0); by0 = imax(by0, s->cy0); bx1 = imin(bx1, s->cx1); by1 = imin(by1, s->cy1);
    for (int y = by0; y < by1; y++)
        for (int x = bx0; x < bx1; x++) {
            float px = x + 0.5f, py = y + 0.5f, dmin = 1e9f;
            for (int i = 0; i < 3; i++) {
                /* distance to edge, positive inside */
                float d = ((px - vx[i]) * ey[i] - (py - vy[i]) * ex[i]) / ln[i];
                d = -d;
                if (d < dmin) dmin = d;
            }
            int cov = cov_from_sd(-dmin);
            if (cov) put(s, x, y, c, cov);
        }
}

void gfx_alpha_mask(Surface *s, int x, int y, int w, int h, const uint8_t *mask, int stride, gos_color c) {
    x += s->ox; y += s->oy;
    int x0 = imax(x, s->cx0), y0 = imax(y, s->cy0), x1 = imin(x + w, s->cx1), y1 = imin(y + h, s->cy1);
    uint32_t ca = c >> 24;
    for (int yy = y0; yy < y1; yy++) {
        const uint8_t *m = mask + (yy - y) * stride + (x0 - x);
        uint32_t *p = &s->px[yy * s->stride + x0];
        for (int xx = x0; xx < x1; xx++, m++, p++) {
            uint32_t a = *m;
            if (!a) continue;
            a = (a * ca + 127) / 255;
            *p = a >= 255 ? (c | 0xFF000000) : mix(*p, c, a);
        }
    }
}

void gfx_blit(Surface *s, int x, int y, int w, int h, const uint32_t *px, int stride) {
    x += s->ox; y += s->oy;
    int x0 = imax(x, s->cx0), y0 = imax(y, s->cy0), x1 = imin(x + w, s->cx1), y1 = imin(y + h, s->cy1);
    if (x0 >= x1) return;
    for (int yy = y0; yy < y1; yy++)
        memcpy(&s->px[yy * s->stride + x0], &px[(yy - y) * stride + (x0 - x)], (size_t)(x1 - x0) * 4);
}

void gfx_image(Surface *s, const GosImage *img, int x, int y, int w, int h) {
    if (!img || !img->pixels || w <= 0 || h <= 0) return;
    int ax = x + s->ox, ay = y + s->oy;
    int x0 = imax(ax, s->cx0), y0 = imax(ay, s->cy0), x1 = imin(ax + w, s->cx1), y1 = imin(ay + h, s->cy1);
    if (x0 >= x1 || y0 >= y1) return;
    int same = (w == img->w && h == img->h);
    /* fixed point 16.16 scale factors */
    int64_t sx = ((int64_t)img->w << 16) / w, sy = ((int64_t)img->h << 16) / h;
    for (int yy = y0; yy < y1; yy++) {
        uint32_t *p = &s->px[yy * s->stride + x0];
        if (same) {
            const uint32_t *src = &img->pixels[(yy - ay) * img->w + (x0 - ax)];
            for (int xx = x0; xx < x1; xx++, p++, src++) {
                uint32_t c = *src, a = c >> 24;
                if (a == 255) *p = c; else if (a) *p = mix(*p, c, a);
            }
            continue;
        }
        int64_t fy = (yy - ay) * sy + (sy >> 1) - 32768;
        if (fy < 0) fy = 0;
        int iy = (int)(fy >> 16), ty = (int)((fy >> 8) & 0xFF);
        int iy2 = imin(iy + 1, img->h - 1);
        if (iy >= img->h) iy = img->h - 1;
        const uint32_t *r0 = &img->pixels[iy * img->w], *r1 = &img->pixels[iy2 * img->w];
        for (int xx = x0; xx < x1; xx++, p++) {
            int64_t fx = (xx - ax) * sx + (sx >> 1) - 32768;
            if (fx < 0) fx = 0;
            int ix = (int)(fx >> 16), tx = (int)((fx >> 8) & 0xFF);
            if (ix >= img->w) ix = img->w - 1;
            int ix2 = imin(ix + 1, img->w - 1);
            uint32_t c;
            if (sx > 0x20000 || sy > 0x20000) c = r0[ix]; /* strong downscale: nearest is fine */
            else {
                /* bilinear per channel (including alpha) */
                uint32_t a = r0[ix], b = r0[ix2], cc = r1[ix], d = r1[ix2];
                uint32_t out = 0;
                for (int sh = 0; sh < 32; sh += 8) {
                    int ca = (a >> sh) & 255, cb = (b >> sh) & 255, c2 = (cc >> sh) & 255, cd = (d >> sh) & 255;
                    int top = ca + (((cb - ca) * tx) >> 8), bot = c2 + (((cd - c2) * tx) >> 8);
                    out |= (uint32_t)((top + (((bot - top) * ty) >> 8)) & 255) << sh;
                }
                c = out;
            }
            uint32_t al = c >> 24;
            if (al == 255) *p = c; else if (al) *p = mix(*p, c, al);
        }
    }
}
