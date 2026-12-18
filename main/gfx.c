/*
 * gfx.c - 软件帧缓冲与基本绘图原语（含简易 5x7 点阵字体）
 */
#include "gfx.h"
#include <string.h>
#include <math.h>

uint16_t *g_fb = NULL;

void gfx_init(uint16_t *fb) { g_fb = fb; }

static inline void put_px(int x, int y, uint16_t c)
{
    if (x < 0 || x >= LCD_H_RES || y < 0 || y >= LCD_V_RES) return;
    g_fb[y * LCD_H_RES + x] = c;
}

void gfx_clear(uint16_t c)
{
    for (int i = 0; i < LCD_H_RES * LCD_V_RES; i++) g_fb[i] = c;
}

void gfx_pixel(int x, int y, uint16_t c) { put_px(x, y, c); }

void gfx_fill_rect(int x, int y, int w, int h, uint16_t c)
{
    if (w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int x1 = (x + w) > LCD_H_RES ? LCD_H_RES : (x + w);
    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > LCD_V_RES ? LCD_V_RES : (y + h);
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            g_fb[yy * LCD_H_RES + xx] = c;
}

void gfx_fill_circle(int cx, int cy, int r, uint16_t c)
{
    if (r <= 0) return;
    for (int y = -r; y <= r; y++) {
        int hw = (int)sqrtf((float)(r * r - y * y));
        gfx_fill_rect(cx - hw, cy + y, hw * 2 + 1, 1, c);
    }
}

void gfx_fill_ellipse(int cx, int cy, int rx, int ry, uint16_t c)
{
    if (rx <= 0 || ry <= 0) return;
    for (int y = -ry; y <= ry; y++) {
        int hw = (int)(rx * sqrtf(1.0f - (float)(y * y) / (float)(ry * ry)));
        gfx_fill_rect(cx - hw, cy + y, hw * 2 + 1, 1, c);
    }
}

static void tri_flat_bottom(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c)
{
    float s1 = (y1 != y0) ? (float)(x1 - x0) / (y1 - y0) : 0.0f;
    float s2 = (y2 != y0) ? (float)(x2 - x0) / (y2 - y0) : 0.0f;
    float cur1 = (float)x0, cur2 = (float)x0;
    for (int y = y0; y <= y1; y++) {
        int a = (int)cur1, b = (int)cur2;
        if (a > b) { int t = a; a = b; b = t; }
        gfx_fill_rect(a, y, b - a + 1, 1, c);
        cur1 += s1; cur2 += s2;
    }
}

static void tri_flat_top(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c)
{
    float s1 = (y2 != y0) ? (float)(x2 - x0) / (y2 - y0) : 0.0f;
    float s2 = (y2 != y1) ? (float)(x2 - x1) / (y2 - y1) : 0.0f;
    float cur1 = (float)x2, cur2 = (float)x2;
    for (int y = y2; y >= y0; y--) {
        int a = (int)cur1, b = (int)cur2;
        if (a > b) { int t = a; a = b; b = t; }
        gfx_fill_rect(a, y, b - a + 1, 1, c);
        cur1 -= s1; cur2 -= s2;
    }
}

void gfx_fill_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c)
{
    /* 按 y 排序 */
    if (y0 > y1) { int t; t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y0 > y2) { int t; t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y1 > y2) { int t; t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }

    if (y0 == y2) {  /* 退化：一条水平线 */
        int xa = (x0 < x1 ? x0 : x1); xa = xa < x2 ? xa : x2;
        int xb = (x0 > x1 ? x0 : x1); xb = xb > x2 ? xb : x2;
        gfx_fill_rect(xa, y0, xb - xa + 1, 1, c);
        return;
    }
    if (y0 == y1) {
        tri_flat_top(x0, y0, x1, y1, x2, y2, c);
    } else if (y1 == y2) {
        tri_flat_bottom(x0, y0, x1, y1, x2, y2, c);
    } else {
        int xi = x0 + (int)((long)(x2 - x0) * (y1 - y0) / (y2 - y0));
        tri_flat_bottom(x0, y0, x1, y1, xi, y1, c);
        tri_flat_top(x1, y1, xi, y1, x2, y2, c);
    }
}

