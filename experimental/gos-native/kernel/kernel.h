/*
 * GOS kernel - internal declarations.
 */
#ifndef GOS_KERNEL_H
#define GOS_KERNEL_H

#include "efi.h"
#include "../sdk/include/gos.h"
#include <stdarg.h>
#include <stdbool.h>

#define GOS_VERSION "1.0"
#define GOS_CODENAME "Aurora"

/* ---------------------------------------------------------------- firmware */
extern EFI_SYSTEM_TABLE *gST;
extern EFI_BOOT_SERVICES *gBS;
extern EFI_HANDLE gImage;

/* ------------------------------------------------------------------- libc */
void *memset(void *d, int c, size_t n);
void *memcpy(void *d, const void *s, size_t n);
void *memmove(void *d, const void *s, size_t n);
int   memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int   strcmp(const char *a, const char *b);
int   strncmp(const char *a, const char *b, size_t n);
int   strcasecmp(const char *a, const char *b);
int   strncasecmp(const char *a, const char *b, size_t n);
char *strcpy(char *d, const char *s);
size_t strlcpy(char *d, const char *s, size_t n);
size_t strlcat(char *d, const char *s, size_t n);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strstr(const char *h, const char *n);
char *strcasestr_(const char *h, const char *n);
char *strdup(const char *s);
char *strndup(const char *s, size_t n);
int   tolower(int c);
int   toupper(int c);
int   isdigit(int c);
int   isalpha(int c);
int   isalnum(int c);
int   isspace(int c);
int   atoi(const char *s);
long  strtol(const char *s, char **end, int base);
double strtod(const char *s, char **end);
int   vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);
int   snprintf(char *buf, size_t n, const char *fmt, ...);
void  qsort(void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *));
int   utf8_decode(const char *s, uint32_t *cp);   /* returns bytes consumed (>=1) */
int   utf8_encode(uint32_t cp, char *out);        /* returns bytes written       */
int   utf8_prev(const char *s, int pos);          /* index of previous code point */

double floor(double x);
double ceil(double x);
double fabs(double x);
double sqrt(double x);
double fmod(double x, double y);
double pow(double x, double y);
double exp(double x);
double log(double x);
double cos(double x);
double sin(double x);
double acos(double x);
double round(double x);

/* ---------------------------------------------------------------- memory */
void  heap_init(void *base, size_t size);
void *malloc(size_t n);
void *calloc(size_t n, size_t sz);
void *realloc(void *p, size_t n);
void  free(void *p);
void  heap_stats(uint64_t *total, uint64_t *used);

/* ------------------------------------------------------------------ time */
void     time_init(void);
uint64_t ticks_ms(void);
void     time_now(GosTime *t);

/* -------------------------------------------------------------- graphics */
typedef struct {
    int w, h, stride;
    uint32_t *px;
    int cx0, cy0, cx1, cy1;   /* clip rectangle (x1/y1 exclusive) */
    int ox, oy;               /* drawing origin                  */
} Surface;

typedef struct { int x, y, w, h; } Rect;

