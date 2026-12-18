/*
 * cat.h - 电子小猫
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 表情 */
typedef enum {
    CAT_EXPR_IDLE = 0,      /* 正常 */
    CAT_EXPR_HAPPY,         /* 开心 */
    CAT_EXPR_SLEEPY,        /* 睡觉 */
    CAT_EXPR_ANGRY,         /* 生气 */
    CAT_EXPR_SURPRISED,     /* 惊讶 */
    CAT_EXPR_SAD,           /* 伤心 */
    CAT_EXPR_COUNT
} cat_expr_t;

/* 初始化小猫状态 */
void cat_init(void);

/* 按键：切换到下一种表情（循环） */
void cat_next_expr(void);

/* 设置基础表情 */
void cat_set_base_expr(cat_expr_t e);

/* 触摸事件：pressed=true 表示按下，坐标在屏幕像素 */
void cat_on_touch(int x, int y, bool pressed);

/* 渲染一帧到 g_fb（需自行调用 lcd_flush 刷新） */
void cat_render(uint32_t now_ms);

#ifdef __cplusplus
}
#endif
