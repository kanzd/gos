/*
 * GOS kernel - vector icon set.
 * Icons are designed on a 24x24 grid and drawn with anti-aliased strokes,
 * so they stay crisp at every size.
 */
#include "kernel.h"

static Surface *S; static float OX, OY, U, T; static gos_color C;

#define P(v) ((v) * U)
static void L(float x0, float y0, float x1, float y1) { gfx_line(S, OX + P(x0), OY + P(y0), OX + P(x1), OY + P(y1), T, C); }
static void RING(float cx, float cy, float r) { gfx_ring(S, OX + P(cx), OY + P(cy), P(r), T, C); }
static void DOT(float cx, float cy, float r) { gfx_circle(S, OX + P(cx), OY + P(cy), P(r), C); }
static void ARC(float cx, float cy, float r, float a0, float a1) { gfx_arc(S, OX + P(cx), OY + P(cy), P(r), T, a0, a1, C); }
static void TRI(float x0, float y0, float x1, float y1, float x2, float y2) {
    gfx_tri(S, OX + P(x0), OY + P(y0), OX + P(x1), OY + P(y1), OX + P(x2), OY + P(y2), C);
}
static void BOX(float x, float y, float w, float h, float r) {
    /* stroked rounded rectangle made of lines and arcs */
    if (r <= 0) { L(x, y, x + w, y); L(x + w, y, x + w, y + h); L(x + w, y + h, x, y + h); L(x, y + h, x, y); return; }
    L(x + r, y, x + w - r, y); L(x + r, y + h, x + w - r, y + h);
    L(x, y + r, x, y + h - r); L(x + w, y + r, x + w, y + h - r);
    ARC(x + r, y + r, r, 90, 180); ARC(x + w - r, y + r, r, 0, 90);
    ARC(x + r, y + h - r, r, 180, 270); ARC(x + w - r, y + h - r, r, 270, 360);
}
static void FILLBOX(float x, float y, float w, float h, float r) {
    gfx_fill_round(S, (int)(OX + P(x) + 0.5f), (int)(OY + P(y) + 0.5f), (int)(P(w) + 0.5f), (int)(P(h) + 0.5f), (int)P(r), C);
}
static void TEXT(const char *t, int font) {
    int sz = (int)(P(17));
    int tw = font_width(t, -1, sz, font), lh = font_line_height(sz, font);
    font_draw(S, (int)(OX + P(12) - tw / 2.0f), (int)(OY + P(12) - lh / 2.0f), t, -1, sz, font, C);
}

