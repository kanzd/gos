/*
 * GOS kernel - freestanding C runtime: strings, formatting, math, UTF-8.
 */
#include "kernel.h"

int _fltused = 0;

void *memset(void *d, int c, size_t n) {
    uint8_t *p = d;
    while (n && ((uintptr_t)p & 7)) { *p++ = (uint8_t)c; n--; }
    uint64_t v = (uint8_t)c; v |= v << 8; v |= v << 16; v |= v << 32;
    while (n >= 8) { *(uint64_t *)p = v; p += 8; n -= 8; }
    while (n--) *p++ = (uint8_t)c;
    return d;
}

void *memcpy(void *d, const void *s, size_t n) {
    uint8_t *dp = d; const uint8_t *sp = s;
    while (n >= 8) { *(uint64_t *)dp = *(const uint64_t *)sp; dp += 8; sp += 8; n -= 8; }
    while (n--) *dp++ = *sp++;
    return d;
}

void *memmove(void *d, const void *s, size_t n) {
    uint8_t *dp = d; const uint8_t *sp = s;
    if (dp == sp || n == 0) return d;
    if (dp < sp || dp >= sp + n) return memcpy(d, s, n);
    dp += n; sp += n;
    while (n--) *--dp = *--sp;
    return d;
}

int memcmp(const void *a, const void *b, size_t n) {
    const uint8_t *x = a, *y = b;
    for (size_t i = 0; i < n; i++) if (x[i] != y[i]) return x[i] - y[i];
    return 0;
}

size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (uint8_t)*a - (uint8_t)*b; }
int strncmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) { if (a[i] != b[i] || !a[i]) return (uint8_t)a[i] - (uint8_t)b[i]; }
    return 0;
}
int tolower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
int toupper(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
int isalnum(int c) { return isdigit(c) || isalpha(c); }
int isspace(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }
int strcasecmp(const char *a, const char *b) {
    while (*a && tolower(*a) == tolower(*b)) { a++; b++; }
    return tolower((uint8_t)*a) - tolower((uint8_t)*b);
}
int strncasecmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int x = tolower((uint8_t)a[i]), y = tolower((uint8_t)b[i]);
        if (x != y || !x) return x - y;
    }
    return 0;
}
char *strcpy(char *d, const char *s) { char *r = d; while ((*d++ = *s++)); return r; }
size_t strlcpy(char *d, const char *s, size_t n) {
    size_t l = strlen(s);
    if (n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; }
    return l;
}
size_t strlcat(char *d, const char *s, size_t n) {
    size_t l = strlen(d);
    if (l >= n) return l + strlen(s);
    return l + strlcpy(d + l, s, n - l);
}
char *strchr(const char *s, int c) { for (; *s; s++) if (*s == (char)c) return (char *)s; return c ? 0 : (char *)s; }
char *strrchr(const char *s, int c) { const char *r = 0; for (; *s; s++) if (*s == (char)c) r = s; return (char *)r; }
char *strstr(const char *h, const char *n) {
    size_t l = strlen(n); if (!l) return (char *)h;
    for (; *h; h++) if (*h == *n && !strncmp(h, n, l)) return (char *)h;
    return 0;
}
char *strcasestr_(const char *h, const char *n) {
    size_t l = strlen(n); if (!l) return (char *)h;
    for (; *h; h++) if (!strncasecmp(h, n, l)) return (char *)h;
    return 0;
}
char *strdup(const char *s) { size_t l = strlen(s); char *d = malloc(l + 1); if (d) memcpy(d, s, l + 1); return d; }
char *strndup(const char *s, size_t n) {
    size_t l = 0; while (l < n && s[l]) l++;
    char *d = malloc(l + 1); if (d) { memcpy(d, s, l); d[l] = 0; } return d;
}
int atoi(const char *s) { return (int)strtol(s, 0, 10); }

long strtol(const char *s, char **end, int base) {
    while (isspace(*s)) s++;
    int neg = 0; if (*s == '-') { neg = 1; s++; } else if (*s == '+') s++;
    if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { s += 2; base = 16; }
    if (base == 0) base = 10;
    long v = 0;
    for (;; s++) {
        int d;
        if (isdigit(*s)) d = *s - '0';
        else if (*s >= 'a' && *s <= 'z') d = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'Z') d = *s - 'A' + 10;
        else break;
        if (d >= base) break;
        v = v * base + d;
    }
    if (end) *end = (char *)s;
    return neg ? -v : v;
}

