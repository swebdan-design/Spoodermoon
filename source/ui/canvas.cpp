#include <nds.h>
#include <string.h>
#include "ui/ui.h"
void Canvas::plot(int x, int y, int c) {
    if ((unsigned)x > 255 || (unsigned)y > 191) return;
    if (!tiled) px[y * 256 + x] = c;
    else { u8& b = px[((y >> 3) * 32 + (x >> 3)) * 32 + (y & 7) * 4 + ((x & 7) >> 1)]; b = x & 1 ? (b & 15) | c << 4 : (b & 240) | c; }
}
static inline void dirty(Canvas& c, int a, int b) { if (a < c.y0) c.y0 = a; if (b > c.y1) c.y1 = b; }
void Canvas::fill(int x, int y, int w, int h, int c) {
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > 256) w = 256 - x; if (y + h > 192) h = 192 - y; if (w <= 0 || h <= 0) return;
    dirty(*this, y, y + h);
    if (!tiled) { for (int j = y; j < y + h; j++) memset(px + j * 256 + x, c, w); return; }
    if (!(x & 7) && !(w & 7)) { u32 v = c * 0x11111111u; for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i += 8) *(u32*)&px[((j >> 3) * 32 + (i >> 3)) * 32 + (j & 7) * 4] = v; return; }
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) plot(i, j, c);
}
void Canvas::box(int x, int y, int w, int h, int f, int edge, int shadow) {
    fill(x + 3, y + 3, w, h, shadow); fill(x + 1, y, w - 2, h, edge); fill(x, y + 1, w, h - 2, edge); fill(x + 2, y + 2, w - 4, h - 4, f);
    for (int k = 0; k < 4; k++) plot(k & 1 ? x + w - 3 : x + 2, k & 2 ? y + h - 3 : y + 2, edge);
}
int textWidth(const Font& f, const char* s) { int w = 0; for (; *s; s++) if (*s >= 32) w += f.w[*s - 32] - f.overlap; return w + f.overlap; }
int Canvas::text(const Font& f, int x, int y, const char* s, int col, int ol) {
    dirty(*this, tmax(y, 0), tmin(y + f.h, 192));
    for (; *s; s++) {
        int c = *s - 32; if (c < 0 || c > 94) continue; int w = f.w[c]; const u8* q = f.px + f.off[c];
        for (int j = 0; j < f.h; j++) for (int i = 0; i < w; i++) { int v = *q++; if (v) { if (v == 1 && !tiled && (unsigned)(x + i) < 256 && (unsigned)(y + j) < 192 && px[(y + j) * 256 + x + i] == col) continue; plot(x + i, y + j, v == 2 ? col : ol); } }
        x += w - f.overlap;
    }
    return x + f.overlap;
}
void Canvas::textC(const Font& f, int cx, int y, const char* s, int c, int o) { text(f, cx - textWidth(f, s) / 2, y, s, c, o); }
int Canvas::textWrapped(const Font& f, int x, int y, int w, const char* s, int c, int o, bool centre) {
    char line[80];
    while (*s) {
        int n = 0, last = 0; line[0] = 0;
        for (;;) {                                       // take words while they fit
            int k = last; while (s[k] == ' ') k++; while (s[k] && s[k] != ' ' && s[k] != '\n') k++;
            if (k > 78) k = 78;
            memcpy(line, s, k); line[k] = 0;
            if (textWidth(f, line) > w && last) break;
            last = k; if (!s[k] || s[k] == '\n' || k == 78) break;
        }
        n = last; memcpy(line, s, n); line[n] = 0;
        if (centre) textC(f, x + w / 2, y, line, c, o); else text(f, x, y, line, c, o);
        s += n; while (*s == ' ' || *s == '\n') s++;
        y += f.h + (f.overlap ? 0 : 2);
    }
    return y;
}
