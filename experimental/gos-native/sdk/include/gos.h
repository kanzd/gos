/*
 * gos.h - The GOS Application Programming Interface
 *
 * Every GOS application - the built-in ones (Files, Browser, Office...) and
 * community apps - is written against this single header.  The OS hands each
 * app a pointer to a `GosApi` table of functions; apps never touch hardware.
 *
 * License: MIT (see LICENSE in the repository root)
 */
#ifndef GOS_H
#define GOS_H

#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

#define GOS_API_VERSION 1

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------------ colors */
typedef uint32_t gos_color; /* 0xAARRGGBB */
#define GOS_RGB(r, g, b)     (0xFF000000u | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))
#define GOS_RGBA(r, g, b, a) (((uint32_t)(a) << 24) | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

/* ------------------------------------------------------------------ events */
enum {
    GOS_EV_NONE = 0,
    GOS_EV_MOUSE_DOWN, GOS_EV_MOUSE_UP, GOS_EV_MOUSE_MOVE, GOS_EV_WHEEL,
    GOS_EV_KEY, GOS_EV_TIMER, GOS_EV_RESIZE, GOS_EV_CLOSE, GOS_EV_FOCUS, GOS_EV_BLUR
};

enum {
    GOS_KEY_UP = 0x100, GOS_KEY_DOWN, GOS_KEY_LEFT, GOS_KEY_RIGHT,
    GOS_KEY_HOME, GOS_KEY_END, GOS_KEY_PGUP, GOS_KEY_PGDN,
    GOS_KEY_INSERT, GOS_KEY_DELETE, GOS_KEY_BACKSPACE, GOS_KEY_ENTER,
    GOS_KEY_TAB, GOS_KEY_ESC,
    GOS_KEY_F1, GOS_KEY_F2, GOS_KEY_F3, GOS_KEY_F4, GOS_KEY_F5, GOS_KEY_F6,
    GOS_KEY_F7, GOS_KEY_F8, GOS_KEY_F9, GOS_KEY_F10, GOS_KEY_F11, GOS_KEY_F12
};

#define GOS_MOD_SHIFT 1
#define GOS_MOD_CTRL  2
#define GOS_MOD_ALT   4

#define GOS_BUTTON_LEFT  1
#define GOS_BUTTON_RIGHT 2

typedef struct {
    int type;
    int x, y;        /* mouse position, relative to the window client area */
    int button;      /* GOS_BUTTON_* for mouse down/up                     */
    int clicks;      /* 1 = single click, 2 = double click                  */
    int wheel;       /* wheel steps, positive = scroll down                 */
    int key;         /* GOS_KEY_* for special keys, 0 for characters        */
    uint32_t ch;     /* Unicode character for printable keys                */
    int mods;        /* GOS_MOD_* bitmask                                   */
} GosEvent;

/* ------------------------------------------------------------------- fonts */
#define GOS_FONT_SANS   0
#define GOS_FONT_SERIF  1
#define GOS_FONT_MONO   2
#define GOS_FONT_BOLD   0x10
#define GOS_FONT_ITALIC 0x20

/* ------------------------------------------------------------------- icons */
enum {
    GOS_ICON_NONE = 0, GOS_ICON_APPS, GOS_ICON_FOLDER, GOS_ICON_FILE, GOS_ICON_DOC,
    GOS_ICON_SHEET, GOS_ICON_SLIDES, GOS_ICON_GLOBE, GOS_ICON_TERMINAL, GOS_ICON_SETTINGS,
    GOS_ICON_CALC, GOS_ICON_IMAGE, GOS_ICON_BRUSH, GOS_ICON_BACK, GOS_ICON_FORWARD,
    GOS_ICON_UP, GOS_ICON_RELOAD, GOS_ICON_HOME, GOS_ICON_PLUS, GOS_ICON_CLOSE,
    GOS_ICON_MINUS, GOS_ICON_MAXIMIZE, GOS_ICON_RESTORE, GOS_ICON_SEARCH, GOS_ICON_SAVE,
    GOS_ICON_OPEN, GOS_ICON_BOLD, GOS_ICON_ITALIC, GOS_ICON_UNDERLINE, GOS_ICON_LIST,
    GOS_ICON_ALIGN_LEFT, GOS_ICON_ALIGN_CENTER, GOS_ICON_ALIGN_RIGHT, GOS_ICON_POWER,
    GOS_ICON_RESTART, GOS_ICON_CHECK, GOS_ICON_CHEVRON_DOWN, GOS_ICON_CHEVRON_RIGHT,
    GOS_ICON_WIFI, GOS_ICON_INFO, GOS_ICON_STAR, GOS_ICON_TRASH, GOS_ICON_PLAY,
    GOS_ICON_PALETTE, GOS_ICON_CODE, GOS_ICON_STORE, GOS_ICON_CLOCK, GOS_ICON_USER,
    GOS_ICON_MENU, GOS_ICON_EDIT, GOS_ICON_LOCK, GOS_ICON_SUN, GOS_ICON_MOON,
    GOS_ICON_DESKTOP, GOS_ICON_MOUSE, GOS_ICON_KEYBOARD, GOS_ICON_CHEVRON_LEFT,
    GOS_ICON_DOWNLOAD, GOS_ICON_HEART, GOS_ICON_COUNT
};