static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline int iclamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline Rect rect_make(int x, int y, int w, int h) { Rect r = {x, y, w, h}; return r; }
Rect rect_intersect(Rect a, Rect b);
Rect rect_union(Rect a, Rect b);
static inline int rect_empty(Rect r) { return r.w <= 0 || r.h <= 0; }
static inline int rect_contains(Rect r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

Surface *surface_create(int w, int h);
void surface_free(Surface *s);
void surface_reset_clip(Surface *s);
void surface_set_clip(Surface *s, int x, int y, int w, int h); /* origin-relative, intersected with full surface */

gos_color color_blend(gos_color dst, gos_color src);   /* src-over, result opaque */
gos_color color_mix(gos_color a, gos_color b, int t);  /* t 0..255 */
gos_color color_alpha(gos_color c, int a);
gos_color color_lighten(gos_color c, int amount);      /* amount -255..255 */

void gfx_fill(Surface *s, int x, int y, int w, int h, gos_color c);
void gfx_fill_round(Surface *s, int x, int y, int w, int h, int r, gos_color c);
void gfx_stroke_round(Surface *s, int x, int y, int w, int h, int r, gos_color c);
void gfx_line(Surface *s, float x0, float y0, float x1, float y1, float thick, gos_color c);
void gfx_circle(Surface *s, float cx, float cy, float r, gos_color c);
void gfx_ring(Surface *s, float cx, float cy, float r, float thick, gos_color c);
void gfx_arc(Surface *s, float cx, float cy, float r, float thick, float a0, float a1, gos_color c);
void gfx_tri(Surface *s, float x0, float y0, float x1, float y1, float x2, float y2, gos_color c);
void gfx_blend_px(Surface *s, int x, int y, gos_color c, int alpha);
void gfx_image(Surface *s, const GosImage *img, int x, int y, int w, int h);
void gfx_blit(Surface *s, int x, int y, int w, int h, const uint32_t *px, int stride);
void gfx_alpha_mask(Surface *s, int x, int y, int w, int h, const uint8_t *mask, int stride, gos_color c);

/* ----------------------------------------------------------------- fonts */
int  font_init(void);
int  font_draw(Surface *s, int x, int y, const char *str, int n, int size, int font, gos_color c);
int  font_width(const char *str, int n, int size, int font);
int  font_line_height(int size, int font);
int  font_ascent(int size, int font);
int  font_char_width(uint32_t cp, int size, int font);
int  font_index_at(const char *str, int n, int size, int font, int px); /* byte offset closest to pixel x */

/* ----------------------------------------------------------------- icons */
void icon_draw(Surface *s, int icon, int x, int y, int size, gos_color c);
void app_icon_draw(Surface *s, int icon, gos_color bg, int x, int y, int size);
void logo_draw(Surface *s, int x, int y, int size, gos_color c);

/* ----------------------------------------------------------------- images */
GosImage *image_decode(const void *data, size_t len);
GosImage *image_load(const char *path);
GosImage *image_create(int w, int h);
void      image_free(GosImage *img);

/* -------------------------------------------------------------- files */
int   fs_init(EFI_HANDLE image);
void *fs_read(const char *path, size_t *size);
int   fs_write(const char *path, const void *data, size_t size);
int   fs_exists(const char *path);
int   fs_list(const char *path, GosDirEntry *out, int max);
int   fs_mkdir(const char *path);
int   fs_delete(const char *path);
int   fs_rename(const char *path, const char *new_name);
int   fs_writable(void);

/* ------------------------------------------------------------- network */
void net_init(void);
int  net_available(void);
int  net_http_get(const char *url, GosHttpFn cb, void *ctx);
void net_cancel(int handle);
int  net_poll(void);

/* --------------------------------------------------------------- input */
void input_init(int screen_w, int screen_h);
int  input_poll(void);   /* feeds events into the window manager; returns activity */

/* --------------------------------------------------------- settings/theme */
extern GosSettings g_settings;
extern GosTheme g_theme;
void settings_defaults(void);
void settings_load(void);
void settings_save(void);
void theme_update(void);

/* ------------------------------------------------------------ display */
extern int g_scr_w, g_scr_h;
int  display_init(void);
void display_present(const uint32_t *buf, Rect r);

/* -------------------------------------------------------- window manager */
struct GosWindow {
    int id;
    char title[96];
    int icon; gos_color icon_color;
    int x, y, w, h;               /* outer frame on screen */
    int min_w, min_h;
    uint32_t flags;
    int minimized, maximized, closing;
    Rect restore;
    Surface *surf;
    GosDrawFn draw;
    GosEventFn event;
    void *data;
    int dirty;                    /* needs redraw by app */
    int layer;                    /* 0 desktop, 1 normal, 2 dock, 3 popup, 4 toast */
    int timer_ms; uint64_t timer_next;
    int cursor;
    GosWindow *modal;             /* modal child (dialog)     */
    GosWindow *owner;             /* owner of a dialog/popup  */
    const char *app_id;
    int no_focus;
    /* immediate mode input state (client coords) */
    struct {
        int mx, my, down, pressed, released, clicks, wheel, mods;
        int key; uint32_t ch;
        int inside;
        uint64_t hot, active, focus, focus_claimed, active_claimed;
        int cur, anchor, scroll; /* focused textbox state */
        uint64_t blink;
    } in;
    int clip_x, clip_y, clip_w, clip_h, clip_on;
    /* internal callbacks for kernel-owned popups */
    GosIndexFn menu_cb; GosPathFn path_cb;
    void *kdata;
};

#define TITLE_H 40

void wm_init(void);
void wm_run(void);
GosWindow *wm_create(const char *title, int w, int h, uint32_t flags);
void wm_close(GosWindow *w);
void wm_invalidate(GosWindow *w);
void wm_focus(GosWindow *w);
void wm_minimize(GosWindow *w);
void wm_toggle_maximize(GosWindow *w);
void wm_move(GosWindow *w, int x, int y);
GosWindow *wm_focused(void);
void wm_mouse_event(int x, int y, int buttons, int wheel);
void wm_key_event(int key, uint32_t ch, int mods);
void wm_settings_changed(void);
void wm_notify(const char *title, const char *text);
void wm_set_cursor(int c);
int  wm_client_offset(GosWindow *w);
void wm_client_size(GosWindow *w, int *cw, int *ch);
void wm_launcher_toggle(void);
void wm_damage(Rect r);
void wm_draw_acrylic(GosWindow *w, int x, int y, int cw, int ch, int radius);
void wm_set_wallpaper_dirty(void);
GosWindow *wm_window_at(int index);
int wm_window_count(void);
void wm_power_menu(GosWindow *anchor, int x, int y);
extern int g_kbd_mouse;

/* ----------------------------------------------------------------- UI */
void ui_begin(GosWindow *w);
void ui_end(GosWindow *w);
int  ui_button(GosWindow *w, int x, int y, int bw, int bh, const char *label, int flags);
int  ui_icon_button(GosWindow *w, int x, int y, int bw, int bh, int icon, int flags);
int  ui_textbox(GosWindow *w, int x, int y, int bw, int bh, char *buf, int cap, const char *ph, int flags);
int  ui_checkbox(GosWindow *w, int x, int y, const char *label, int *v);
int  ui_switch(GosWindow *w, int x, int y, int *v);
int  ui_slider(GosWindow *w, int x, int y, int bw, int *v, int mn, int mx);
int  ui_segmented(GosWindow *w, int x, int y, int bw, int bh, const char **items, int n, int *sel);
int  ui_list_item(GosWindow *w, int x, int y, int bw, int bh, const char *label, int icon, int sel);
int  ui_scrollbar(GosWindow *w, int x, int y, int h, int *scroll, int content, int view);
int  ui_hover(GosWindow *w, int x, int y, int bw, int bh);
int  ui_clicked(GosWindow *w, int x, int y, int bw, int bh);
int  ui_has_focus(GosWindow *w);
void ui_clear_focus(GosWindow *w);
void ui_popup_menu(GosWindow *w, int x, int y, const char **items, int n, GosIndexFn cb);
void ui_file_dialog(GosWindow *w, int save, const char *dir, const char *name, GosPathFn cb);
void ui_message(GosWindow *w, const char *title, const char *text, const char *buttons, GosIndexFn cb);
void ui_mouse(GosWindow *w, int *x, int *y, int *b);

/* drawing helpers on a window's client area */
Surface *win_surface(GosWindow *w);   /* surface with origin/clip set to client area */

/* --------------------------------------------------------------- apps */
extern const GosApi g_api;
void apps_init(void);
int  apps_launch(const char *id, const char *arg);
int  apps_count(void);
const GosAppInfo *apps_get(int i);
const GosAppInfo *apps_find(const char *id);
const GosAppInfo *apps_for_file(const char *path);
int  apps_open_file(const char *path);

/* --------------------------------------------------------------- misc */
void clipboard_set(const char *text);
const char *clipboard_get(void);
void kprint(const char *fmt, ...);   /* debug output to firmware console (before graphics) */
void panic(const char *msg);
extern char g_firmware[64];

#endif