double strtod(const char *s, char **end) {
    const char *p = s;
    while (isspace(*p)) p++;
    int neg = 0; if (*p == '-') { neg = 1; p++; } else if (*p == '+') p++;
    double v = 0; int any = 0;
    while (isdigit(*p)) { v = v * 10 + (*p - '0'); p++; any = 1; }
    if (*p == '.') {
        p++; double f = 0.1;
        while (isdigit(*p)) { v += (*p - '0') * f; f *= 0.1; p++; any = 1; }
    }
    if (any && (*p == 'e' || *p == 'E')) {
        const char *q = p + 1; int en = 0, e = 0;
        if (*q == '-') { en = 1; q++; } else if (*q == '+') q++;
        if (isdigit(*q)) {
            while (isdigit(*q)) { e = e * 10 + (*q - '0'); q++; }
            v *= pow(10.0, en ? -e : e); p = q;
        }
    }
    if (end) *end = (char *)(any ? p : s);
    return neg ? -v : v;
}

/* ------------------------------------------------------------- printf */
static void out_c(char *b, size_t n, size_t *pos, char c) { if (*pos + 1 < n) b[*pos] = c; (*pos)++; }

static void out_num(char *b, size_t n, size_t *pos, unsigned long long v, int base, int upper,
                    int neg, int width, int zero, int left, int plus) {
    char tmp[32]; int l = 0;
    const char *dg = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (!v) tmp[l++] = '0';
    while (v) { tmp[l++] = dg[v % base]; v /= base; }
    int sign = neg || plus;
    int pad = width - l - sign;
    if (!left && !zero) while (pad-- > 0) out_c(b, n, pos, ' ');
    if (neg) out_c(b, n, pos, '-'); else if (plus) out_c(b, n, pos, '+');
    if (!left && zero) while (pad-- > 0) out_c(b, n, pos, '0');
    while (l) out_c(b, n, pos, tmp[--l]);
    if (left) while (pad-- > 0) out_c(b, n, pos, ' ');
}

