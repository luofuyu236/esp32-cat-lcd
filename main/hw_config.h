/*
 * hw_config.h - 硬件接线配置
 *
 * 这是一套默认接线（基于常见 ESP32-S3 DevKitC + 2.4寸 ILI9341 屏 + XPT2046 电阻触摸）。
 * 如果你的实际接线不同，只需修改本文件中的引脚即可，无需改动其它代码。
 */
#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"

/* ========== 屏幕参数 ========== */
#define LCD_H_RES           240   /* 屏幕宽（像素） */
#define LCD_V_RES           320   /* 屏幕高（像素） */
#define LCD_PIXEL_CLOCK_HZ  (40 * 1000 * 1000)   /* SPI 时钟，ILI9341 一般可到 40MHz */
#define LCD_SPI_HOST        SPI2_HOST

/* ========== LCD (ILI9341) 引脚 ========== */
#define PIN_LCD_SCLK    GPIO_NUM_12
#define PIN_LCD_MOSI    GPIO_NUM_11
#define PIN_LCD_MISO    GPIO_NUM_13   /* 仅供 XPT2046 触摸读取，LCD 本身是只写 */
#define PIN_LCD_CS      GPIO_NUM_10
#define PIN_LCD_DC      GPIO_NUM_9
#define PIN_LCD_RST     GPIO_NUM_14
#define PIN_LCD_BL      GPIO_NUM_46   /* 背光（若模块背光已接 VCC，可不用此脚） */

/* ========== 触摸 (XPT2046，与 LCD 共用 SPI 总线，独立片选) ========== */
#define PIN_TOUCH_CS    GPIO_NUM_8

/* ========== 按键（低电平有效，默认接 GPIO4） ========== */
#define PIN_BTN         GPIO_NUM_4

/* ========== 屏幕方向/颜色调节 ========== */
/* 若画面方向不对或颜色反了，修改这几项 */
#define LCD_INVERT_COLOR 0    /* 本屏不需要反相：1=反相(白显黑/颜色互补)，0=正常 */
#define LCD_SWAP_XY      0    /* 横竖屏颠倒改成 1 */
#define LCD_MIRROR_X     1    /* 左右镜像改成 1 */
#define LCD_MIRROR_Y     0    /* 上下颠倒改成 1 */