void gfx_draw_line(int x0, int y0, int x1, int y1, int thickness, uint16_t c)
{
    int r = thickness / 2;
    int dx = abs(x1 - x0), dy = abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        gfx_fill_circle(x0, y0, r, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

void gfx_stamp_arc(int cx, int cy, int r, int ang0, int ang1, int thickness, uint16_t c)
{
    if (ang1 < ang0) { int t = ang0; ang0 = ang1; ang1 = t; }
    int th = thickness / 2;
    for (int a = ang0; a <= ang1; a += 2) {
        float rad = (float)a * 3.14159265f / 180.0f;
        int x = cx + (int)(cosf(rad) * r);
        int y = cy + (int)(sinf(rad) * r);
        gfx_fill_circle(x, y, th, c);
    }
}

void gfx_fill_round_rect(int x, int y, int w, int h, int r, uint16_t c)
{
    gfx_fill_rect(x + r, y, w - 2 * r, h, c);
    gfx_fill_rect(x, y + r, w, h - 2 * r, c);
    gfx_fill_circle(x + r, y + r, r, c);
    gfx_fill_circle(x + w - 1 - r, y + r, r, c);
    gfx_fill_circle(x + r, y + h - 1 - r, r, c);
    gfx_fill_circle(x + w - 1 - r, y + h - 1 - r, r, c);
}

void gfx_draw_mono_sprite(int x, int y, int scale, int w, int h, const char *const *rows, uint16_t c)
{
    for (int r = 0; r < h; r++) {
        const char *row = rows[r];
        for (int cc = 0; cc < w; cc++) {
            if (row[cc] == '#') {
                gfx_fill_rect(x + cc * scale, y + r * scale, scale, scale, c);
            }
        }
    }
}

void gfx_draw_pal_sprite(int x, int y, int scale, int w, int h, const char *const *rows, const uint16_t *palette)
{
    for (int r = 0; r < h; r++) {
        const char *row = rows[r];
        for (int cc = 0; cc < w; cc++) {
            char ch = row[cc];
            if (ch == '.') continue;
            gfx_fill_rect(x + cc * scale, y + r * scale, scale, scale, palette[ch - '0']);
        }
    }
}

void gfx_draw_rgb_sprite(int x, int y, int scale, int w, int h, const uint16_t *pixels)
{
    for (int r = 0; r < h; r++) {
        for (int cc = 0; cc < w; cc++) {
            gfx_fill_rect(x + cc * scale, y + r * scale, scale, scale, pixels[r * w + cc]);
        }
    }
}

static inline uint16_t lerp565(uint16_t a, uint16_t b, int f, int n)
{
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    int r = ar + ((br - ar) * f) / n;
    int g = ag + ((bg - ag) * f) / n;
    int bl = ab + ((bb - ab) * f) / n;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

void gfx_fill_vgradient(int y0, int y1, uint16_t top, uint16_t bottom)
{
    if (y1 <= y0) return;
    for (int y = y0; y < y1; y++) {
        gfx_fill_rect(0, y, LCD_H_RES, 1, lerp565(top, bottom, y - y0, y1 - y0 - 1));
    }
}

/* ================= 5x7 点阵字体 =================
 * 每个字符 7 行，每行低 5 位表示 5 列像素（bit4..bit0 = 左..右）
 */
static const uint8_t font5x7[48][7] = {
    /* 0-25: A-Z */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* A */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* B */
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* C */
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, /* D */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* E */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* F */
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* G */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* H */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* I */
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, /* J */
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* K */
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* L */
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* M */
    {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, /* N */
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* O */
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* P */
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* Q */
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* R */
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* S */
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* T */
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* U */
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* V */
    {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}, /* W */
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* X */
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* Y */
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* Z */
    /* 26-35: 0-9 */
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, /* 2 */
    {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* 9 */
    /* 36: space  37:'-'  38:'.'  39:'!'  40:':'  41:'/'  42:'_'  43:'?'  44:'<'  45:'>'  46:'='  47:'~' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C},
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04},
    {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00},
    {0x01,0x02,0x02,0x04,0x08,0x08,0x10},
    {0x00,0x00,0x00,0x00,0x00,0x00,0x1F},
    {0x0E,0x11,0x01,0x02,0x04,0x00,0x04},
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02},
    {0x08,0x04,0x02,0x01,0x02,0x04,0x08},
    {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00},
    {0x08,0x15,0x02,0x00,0x00,0x00,0x00},
};

static const uint8_t *glyph(char c)
{
    if (c >= 'A' && c <= 'Z') return font5x7[c - 'A'];
    if (c >= '0' && c <= '9') return font5x7[26 + (c - '0')];
    switch (c) {
        case ' ': return font5x7[36];
        case '-': return font5x7[37];
        case '.': return font5x7[38];
        case '!': return font5x7[39];
        case ':': return font5x7[40];
        case '/': return font5x7[41];
        case '_': return font5x7[42];
        case '?': return font5x7[43];
        case '<': return font5x7[44];
        case '>': return font5x7[45];
        case '=': return font5x7[46];
        case '~': return font5x7[47];
        default:  return font5x7[36]; /* 空格 */
    }
}

void gfx_text(int x, int y, const char *s, int scale, uint16_t c)
{
    int px = x, py = y;
    while (*s) {
        if (*s == '\n') { px = x; py += 8 * scale; s++; continue; }
        const uint8_t *g = glyph(*s);
        for (int row = 0; row < 7; row++) {
            uint8_t bits = g[row];
            for (int col = 0; col < 5; col++) {
                if (bits & (1 << (4 - col)))
                    gfx_fill_rect(px + col * scale, py + row * scale, scale, scale, c);
            }
        }
        px += 6 * scale;
        s++;
    }
}

int gfx_text_width(const char *s, int scale)
{
    int n = 0;
    while (*s) { if (*s != '\n') n++; s++; }
    return n * 6 * scale;
}

void gfx_text_center(int x, int y, const char *s, int scale, uint16_t c)
{
    gfx_text(x - gfx_text_width(s, scale) / 2, y, s, scale, c);
}
