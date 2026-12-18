/*
 * gfx.h - 软件帧缓冲与基本绘图原语
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "hw_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* RGB565 帧缓冲，尺寸 LCD_H_RES * LCD_V_RES */
extern uint16_t *g_fb;

#define RGB565(r, g, b) ((((uint16_t)(r) & 0xF8) << 8) | (((uint16_t)(g) & 0xFC) << 3) | ((uint16_t)(b) >> 3))

/* 常用颜色 */
#define CLR_BLACK   0x0000
#define CLR_WHITE   0xFFFF
#define CLR_RED     0xF800
#define CLR_GREEN   0x07E0
#define CLR_BLUE    0x001F
#define CLR_YELLOW  0xFFE0
#define CLR_CYAN    0x07FF
#define CLR_MAGENTA 0xF81F

void gfx_init(uint16_t *fb);
void gfx_clear(uint16_t color);
void gfx_pixel(int x, int y, uint16_t c);

void gfx_fill_rect(int x, int y, int w, int h, uint16_t c);
void gfx_fill_round_rect(int x, int y, int w, int h, int r, uint16_t c);
void gfx_fill_circle(int cx, int cy, int r, uint16_t c);
void gfx_fill_ellipse(int cx, int cy, int rx, int ry, uint16_t c);
void gfx_fill_triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c);
void gfx_fill_vgradient(int y0, int y1, uint16_t top, uint16_t bottom);

void gfx_draw_line(int x0, int y0, int x1, int y1, int thickness, uint16_t c);
/* 沿圆弧画一串圆点（用于微笑/眯眼等），角度 0=右, 90=下, 180=左, 270=上 */
void gfx_stamp_arc(int cx, int cy, int r, int ang0, int ang1, int thickness, uint16_t c);

/* 绘制单色精灵：rows 为 h 行 w 列字符串，'#' 画成 scale×scale 的色块，其余透明 */
void gfx_draw_mono_sprite(int x, int y, int scale, int w, int h, const char *const *rows, uint16_t c);

/* 绘制调色板精灵：rows 中字符 '.' 透明，'0'.. 为 palette 下标；每个格子 scale×scale */
void gfx_draw_pal_sprite(int x, int y, int scale, int w, int h, const char *const *rows, const uint16_t *palette);

/* 绘制 RGB565 数组精灵：pixels 为 w×h 的 RGB565 像素（行主序），每个像素画成 scale×scale 色块 */
void gfx_draw_rgb_sprite(int x, int y, int scale, int w, int h, const uint16_t *pixels);

/* 简易 5x7 点阵文本（仅支持 A-Z 0-9 及少量符号） */
void gfx_text(int x, int y, const char *s, int scale, uint16_t c);
void gfx_text_center(int x, int y, const char *s, int scale, uint16_t c);
int  gfx_text_width(const char *s, int scale);

#ifdef __cplusplus
}
#endif