void icon_draw(Surface *s, int icon, int x, int y, int size, gos_color c) {
    S = s; OX = (float)(x + s->ox); OY = (float)(y + s->oy); U = size / 24.0f; C = c;
    T = U * 1.9f; if (T < 1.2f) T = 1.2f;
    /* coordinates passed to gfx_* are absolute: compensate the surface origin */
    OX -= s->ox; OY -= s->oy;
    switch (icon) {
    case GOS_ICON_APPS:
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) DOT(5 + i * 7, 5 + j * 7, 2);
        break;
    case GOS_ICON_FOLDER: case GOS_ICON_OPEN:
        L(3, 7, 3, 18); ARC(5, 18, 2, 180, 270); L(5, 20, 19, 20); ARC(19, 18, 2, 270, 360); L(21, 18, 21, 10);
        ARC(19, 10, 2, 0, 90); L(19, 8, 12, 8); L(12, 8, 10, 5); L(10, 5, 5, 5); ARC(5, 7, 2, 90, 180);
        if (icon == GOS_ICON_OPEN) L(3, 12, 21, 12);
        break;
    case GOS_ICON_FILE: case GOS_ICON_DOC: case GOS_ICON_SHEET:
        L(6, 3, 14, 3); L(14, 3, 19, 8); L(19, 8, 19, 21); L(19, 21, 6, 21); L(6, 21, 6, 3); L(14, 3, 14, 8); L(14, 8, 19, 8);
        if (icon == GOS_ICON_DOC) { L(9, 12, 16, 12); L(9, 15, 16, 15); L(9, 18, 13, 18); }
        if (icon == GOS_ICON_SHEET) { L(9, 12, 16, 12); L(9, 16, 16, 16); L(12.5f, 11, 12.5f, 18); }
        break;
    case GOS_ICON_SLIDES:
        BOX(3, 4, 18, 12, 2); L(12, 16, 12, 20); L(8, 20, 16, 20); TRI(10, 7.5f, 10, 12.5f, 14.5f, 10);
        break;
    case GOS_ICON_GLOBE:
        RING(12, 12, 9); L(3, 12, 21, 12);
        ARC(18.5f, 12, 9.5f, 141, 219); ARC(5.5f, 12, 9.5f, -39, 39);
        break;
    case GOS_ICON_TERMINAL:
        BOX(2.5f, 4, 19, 16, 2.5f); L(7, 9.5f, 10, 12); L(10, 12, 7, 14.5f); L(12.5f, 15, 16.5f, 15);
        break;
    case GOS_ICON_SETTINGS:
        for (int i = 0; i < 8; i++) {
            float a = i * 3.14159265f / 4;
            float cx = (float)cos(a), sy = (float)sin(a);
            gfx_line(S, OX + P(12 + cx * 7.2f), OY + P(12 + sy * 7.2f), OX + P(12 + cx * 9.6f), OY + P(12 + sy * 9.6f), T * 1.9f, C);
        }
        RING(12, 12, 6.6f); RING(12, 12, 2.6f);
        break;
    case GOS_ICON_CALC:
        BOX(5, 2.5f, 14, 19, 2.5f); L(8, 7, 16, 7);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) DOT(8.5f + i * 3.5f, 11 + j * 3.4f, 1.05f);
        break;
    case GOS_ICON_IMAGE:
        BOX(3, 4, 18, 16, 2.5f); DOT(9, 9.5f, 1.8f); L(4, 18, 10, 12.5f); L(10, 12.5f, 14, 16); L(13, 15, 16, 12); L(16, 12, 20.5f, 16.5f);
        break;
    case GOS_ICON_BRUSH:
        L(19.5f, 4.5f, 10.5f, 13.5f); DOT(8, 16, 3.2f); L(5, 19, 8, 16);
        break;
    case GOS_ICON_BACK: L(19, 12, 5, 12); L(5, 12, 11, 6); L(5, 12, 11, 18); break;
    case GOS_ICON_FORWARD: L(5, 12, 19, 12); L(19, 12, 13, 6); L(19, 12, 13, 18); break;
    case GOS_ICON_UP: L(12, 19, 12, 5); L(12, 5, 6, 11); L(12, 5, 18, 11); break;
    case GOS_ICON_DOWNLOAD: L(12, 3, 12, 15); L(12, 15, 7, 10); L(12, 15, 17, 10); L(4, 20, 20, 20); break;
    case GOS_ICON_CHEVRON_DOWN: L(6, 9, 12, 15); L(12, 15, 18, 9); break;
    case GOS_ICON_CHEVRON_RIGHT: L(9, 6, 15, 12); L(15, 12, 9, 18); break;
    case GOS_ICON_CHEVRON_LEFT: L(15, 6, 9, 12); L(9, 12, 15, 18); break;
    case GOS_ICON_RELOAD: case GOS_ICON_RESTART:
        ARC(12, 12, 7.5f, 60, 350); TRI(16.2f, 2.8f, 21.4f, 7.6f, 14.8f, 9.2f);
        break;
    case GOS_ICON_HOME:
        L(3, 11, 12, 3); L(12, 3, 21, 11); L(5.5f, 9.5f, 5.5f, 20); L(5.5f, 20, 18.5f, 20); L(18.5f, 20, 18.5f, 9.5f);
        L(10, 20, 10, 14); L(10, 14, 14, 14); L(14, 14, 14, 20);
        break;
    case GOS_ICON_PLUS: L(12, 5, 12, 19); L(5, 12, 19, 12); break;
    case GOS_ICON_MINUS: L(5, 12, 19, 12); break;
    case GOS_ICON_CLOSE: L(6, 6, 18, 18); L(18, 6, 6, 18); break;
    case GOS_ICON_MAXIMIZE: BOX(6, 6, 12, 12, 1.5f); break;
    case GOS_ICON_RESTORE: BOX(5, 8.5f, 10.5f, 10.5f, 1.5f); L(8.5f, 5, 19, 5); L(19, 5, 19, 15.5f); break;
    case GOS_ICON_SEARCH: RING(10.5f, 10.5f, 6.5f); L(15.5f, 15.5f, 20.5f, 20.5f); break;
    case GOS_ICON_SAVE:
        L(4, 4, 16.5f, 4); L(16.5f, 4, 20, 7.5f); L(20, 7.5f, 20, 20); L(20, 20, 4, 20); L(4, 20, 4, 4);
        L(8, 4, 8, 9); L(8, 9, 15, 9); L(15, 9, 15, 4); BOX(7.5f, 13, 9, 7, 0);
        break;
    case GOS_ICON_BOLD: TEXT("B", GOS_FONT_BOLD); break;
    case GOS_ICON_ITALIC: TEXT("I", GOS_FONT_SERIF | GOS_FONT_ITALIC); break;
    case GOS_ICON_UNDERLINE: L(7, 4, 7, 11); ARC(12, 11, 5, 180, 360); L(17, 11, 17, 4); L(5.5f, 20.5f, 18.5f, 20.5f); break;
    case GOS_ICON_LIST: DOT(5, 6, 1.4f); DOT(5, 12, 1.4f); DOT(5, 18, 1.4f); L(9, 6, 20, 6); L(9, 12, 20, 12); L(9, 18, 20, 18); break;
    case GOS_ICON_ALIGN_LEFT: L(4, 6, 20, 6); L(4, 10, 14, 10); L(4, 14, 20, 14); L(4, 18, 14, 18); break;
    case GOS_ICON_ALIGN_CENTER: L(4, 6, 20, 6); L(7, 10, 17, 10); L(4, 14, 20, 14); L(7, 18, 17, 18); break;
    case GOS_ICON_ALIGN_RIGHT: L(4, 6, 20, 6); L(10, 10, 20, 10); L(4, 14, 20, 14); L(10, 18, 20, 18); break;
    case GOS_ICON_POWER: ARC(12, 13, 7.5f, 125, 415); L(12, 3, 12, 12); break;
    case GOS_ICON_CHECK: L(5, 12.5f, 10, 17.5f); L(10, 17.5f, 19.5f, 7); break;
    case GOS_ICON_WIFI:
        ARC(12, 19, 14, 50, 130); ARC(12, 19, 9.5f, 50, 130); ARC(12, 19, 5, 50, 130); DOT(12, 19, 1.6f);
        break;
    case GOS_ICON_INFO: RING(12, 12, 9); L(12, 11, 12, 16.5f); DOT(12, 7.8f, 1.2f); break;
    case GOS_ICON_STAR: {
        float px[10], py[10];
        for (int i = 0; i < 10; i++) {
            float a = -1.5707963f + i * 3.14159265f / 5, r = (i & 1) ? 4.2f : 9.5f;
            px[i] = 12 + (float)cos(a) * r; py[i] = 12.8f + (float)sin(a) * r;
        }
        for (int i = 0; i < 10; i++) TRI(12, 12.8f, px[i], py[i], px[(i + 1) % 10], py[(i + 1) % 10]);
        break;
    }
    case GOS_ICON_TRASH:
        L(4, 6.5f, 20, 6.5f); L(9, 6.5f, 9, 4); L(9, 4, 15, 4); L(15, 4, 15, 6.5f);
        L(6, 6.5f, 7, 20); L(7, 20, 17, 20); L(17, 20, 18, 6.5f); L(10, 10.5f, 10, 16.5f); L(14, 10.5f, 14, 16.5f);
        break;
    case GOS_ICON_PLAY: TRI(7, 4.5f, 7, 19.5f, 19.5f, 12); break;
    case GOS_ICON_PALETTE:
        ARC(12, 12, 9, 0, 300); L(20.9f, 12, 17, 12); ARC(16, 15.5f, 2.5f, 90, 270);
        DOT(8, 10, 1.4f); DOT(12, 7, 1.4f); DOT(16, 9, 1.4f); DOT(8.5f, 15, 1.4f);
        break;
    case GOS_ICON_CODE: L(8, 7, 3, 12); L(3, 12, 8, 17); L(16, 7, 21, 12); L(21, 12, 16, 17); L(14, 4.5f, 10, 19.5f); break;
    case GOS_ICON_STORE:
        L(4, 8, 20, 8); L(20, 8, 19, 20); L(19, 20, 5, 20); L(5, 20, 4, 8); ARC(12, 8, 4, 0, 180);
        break;
    case GOS_ICON_CLOCK: RING(12, 12, 9); L(12, 7, 12, 12); L(12, 12, 15.5f, 14); break;
    case GOS_ICON_USER: RING(12, 8, 4); ARC(12, 21, 8, 10, 170); break;
    case GOS_ICON_MENU: L(4, 6.5f, 20, 6.5f); L(4, 12, 20, 12); L(4, 17.5f, 20, 17.5f); break;
    case GOS_ICON_EDIT: L(16, 4, 20, 8); L(20, 8, 9, 19); L(9, 19, 4, 20); L(4, 20, 5, 15); L(5, 15, 16, 4); break;
    case GOS_ICON_LOCK: BOX(4.5f, 11, 15, 10, 2); ARC(12, 11, 4.5f, 0, 180); L(7.5f, 11, 7.5f, 9.5f); L(16.5f, 11, 16.5f, 9.5f); break;
    case GOS_ICON_SUN:
        RING(12, 12, 4);
        for (int i = 0; i < 8; i++) { float a = i * 0.785398f; float cx = (float)cos(a), sy = (float)sin(a);
            L(12 + cx * 7.2f, 12 + sy * 7.2f, 12 + cx * 9.5f, 12 + sy * 9.5f); }
        break;
    case GOS_ICON_MOON: ARC(12, 12, 8.5f, 60, 330); ARC(16.5f, 8.5f, 6.4f, 175, 290); break;
    case GOS_ICON_DESKTOP: BOX(2.5f, 4, 19, 13, 2); L(12, 17, 12, 20.5f); L(8, 20.5f, 16, 20.5f); break;
    case GOS_ICON_MOUSE: BOX(6.5f, 3, 11, 18, 5.5f); L(12, 6.5f, 12, 10); break;
    case GOS_ICON_KEYBOARD:
        BOX(2.5f, 6, 19, 12, 2);
        for (int i = 0; i < 5; i++) DOT(6 + i * 3, 10, 0.9f);
        L(7.5f, 14.5f, 16.5f, 14.5f);
        break;
    case GOS_ICON_HEART:
        DOT(8.2f, 9.5f, 4.4f); DOT(15.8f, 9.5f, 4.4f); TRI(4.1f, 11.3f, 19.9f, 11.3f, 12, 20.5f);
        break;
    default: break;
    }
}

