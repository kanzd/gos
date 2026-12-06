/*
 * GOS kernel - image decoding (PNG, JPEG, BMP, GIF) via stb_image (public domain).
 */
#include "kernel.h"

#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_SIMD
#define STBI_NO_THREAD_LOCALS
#define STBI_ASSERT(x) ((void)0)
#define STBI_MALLOC(sz) malloc(sz)
#define STBI_REALLOC(p, sz) realloc(p, sz)
#define STBI_FREE(p) free(p)
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "../third_party/stb_image.h"
#pragma clang diagnostic pop

GosImage *image_create(int w, int h) {
    if (w <= 0 || h <= 0 || w > 16384 || h > 16384) return 0;
    GosImage *img = malloc(sizeof(GosImage));
    if (!img) return 0;
    img->pixels = calloc((size_t)w * h, 4);
    if (!img->pixels) { free(img); return 0; }
    img->w = w; img->h = h;
    return img;
}

GosImage *image_decode(const void *data, size_t len) {
    int w, h, n;
    uint8_t *px = stbi_load_from_memory(data, (int)len, &w, &h, &n, 4);
    if (!px) return 0;
    GosImage *img = malloc(sizeof(GosImage));
    if (!img) { stbi_image_free(px); return 0; }
    img->w = w; img->h = h; img->pixels = (uint32_t *)px;
    /* RGBA bytes -> 0xAARRGGBB */
    for (int i = 0; i < w * h; i++) {
        uint32_t c = img->pixels[i];
        img->pixels[i] = (c & 0xFF00FF00) | ((c & 0xFF) << 16) | ((c >> 16) & 0xFF);
    }
    return img;
}

GosImage *image_load(const char *path) {
    size_t sz;
    void *d = fs_read(path, &sz);
    if (!d) return 0;
    GosImage *img = image_decode(d, sz);
    free(d);
    return img;
}

void image_free(GosImage *img) {
    if (!img) return;
    free(img->pixels);
    free(img);
}
