#include <stdlib.h>
#include <string.h>
#include "badge/badge.h"
#include "badge/font8x8_basic.h"
#include "clock_draw.h"

clock_rect_t clock_fit(clock_rect_t area)
{
    int w = area.h * W / H;
    if (w > area.w) w = area.w;
    int h = w * H / W;
    return (clock_rect_t){area.x + (area.w - w) / 2, area.y + (area.h - h) / 2, w, h};
}

void clock_fill(clock_rect_t r, int x, int y, int w, int h, bool ink)
{
    if (w <= 0 || h <= 0 || x >= W || y >= H || x + w <= 0 || y + h <= 0) return;
    int right = x + w < W ? x + w : W, bottom = y + h < H ? y + h : H;
    int x0 = r.x + (x > 0 ? x : 0) * r.w / W, y0 = r.y + (y > 0 ? y : 0) * r.h / H;
    int x1 = r.x + right * r.w / W, y1 = r.y + bottom * r.h / H;
    if (x1 > x0 && y1 > y0) box(x0, y0, x1 - x0, y1 - y0, ink);
    // Keep thin ticks at preview scale without painting beyond the viewport.
    else if (r.w && r.h && x0 < r.x + r.w && y0 < r.y + r.h)
        box(x0, y0, x1 > x0 ? x1 - x0 : 1, y1 > y0 ? y1 - y0 : 1, ink);
}

void clock_line(clock_rect_t r, int x0, int y0, int x1, int y1, int weight, bool ink)
{
    if (y0 == y1) {
        int x = x0 < x1 ? x0 : x1;
        clock_fill(r, x, y0 - weight / 2, abs(x1 - x0) + 1, weight, ink);
        return;
    }
    if (x0 == x1) {
        int y = y0 < y1 ? y0 : y1;
        clock_fill(r, x0 - weight / 2, y, weight, abs(y1 - y0) + 1, ink);
        return;
    }
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    for (int err = dx + dy;;) {
        clock_fill(r, x0 - weight / 2, y0 - weight / 2, weight, weight, ink);
        if (x0 == x1 && y0 == y1) return;
        int e = err * 2;
        if (e >= dy) err += dy, x0 += sx;
        if (e <= dx) err += dx, y0 += sy;
    }
}

void clock_outline(clock_rect_t r, int x, int y, int w, int h, int weight, bool ink)
{
    clock_fill(r, x, y, w, weight, ink);
    clock_fill(r, x, y + h - weight, w, weight, ink);
    clock_fill(r, x, y, weight, h, ink);
    clock_fill(r, x + w - weight, y, weight, h, ink);
}

void clock_invert(clock_rect_t r, int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0 || x >= W || y >= H || x + w <= 0 || y + h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;
    int x0 = r.x + x * r.w / W, y0 = r.y + y * r.h / H;
    int x1 = r.x + (x + w) * r.w / W, y1 = r.y + (y + h) * r.h / H;
    for (int row = y0; row < y1; row++)
        for (int col = x0; col < x1; col++)
            fb[row * (W / 8) + col / 8] ^= 0x80u >> (col % 8);
}

void clock_label(clock_rect_t r, const char *s, int x, int y, int size, int align, bool ink)
{
    int width = (int)strlen(s) * size;
    if (align == CLOCK_CENTER) x -= width / 2;
    if (align == CLOCK_END) x -= width;
    for (; *s; s++, x += size) {
        const unsigned char *glyph = font8x8_basic[(unsigned char)*s < 128 ? (unsigned char)*s : '?'];
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8;) {
                int first = col;
                while (col < 8 && (glyph[row] & (1u << col))) col++;
                if (col > first) {
                    int dx = x + first * size / 8, dy = y + row * size / 8;
                    int dw = x + col * size / 8 - dx, dh = y + (row + 1) * size / 8 - dy;
                    clock_fill(r, dx, dy, dw, dh, ink);
                } else col++;
            }
        }
    }
}