int vsnprintf(char *b, size_t n, const char *f, va_list ap) {
    size_t pos = 0;
    for (; *f; f++) {
        if (*f != '%') { out_c(b, n, &pos, *f); continue; }
        f++;
        int left = 0, zero = 0, plus = 0, width = 0, prec = -1, lng = 0;
        for (;; f++) {
            if (*f == '-') left = 1; else if (*f == '0') zero = 1; else if (*f == '+') plus = 1; else break;
        }
        if (*f == '*') { width = va_arg(ap, int); f++; }
        else while (isdigit(*f)) width = width * 10 + (*f++ - '0');
        if (*f == '.') {
            f++; prec = 0;
            if (*f == '*') { prec = va_arg(ap, int); f++; }
            else while (isdigit(*f)) prec = prec * 10 + (*f++ - '0');
        }
        while (*f == 'l' || *f == 'z' || *f == 'h') { if (*f != 'h') lng++; f++; }
        switch (*f) {
        case 'd': case 'i': {
            long long v = lng ? va_arg(ap, long long) : va_arg(ap, int);
            out_num(b, n, &pos, v < 0 ? -(unsigned long long)v : (unsigned long long)v, 10, 0, v < 0, width, zero, left, plus);
            break;
        }
        case 'u': { unsigned long long v = lng ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned);
            out_num(b, n, &pos, v, 10, 0, 0, width, zero, left, 0); break; }
        case 'x': case 'X': { unsigned long long v = lng ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned);
            out_num(b, n, &pos, v, 16, *f == 'X', 0, width, zero, left, 0); break; }
        case 'p': out_c(b, n, &pos, '0'); out_c(b, n, &pos, 'x');
            out_num(b, n, &pos, (uintptr_t)va_arg(ap, void *), 16, 0, 0, 0, 0, 0, 0); break;
        case 'c': out_c(b, n, &pos, (char)va_arg(ap, int)); break;
        case 's': {
            const char *s = va_arg(ap, const char *); if (!s) s = "(null)";
            int l = (int)strlen(s); if (prec >= 0 && l > prec) l = prec;
            int pad = width - l;
            if (!left) while (pad-- > 0) out_c(b, n, &pos, ' ');
            for (int i = 0; i < l; i++) out_c(b, n, &pos, s[i]);
            if (left) while (pad-- > 0) out_c(b, n, &pos, ' ');
            break;
        }
        case 'f': case 'g': {
            double v = va_arg(ap, double);
            int g = *f == 'g';
            if (prec < 0) prec = 6;
            if (v != v) { out_c(b, n, &pos, 'N'); out_c(b, n, &pos, 'a'); out_c(b, n, &pos, 'N'); break; }
            int neg = v < 0; if (neg) v = -v;
            if (v > 1e18) { /* too large: rough exponent form */
                int e = 0; while (v >= 10) { v /= 10; e++; }
                char t[48]; int tl = snprintf(t, sizeof t, "%s%.*fe+%d", neg ? "-" : "", prec > 6 ? 6 : prec, v, e);
                for (int i = 0; i < tl; i++) out_c(b, n, &pos, t[i]);
                break;
            }
            double r = 0.5; for (int i = 0; i < prec; i++) r /= 10; v += r;
            unsigned long long ip = (unsigned long long)v; double fp = v - (double)ip;
            char digs[32]; int dl = 0;
            for (int i = 0; i < prec; i++) { fp *= 10; int d = (int)fp; digs[dl++] = '0' + d; fp -= d; }
            if (g) { while (dl > 0 && digs[dl - 1] == '0') dl--; }
            int len = 0; { unsigned long long t = ip; do { len++; t /= 10; } while (t); }
            int total = len + (dl ? dl + 1 : 0) + (neg || plus);
            if (!left && !zero) for (int i = total; i < width; i++) out_c(b, n, &pos, ' ');
            if (neg) out_c(b, n, &pos, '-'); else if (plus) out_c(b, n, &pos, '+');
            if (!left && zero) for (int i = total; i < width; i++) out_c(b, n, &pos, '0');
            out_num(b, n, &pos, ip, 10, 0, 0, 0, 0, 0, 0);
            if (dl) { out_c(b, n, &pos, '.'); for (int i = 0; i < dl; i++) out_c(b, n, &pos, digs[i]); }
            if (left) for (int i = total; i < width; i++) out_c(b, n, &pos, ' ');
            break;
        }
        case '%': out_c(b, n, &pos, '%'); break;
        default: out_c(b, n, &pos, '%'); if (*f) out_c(b, n, &pos, *f); else f--; break;
        }
    }
    if (n) b[pos < n ? pos : n - 1] = 0;
    return (int)pos;
}

int snprintf(char *b, size_t n, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); int r = vsnprintf(b, n, fmt, ap); va_end(ap); return r;
}

/* ------------------------------------------------------------- qsort (shell sort, stable enough) */
static void swap_bytes(uint8_t *a, uint8_t *b, size_t sz) { while (sz--) { uint8_t t = *a; *a++ = *b; *b++ = t; } }
void qsort(void *base, size_t n, size_t sz, int (*cmp)(const void *, const void *)) {
    uint8_t *b = base;
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0 && cmp(b + (j - 1) * sz, b + j * sz) > 0; j--)
            swap_bytes(b + (j - 1) * sz, b + j * sz, sz);
}