void app_icon_draw(Surface *s, int icon, gos_color bg, int x, int y, int size) {
    int r = size * 26 / 100;
    /* vertical gradient tile */
    gos_color top = color_lighten(bg, 40), bot = color_lighten(bg, -18);
    Surface tmp = *s;
    for (int i = 0; i < size; i++) {
        gos_color c = color_mix(top, bot, i * 255 / (size > 1 ? size - 1 : 1));
        /* clip each row and paint the rounded tile */
        surface_set_clip(&tmp, x, y + i, size, 1);
        tmp.cx0 = imax(tmp.cx0, s->cx0); tmp.cx1 = imin(tmp.cx1, s->cx1);
        tmp.cy0 = imax(tmp.cy0, s->cy0); tmp.cy1 = imin(tmp.cy1, s->cy1);
        gfx_fill_round(&tmp, x, y, size, size, r, c);
    }
    int is = size * 58 / 100;
    icon_draw(s, icon, x + (size - is) / 2, y + (size - is) / 2, is, 0xFFFFFFFF);
}

void logo_draw(Surface *s, int x, int y, int size, gos_color c) {
    float cx = x + size / 2.0f, cy = y + size / 2.0f, r = size * 0.36f, t = size * 0.15f;
    gfx_arc(s, cx, cy, r, t, 35, 330, c);
    gfx_line(s, cx + r * 0.05f, cy + size * 0.02f, cx + r + t / 2 - 1, cy + size * 0.02f, t, c);
    gfx_line(s, cx + r + t * 0.05f, cy + size * 0.02f, cx + r + t * 0.05f, cy + r * 0.45f, t, c);
}