/* ----------------------------------------------------------------- cursors */
enum { GOS_CURSOR_ARROW = 0, GOS_CURSOR_TEXT, GOS_CURSOR_HAND, GOS_CURSOR_MOVE,
       GOS_CURSOR_RESIZE_H, GOS_CURSOR_RESIZE_V, GOS_CURSOR_RESIZE_D, GOS_CURSOR_WAIT };

/* ------------------------------------------------------------------- theme */
typedef struct {
    int dark;
    gos_color accent, accent_hover, accent_text;   /* accent fill and the text drawn on it */
    gos_color bg;          /* window client background            */
    gos_color surface;     /* cards, toolbars, title bars          */
    gos_color surface2;    /* inputs, secondary panels             */
    gos_color border;
    gos_color text, text_dim;
    gos_color hover, pressed, selection;
    gos_color danger, success, warning;
    int radius;            /* corner radius for controls           */
    int font_size;         /* default UI font size in pixels       */
} GosTheme;

/* ---------------------------------------------------------------- settings */
typedef struct {
    int dark_mode;            /* 0 light, 1 dark                               */
    gos_color accent;         /* accent color                                  */
    int wallpaper;            /* built-in wallpaper index, -1 = image, -2 = solid */
    gos_color wallpaper_color;
    char wallpaper_path[160];
    int taskbar_top;          /* taskbar at top of screen                      */
    int taskbar_center;       /* centered taskbar icons                        */
    int taskbar_size;         /* 0 small, 1 normal, 2 large                    */
    int corner_radius;        /* window corner radius 0..20                    */
    int shadows;              /* window shadows on/off                         */
    int ui_scale;             /* 0 compact, 1 normal, 2 large                  */
    int clock_24h, clock_seconds, show_date;
    int desktop_icons;        /* show desktop icons                            */
    int mouse_speed;          /* 1..10                                         */
    int cursor_large;
    int snap_windows;
    int transparency;         /* translucent taskbar / launcher                */
    char homepage[200];       /* browser home page                             */
    char username[32];
    int doc_font;             /* default document font family                  */
} GosSettings;

/* ------------------------------------------------------------------- types */
typedef struct GosWindow GosWindow;

typedef struct { int w, h; uint32_t *pixels; } GosImage;

typedef struct { char name[128]; int is_dir; uint64_t size; int year, month, day, hour, minute; } GosDirEntry;

typedef struct { int year, month, day, hour, minute, second, weekday; } GosTime;

typedef struct {
    uint64_t mem_total, mem_used;  /* bytes of the GOS heap */
    int screen_w, screen_h;
    char firmware[64];
    uint64_t uptime_ms;
    int network;                   /* 1 if a network stack is available */
    const char *version;
} GosSysInfo;

typedef struct {
    int status;              /* HTTP status (200...), 0 on failure        */
    const char *error;       /* error text when status == 0              */
    const char *content_type;
    const uint8_t *data;     /* body (NUL-terminated for convenience)   */
    size_t len;
    const char *url;         /* final URL after redirects               */
} GosHttpResult;

