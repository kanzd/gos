/*
 * GOS kernel - TrueType text rendering with a glyph cache.
 * Rasterization by stb_truetype (public domain, third_party/).
 */
#include "kernel.h"

#define STBTT_malloc(x, u) ((void)(u), malloc(x))
#define STBTT_free(x, u)   ((void)(u), free(x))
#define STBTT_assert(x)    ((void)0)
#define STBTT_strlen(x)    strlen(x)
#define STBTT_memcpy       memcpy
#define STBTT_memset       memset
#define STBTT_ifloor(x)    ((int)floor(x))
#define STBTT_iceil(x)     ((int)ceil(x))
#define STBTT_sqrt(x)      sqrt(x)
#define STBTT_pow(x, y)    pow(x, y)
#define STBTT_fmod(x, y)   fmod(x, y)
#define STBTT_cos(x)       cos(x)
#define STBTT_acos(x)      acos(x)
#define STBTT_fabs(x)      fabs(x)
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../third_party/stb_truetype.h"

enum { F_SANS, F_SANS_B, F_SANS_I, F_SANS_BI, F_MONO, F_SERIF, F_SERIF_B, F_COUNT };
static const char *font_files[F_COUNT] = {
    "/Fonts/NotoSans-Regular.ttf", "/Fonts/NotoSans-Bold.ttf", "/Fonts/NotoSans-Italic.ttf",
    "/Fonts/NotoSans-BoldItalic.ttf", "/Fonts/NotoSansMono-Regular.ttf",
    "/Fonts/NotoSerif-Regular.ttf", "/Fonts/NotoSerif-Bold.ttf",
};

typedef struct { stbtt_fontinfo info; int ok; int ascent, descent, gap; float em_scale; } Font;
static Font fonts[F_COUNT];

typedef struct {
    uint64_t key;
    int16_t w, h, xoff, yoff;
    int32_t adv;        /* advance in 1/64 px */
    uint8_t *bmp;
} Glyph;

#define CACHE_SIZE 8192
static Glyph *cache;
static int cache_used;
static uint8_t gamma_lut[256];

int font_init(void) {
    int any = 0;
    for (int i = 0; i < F_COUNT; i++) {
        size_t sz;
        uint8_t *data = fs_read(font_files[i], &sz);
        if (!data) continue;
        if (!stbtt_InitFont(&fonts[i].info, data, stbtt_GetFontOffsetForIndex(data, 0))) { free(data); continue; }
        fonts[i].ok = 1; any = 1;
        stbtt_GetFontVMetrics(&fonts[i].info, &fonts[i].ascent, &fonts[i].descent, &fonts[i].gap);
        fonts[i].em_scale = stbtt_ScaleForMappingEmToPixels(&fonts[i].info, 1.0f);
    }
    if (!any) return 0;
    for (int i = 0; i < F_COUNT; i++) if (!fonts[i].ok) fonts[i] = fonts[fonts[F_SANS].ok ? F_SANS : 0];
    cache = calloc(CACHE_SIZE, sizeof(Glyph));
    for (int i = 0; i < 256; i++) gamma_lut[i] = (uint8_t)(255.0 * pow(i / 255.0, 0.80) + 0.5);
    return 1;
}

static int pick(int font, int *fake_bold) {
    int fam = font & 3, bold = font & GOS_FONT_BOLD, ital = font & GOS_FONT_ITALIC;
    *fake_bold = 0;
    if (fam == GOS_FONT_MONO) { *fake_bold = bold != 0; return F_MONO; }
    if (fam == GOS_FONT_SERIF) return bold ? F_SERIF_B : F_SERIF;
    if (bold && ital) return F_SANS_BI;
    if (bold) return F_SANS_B;
    if (ital) return F_SANS_I;
    return F_SANS;
}

