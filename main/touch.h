/*
 * touch.h - XPT2046 电阻触摸驱动
 */
#pragma once

#include "esp_err.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化触摸控制器（需在 LCD 初始化之后调用） */
esp_err_t touch_init(void);

/* 读取触摸；返回 true 表示有触摸，坐标已映射到屏幕像素 (0..LCD_H_RES-1, 0..LCD_V_RES-1) */
bool touch_read(int *x, int *y);

/* 若尚未校准（NVS 无记录），在屏上运行两点校准 */
void touch_calibrate_if_needed(void);

#ifdef __cplusplus
}
#endif