typedef void (*GosDrawFn)(GosWindow *win);
typedef void (*GosEventFn)(GosWindow *win, const GosEvent *ev);
typedef void (*GosPathFn)(GosWindow *win, const char *path);
typedef void (*GosIndexFn)(GosWindow *win, int index);
typedef void (*GosHttpFn)(void *ctx, const GosHttpResult *result);

/* window flags */
#define GOS_WIN_RESIZABLE 0x01
#define GOS_WIN_FRAMELESS 0x02
#define GOS_WIN_POPUP     0x04   /* top-most, closes when clicking outside */
#define GOS_WIN_CENTER    0x08
#define GOS_WIN_DIALOG    0x10
#define GOS_WIN_HOVER     0x20   /* redraw on mouse movement (hover effects) */
#define GOS_WIN_MAXIMIZED 0x40

/* widget flags */
#define GOS_UI_PRIMARY  0x01
#define GOS_UI_FLAT     0x02
#define GOS_UI_ACTIVE   0x04
#define GOS_UI_DISABLED 0x08
#define GOS_UI_DANGER   0x10
#define GOS_UI_FOCUS    0x20   /* textbox: take keyboard focus now */
#define GOS_UI_PASSWORD 0x40
#define GOS_UI_SMALL    0x80

/* textbox return bits */
#define GOS_TB_CHANGED 1
#define GOS_TB_ENTER   2