static Glyph *glyph(int fi, int size, uint32_t cp) {
    if (size < 4) size = 4;
    if (size > 255) size = 255;
    uint64_t key = ((uint64_t)fi << 40) | ((uint64_t)size << 24) | cp | (1ULL << 63);
    uint32_t h = (uint32_t)((key * 0x9E3779B97F4A7C15ULL) >> 51) & (CACHE_SIZE - 1);
    for (;;) {
        Glyph *g = &cache[h];
        if (g->key == key) return g;
        if (!g->key) break;
        h = (h + 1) & (CACHE_SIZE - 1);
    }
    if (cache_used > CACHE_SIZE * 3 / 4) {
        for (int i = 0; i < CACHE_SIZE; i++) { free(cache[i].bmp); cache[i].bmp = 0; cache[i].key = 0; }
        cache_used = 0;
        return glyph(fi, size, cp);
    }
    Font *f = &fonts[fi];
    Glyph *g = &cache[h];
    float sc = f->em_scale * size;
    int gi = stbtt_FindGlyphIndex(&f->info, (int)cp);
    if (!gi && cp != ' ' && fi != F_SANS) {
        /* fall back to the sans font for missing glyphs */
        Font *fb = &fonts[F_SANS];
        int g2 = stbtt_FindGlyphIndex(&fb->info, (int)cp);
        if (g2) { f = fb; gi = g2; sc = fb->em_scale * size; }
    }
    int adv, lsb;
    stbtt_GetGlyphHMetrics(&f->info, gi, &adv, &lsb);
    g->adv = (int32_t)(adv * sc * 64.0f + 0.5f);
    int x0, y0, x1, y1;
    stbtt_GetGlyphBitmapBox(&f->info, gi, sc, sc, &x0, &y0, &x1, &y1);
    g->w = (int16_t)(x1 - x0); g->h = (int16_t)(y1 - y0); g->xoff = (int16_t)x0; g->yoff = (int16_t)y0;
    g->bmp = 0;
    if (g->w > 0 && g->h > 0 && g->w < 1024 && g->h < 1024) {
        g->bmp = malloc((size_t)g->w * g->h);
        if (g->bmp) {
            stbtt_MakeGlyphBitmap(&f->info, g->bmp, g->w, g->h, g->w, sc, sc, gi);
            for (int i = 0; i < g->w * g->h; i++) g->bmp[i] = gamma_lut[g->bmp[i]];
        }
    }
    g->key = key;
    cache_used++;
    return g;
}

int font_ascent(int size, int font) {
    int fb; int fi = pick(font, &fb);
    return (int)(fonts[fi].ascent * fonts[fi].em_scale * size + 0.5f);
}

int font_line_height(int size, int font) {
    int fb; int fi = pick(font, &fb);
    Font *f = &fonts[fi];
    return (int)((f->ascent - f->descent + f->gap) * f->em_scale * size + 0.99f);
}

int font_draw(Surface *s, int x, int y, const char *str, int n, int size, int font, gos_color c) {
    if (!cache) return 0;
    int fb; int fi = pick(font, &fb);
    int base = y + font_ascent(size, font);
    int32_t pen = x * 64;
    if (n < 0) n = (int)strlen(str);
    int i = 0;
    while (i < n) {
        uint32_t cp; int l = utf8_decode(str + i, &cp); i += l;
        if (cp == '\t') { pen += glyph(fi, size, ' ')->adv * 4; continue; }
        if (cp < 32) continue;
        Glyph *g = glyph(fi, size, cp);
        int gx = (pen + 32) >> 6;
        if (g->bmp) {
            gfx_alpha_mask(s, gx + g->xoff, base + g->yoff, g->w, g->h, g->bmp, g->w, c);
            if (fb) gfx_alpha_mask(s, gx + g->xoff + 1, base + g->yoff, g->w, g->h, g->bmp, g->w, c);
        }
        pen += g->adv;
    }
    return ((pen + 32) >> 6) - x;
}

int font_width(const char *str, int n, int size, int font) {
    if (!cache) return 0;
    int fb; int fi = pick(font, &fb);
    int32_t pen = 0;
    if (n < 0) n = (int)strlen(str);
    int i = 0;
    while (i < n) {
        uint32_t cp; int l = utf8_decode(str + i, &cp); i += l;
        if (cp == '\t') { pen += glyph(fi, size, ' ')->adv * 4; continue; }
        if (cp < 32) continue;
        pen += glyph(fi, size, cp)->adv;
    }
    return (pen + 32) >> 6;
}

int font_char_width(uint32_t cp, int size, int font) {
    int fb; int fi = pick(font, &fb);
    if (cp == '\t') return (glyph(fi, size, ' ')->adv * 4 + 32) >> 6;
    return (glyph(fi, size, cp)->adv + 32) >> 6;
}

int font_index_at(const char *str, int n, int size, int font, int px) {
    int fb; int fi = pick(font, &fb);
    int32_t pen = 0;
    if (n < 0) n = (int)strlen(str);
    int i = 0;
    while (i < n) {
        uint32_t cp; int l = utf8_decode(str + i, &cp);
        int32_t a = cp == '\t' ? glyph(fi, size, ' ')->adv * 4 : (cp < 32 ? 0 : glyph(fi, size, cp)->adv);
        if (((pen + a / 2) >> 6) >= px) return i;
        pen += a; i += l;
    }
    return n;
}
