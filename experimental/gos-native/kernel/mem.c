/*
 * GOS kernel - memory manager, timekeeping and small kernel services.
 *
 * The heap is a classic boundary-tag allocator: every block carries its size
 * in a header and footer so neighbouring free blocks can be merged in O(1).
 * Free blocks are kept in segregated lists by size class for fast lookup.
 */
#include "kernel.h"

typedef struct Block {
    size_t size;            /* total block size incl. header/footer, low bit = used */
    struct Block *next, *prev; /* free list links (only valid when free) */
} Block;

#define HDR 16              /* header size (size + padding), keeps 16-byte alignment */
#define FTR 8
#define MIN_BLOCK 48
#define NCLASS 40

static uint8_t *heap_lo, *heap_hi;
static Block *bins[NCLASS];
static uint64_t heap_total, heap_used;

static inline size_t bsize(Block *b) { return b->size & ~(size_t)15; }
static inline int bused(Block *b) { return b->size & 1; }
static inline size_t *footer(Block *b) { return (size_t *)((uint8_t *)b + bsize(b) - FTR); }
static inline void set_block(Block *b, size_t sz, int used) { b->size = sz | (used ? 1 : 0); *footer(b) = b->size; }

static int size_class(size_t sz) {
    int c = 0; sz >>= 5;
    while (sz > 1 && c < NCLASS - 1) { sz >>= 1; c++; }
    return c;
}
static void bin_insert(Block *b) {
    int c = size_class(bsize(b));
    b->prev = 0; b->next = bins[c];
    if (bins[c]) bins[c]->prev = b;
    bins[c] = b;
}
static void bin_remove(Block *b) {
    if (b->prev) b->prev->next = b->next; else bins[size_class(bsize(b))] = b->next;
    if (b->next) b->next->prev = b->prev;
}

void heap_init(void *base, size_t size) {
    uintptr_t a = ((uintptr_t)base + 15) & ~(uintptr_t)15;
    size -= a - (uintptr_t)base;
    size &= ~(size_t)15;
    heap_lo = (uint8_t *)a; heap_hi = heap_lo + size;
    /* sentinel "used" words at both ends prevent merging past the heap */
    *(size_t *)heap_lo = 1;
    *(size_t *)(heap_lo + 8) = 1;
    Block *b = (Block *)(heap_lo + 16);
    set_block(b, size - 32, 0);
    *(size_t *)(heap_hi - 16) = 1;
    bin_insert(b);
    heap_total = size; heap_used = 0;
}

void *malloc(size_t n) {
    if (n == 0) n = 1;
    size_t need = (n + HDR + FTR + 15) & ~(size_t)15;
    if (need < MIN_BLOCK) need = MIN_BLOCK;
    for (int c = size_class(need); c < NCLASS; c++) {
        for (Block *b = bins[c]; b; b = b->next) {
            size_t bs = bsize(b);
            if (bs < need) continue;
            bin_remove(b);
            if (bs - need >= MIN_BLOCK) {
                Block *rest = (Block *)((uint8_t *)b + need);
                set_block(rest, bs - need, 0);
                bin_insert(rest);
                bs = need;
            }
            set_block(b, bs, 1);
            heap_used += bs;
            return (uint8_t *)b + HDR;
        }
    }
    return 0;
}

void free(void *p) {
    if (!p) return;
    Block *b = (Block *)((uint8_t *)p - HDR);
    if (!bused(b)) return; /* double free guard */
    size_t sz = bsize(b);
    heap_used -= sz;
    /* merge with next */
    Block *nx = (Block *)((uint8_t *)b + sz);
    if ((uint8_t *)nx < heap_hi - 16 && !bused(nx)) { bin_remove(nx); sz += bsize(nx); }
    /* merge with previous */
    size_t pf = *(size_t *)((uint8_t *)b - FTR);
    if (!(pf & 1) && (uint8_t *)b - 16 > heap_lo) {
        Block *pv = (Block *)((uint8_t *)b - (pf & ~(size_t)15));
        bin_remove(pv); sz += bsize(pv); b = pv;
    }
    set_block(b, sz, 0);
    bin_insert(b);
}

void *calloc(size_t n, size_t sz) {
    size_t t = n * sz;
    void *p = malloc(t);
    if (p) memset(p, 0, t);
    return p;
}

void *realloc(void *p, size_t n) {
    if (!p) return malloc(n);
    if (!n) { free(p); return 0; }
    Block *b = (Block *)((uint8_t *)p - HDR);
    size_t have = bsize(b) - HDR - FTR;
    if (have >= n) return p;
    void *q = malloc(n);
    if (!q) return 0;
    memcpy(q, p, have);
    free(p);
    return q;
}

void heap_stats(uint64_t *total, uint64_t *used) { *total = heap_total; *used = heap_used; }

/* ------------------------------------------------------------ time */
static uint64_t tsc_per_ms = 1000000, tsc_base;

static inline uint64_t rdtsc(void) {
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}

void time_init(void) {
    uint64_t a = rdtsc();
    gBS->Stall(50000);
    uint64_t b = rdtsc();
    tsc_per_ms = (b - a) / 50;
    if (!tsc_per_ms) tsc_per_ms = 1000000;
    tsc_base = rdtsc();
}

uint64_t ticks_ms(void) { return (rdtsc() - tsc_base) / tsc_per_ms; }

void time_now(GosTime *t) {
    EFI_TIME et; memset(&et, 0, sizeof et);
    static EFI_TIME last; static uint64_t last_tick; static int have;
    /* GetTime can be slow on some firmware: cache it, extrapolate with the TSC */
    uint64_t now = ticks_ms();
    if (!have || now - last_tick > 30000) {
        if (gST->RuntimeServices->GetTime(&et, 0) == EFI_SUCCESS) { last = et; last_tick = now; have = 1; }
    }
    et = last;
    uint64_t secs = et.Hour * 3600ULL + et.Minute * 60ULL + et.Second + (now - last_tick) / 1000;
    int day_add = (int)(secs / 86400); secs %= 86400;
    t->year = et.Year ? et.Year : 2026; t->month = et.Month ? et.Month : 1; t->day = (et.Day ? et.Day : 1) + day_add;
    t->hour = (int)(secs / 3600); t->minute = (int)(secs / 60 % 60); t->second = (int)(secs % 60);
    /* Zeller-style weekday (0 = Sunday) */
    int y = t->year, m = t->month, d = t->day;
    if (m < 3) { m += 12; y--; }
    int k = y % 100, j = y / 100;
    int h = (d + 13 * (m + 1) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
    t->weekday = (h + 6) % 7;
}

/* ------------------------------------------------------------ clipboard */
static char *clip;
void clipboard_set(const char *text) { free(clip); clip = strdup(text ? text : ""); }
const char *clipboard_get(void) { return clip ? clip : ""; }

/* ------------------------------------------------------------ console output */
void kprint(const char *fmt, ...) {
    char buf[512]; va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    CHAR16 w[512]; int i = 0;
    for (const char *p = buf; *p && i < 510; p++) { if (*p == '\n') w[i++] = '\r'; w[i++] = (uint8_t)*p; }
    w[i] = 0;
    gST->ConOut->OutputString(gST->ConOut, w);
}

void panic(const char *msg) {
    kprint("\nGOS kernel panic: %s\n", msg);
    for (;;) gBS->Stall(1000000);
}
