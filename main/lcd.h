/*
 * lcd.h - ILI9341 LCD 驱动
 */
#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化 SPI 总线 + ILI9341 面板 + 背光 */
esp_err_t lcd_init(void);

/* 将整个帧缓冲 g_fb 刷新到屏幕 */
void lcd_flush(void);

#ifdef __cplusplus
}
#endif