/* ------------------------------------------------------------- UTF-8 */
int utf8_decode(const char *s, uint32_t *cp) {
    const uint8_t *u = (const uint8_t *)s;
    if (u[0] < 0x80) { *cp = u[0]; return 1; }
    if ((u[0] & 0xE0) == 0xC0 && (u[1] & 0xC0) == 0x80) { *cp = ((u[0] & 0x1F) << 6) | (u[1] & 0x3F); return 2; }
    if ((u[0] & 0xF0) == 0xE0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80) {
        *cp = ((u[0] & 0x0F) << 12) | ((u[1] & 0x3F) << 6) | (u[2] & 0x3F); return 3; }
    if ((u[0] & 0xF8) == 0xF0 && (u[1] & 0xC0) == 0x80 && (u[2] & 0xC0) == 0x80 && (u[3] & 0xC0) == 0x80) {
        *cp = ((u[0] & 0x07) << 18) | ((u[1] & 0x3F) << 12) | ((u[2] & 0x3F) << 6) | (u[3] & 0x3F); return 4; }
    *cp = 0xFFFD; return 1;
}
int utf8_encode(uint32_t cp, char *o) {
    if (cp < 0x80) { o[0] = (char)cp; return 1; }
    if (cp < 0x800) { o[0] = (char)(0xC0 | (cp >> 6)); o[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
    if (cp < 0x10000) { o[0] = (char)(0xE0 | (cp >> 12)); o[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); o[2] = (char)(0x80 | (cp & 0x3F)); return 3; }
    o[0] = (char)(0xF0 | (cp >> 18)); o[1] = (char)(0x80 | ((cp >> 12) & 0x3F)); o[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); o[3] = (char)(0x80 | (cp & 0x3F)); return 4;
}
int utf8_prev(const char *s, int pos) {
    if (pos <= 0) return 0;
    pos--;
    while (pos > 0 && ((uint8_t)s[pos] & 0xC0) == 0x80) pos--;
    return pos;
}

/* ------------------------------------------------------------- math */
double fabs(double x) { return x < 0 ? -x : x; }
double sqrt(double x) { return __builtin_sqrt(x); }
double floor(double x) {
    if (x >= 9.0e15 || x <= -9.0e15 || x != x) return x;
    long long i = (long long)x;
    double d = (double)i;
    return (d > x) ? d - 1 : d;
}
double ceil(double x) { double f = floor(x); return f == x ? f : f + 1; }
double round(double x) { return x < 0 ? -floor(-x + 0.5) : floor(x + 0.5); }
double fmod(double x, double y) { if (y == 0) return 0; double q = x / y; q = q < 0 ? ceil(q) : floor(q); return x - q * y; }

double exp(double x) {
    if (x > 700) return 1e300;
    if (x < -700) return 0;
    /* exp(x) = 2^k * exp(r), |r| <= ln2/2 */
    double k = floor(x / 0.69314718055994530942 + 0.5);
    double r = x - k * 0.69314718055994530942;
    double term = 1, sum = 1;
    for (int i = 1; i < 20; i++) { term *= r / i; sum += term; }
    long long ki = (long long)k;
    union { double d; uint64_t u; } u; u.u = (uint64_t)(ki + 1023) << 52;
    return sum * u.d;
}

double log(double x) {
    if (x <= 0) return -1e300;
    union { double d; uint64_t u; } u; u.d = x;
    int e = (int)((u.u >> 52) & 0x7FF) - 1023;
    u.u = (u.u & 0x000FFFFFFFFFFFFFULL) | 0x3FF0000000000000ULL; /* m in [1,2) */
    double m = u.d;
    if (m > 1.41421356) { m /= 2; e++; }
    double t = (m - 1) / (m + 1), t2 = t * t, s = 0, p = t;
    for (int i = 1; i < 40; i += 2) { s += p / i; p *= t2; }
    return 2 * s + e * 0.69314718055994530942;
}

double pow(double x, double y) {
    if (y == 0) return 1;
    if (x == 0) return 0;
    if (y == floor(y) && fabs(y) < 1e9) {
        long long n = (long long)y; int neg = n < 0; if (neg) n = -n;
        double r = 1, b = x;
        while (n) { if (n & 1) r *= b; b *= b; n >>= 1; }
        return neg ? 1 / r : r;
    }
    if (x < 0) return 0;
    return exp(y * log(x));
}

#define PI_D 3.14159265358979323846
double sin(double x) {
    x = fmod(x, 2 * PI_D);
    if (x > PI_D) x -= 2 * PI_D; else if (x < -PI_D) x += 2 * PI_D;
    double t = x, s = x, x2 = x * x;
    for (int i = 1; i < 12; i++) { t *= -x2 / ((2 * i) * (2 * i + 1)); s += t; }
    return s;
}
double cos(double x) { return sin(x + PI_D / 2); }

static double atan_(double x) {
    int inv = 0, neg = 0;
    if (x < 0) { x = -x; neg = 1; }
    if (x > 1) { x = 1 / x; inv = 1; }
    /* reduce further: atan(x) = 2*atan(x/(1+sqrt(1+x^2))) */
    double xr = x / (1 + sqrt(1 + x * x));
    double s = 0, p = xr, x2 = xr * xr;
    for (int i = 0; i < 30; i++) { s += ((i & 1) ? -p : p) / (2 * i + 1); p *= x2; }
    s *= 2;
    if (inv) s = PI_D / 2 - s;
    return neg ? -s : s;
}
double acos(double x) {
    if (x >= 1) return 0;
    if (x <= -1) return PI_D;
    return PI_D / 2 - atan_(x / sqrt(1 - x * x));
}