/* ------------------------------------------------------- the API function table */
typedef struct GosApi {
    uint32_t version;

    /* memory & strings */
    void *(*malloc)(size_t n);
    void *(*calloc)(size_t n, size_t sz);
    void *(*realloc)(void *p, size_t n);
    void  (*free)(void *p);
    int   (*snprintf)(char *buf, size_t n, const char *fmt, ...);
    int   (*vsnprintf)(char *buf, size_t n, const char *fmt, va_list ap);

    /* windows */
    GosWindow *(*window_create)(const char *title, int w, int h, uint32_t flags);
    void  (*window_set_callbacks)(GosWindow *win, GosDrawFn draw, GosEventFn event);
    void  (*window_set_data)(GosWindow *win, void *data);
    void *(*window_data)(GosWindow *win);
    void  (*window_set_title)(GosWindow *win, const char *title);
    void  (*window_set_icon)(GosWindow *win, int icon, gos_color color);
    void  (*window_invalidate)(GosWindow *win);
    void  (*window_close)(GosWindow *win);
    void  (*window_size)(GosWindow *win, int *w, int *h);          /* client size */
    void  (*window_set_min_size)(GosWindow *win, int w, int h);
    void  (*window_set_timer)(GosWindow *win, int interval_ms);    /* 0 = stop   */
    void  (*window_set_cursor)(GosWindow *win, int cursor);
    void  (*window_move)(GosWindow *win, int x, int y);

    /* drawing (client coordinates) */
    void (*fill_rect)(GosWindow *w, int x, int y, int cw, int ch, gos_color c);
    void (*fill_round)(GosWindow *w, int x, int y, int cw, int ch, int r, gos_color c);
    void (*stroke_round)(GosWindow *w, int x, int y, int cw, int ch, int r, gos_color c);
    void (*draw_line)(GosWindow *w, int x0, int y0, int x1, int y1, int thick, gos_color c);
    void (*fill_circle)(GosWindow *w, int cx, int cy, int r, gos_color c);
    int  (*draw_text)(GosWindow *w, int x, int y, const char *s, int size, int font, gos_color c);
    int  (*draw_text_n)(GosWindow *w, int x, int y, const char *s, int n, int size, int font, gos_color c);
    int  (*text_width)(const char *s, int size, int font);
    int  (*text_width_n)(const char *s, int n, int size, int font);
    int  (*line_height)(int size, int font);
    void (*draw_icon)(GosWindow *w, int icon, int x, int y, int size, gos_color c);
    void (*draw_image)(GosWindow *w, const GosImage *img, int x, int y, int dw, int dh);
    void (*blit)(GosWindow *w, int x, int y, int bw, int bh, const uint32_t *px, int stride);
    void (*set_clip)(GosWindow *w, int x, int y, int cw, int ch);
    void (*reset_clip)(GosWindow *w);
    void (*app_icon)(GosWindow *w, int icon, gos_color bg, int x, int y, int size);

    /* immediate-mode widgets (call them from your draw callback) */
    int  (*ui_button)(GosWindow *w, int x, int y, int bw, int bh, const char *label, int flags);
    int  (*ui_icon_button)(GosWindow *w, int x, int y, int bw, int bh, int icon, int flags);
    int  (*ui_textbox)(GosWindow *w, int x, int y, int bw, int bh, char *buf, int cap, const char *placeholder, int flags);
    int  (*ui_checkbox)(GosWindow *w, int x, int y, const char *label, int *value);
    int  (*ui_switch)(GosWindow *w, int x, int y, int *value);
    int  (*ui_slider)(GosWindow *w, int x, int y, int bw, int *value, int min, int max);
    int  (*ui_segmented)(GosWindow *w, int x, int y, int bw, int bh, const char **items, int n, int *sel);
    int  (*ui_list_item)(GosWindow *w, int x, int y, int bw, int bh, const char *label, int icon, int selected);
    int  (*ui_scrollbar)(GosWindow *w, int x, int y, int h, int *scroll, int content, int view);
    int  (*ui_hover)(GosWindow *w, int x, int y, int bw, int bh);
    int  (*ui_clicked)(GosWindow *w, int x, int y, int bw, int bh);
    int  (*ui_has_focus)(GosWindow *w);
    void (*ui_clear_focus)(GosWindow *w);
    void (*ui_popup_menu)(GosWindow *w, int x, int y, const char **items, int n, GosIndexFn cb);
    void (*ui_file_dialog)(GosWindow *w, int save, const char *dir, const char *name, GosPathFn cb);
    void (*ui_message)(GosWindow *w, const char *title, const char *text, const char *buttons, GosIndexFn cb);
    void (*ui_mouse)(GosWindow *w, int *x, int *y, int *buttons);

    /* theme & settings */
    const GosTheme *(*theme)(void);
    GosSettings *(*settings)(void);
    void (*settings_apply)(void);          /* apply + save after changing settings */

    /* files - paths look like "/Home/Documents/report.gdoc" */
    void *(*file_read)(const char *path, size_t *size);   /* free() the result */
    int   (*file_write)(const char *path, const void *data, size_t size);
    int   (*file_exists)(const char *path);
    int   (*dir_list)(const char *path, GosDirEntry *out, int max);
    int   (*dir_create)(const char *path);
    int   (*file_delete)(const char *path);
    int   (*file_rename)(const char *path, const char *new_name);

    /* images (PNG, JPEG, BMP, GIF) */
    GosImage *(*image_load)(const char *path);
    GosImage *(*image_decode)(const void *data, size_t len);
    GosImage *(*image_create)(int w, int h);
    void      (*image_free)(GosImage *img);

    /* network */
    int  (*http_get)(const char *url, GosHttpFn cb, void *ctx);
    void (*http_cancel)(int handle);

    /* system */
    int  (*launch)(const char *app_id, const char *arg);
    void (*notify)(const char *title, const char *text);
    void (*clipboard_set)(const char *text);
    const char *(*clipboard_get)(void);
    uint64_t (*ticks_ms)(void);
    void (*time_now)(GosTime *t);
    void (*sysinfo)(GosSysInfo *info);
    void (*power)(int restart);
    int  (*app_count)(void);
    const struct GosAppInfo *(*app_get)(int index);
} GosApi;

/* --------------------------------------------------------- app registration */
typedef struct GosAppInfo {
    uint32_t api_version;     /* GOS_API_VERSION                          */
    const char *id;           /* "paint" - unique, lowercase              */
    const char *title;        /* "Paint"                                  */
    const char *description;
    const char *author;
    int icon;                 /* GOS_ICON_*                               */
    gos_color color;          /* tile color for the launcher              */
    const char *file_types;   /* ".png;.jpg" - files this app can open    */
    void (*launch)(const char *arg);
} GosAppInfo;

/*
 * Community apps are built as a .gapp file (see sdk/README.md) and export:
 *
 *     const GosAppInfo *gos_app_init(const GosApi *api);
 *
 * GOS calls it once at boot to read the app info, then calls info->launch()
 * every time the user opens the app.
 */
typedef const GosAppInfo *(*GosAppInitFn)(const GosApi *api);

#ifdef __cplusplus
}
#endif
#endif /* GOS_H */
