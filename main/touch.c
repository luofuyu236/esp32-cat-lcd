/*
 * touch.c - XPT2046 电阻触摸驱动 + 两点校准（校准参数存 NVS）
 */
#include "touch.h"
#include "hw_config.h"
#include "gfx.h"
#include "lcd.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_touch.h"
#include "esp_lcd_touch_xpt2046.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "touch";
static esp_lcd_touch_handle_t s_tp = NULL;

/* 校准：驱动输出的坐标(0..x_max, 0..y_max) 到屏幕像素的线性映射 */
/* 两个参考点：左上 (CAL_X0, CAL_Y0)，右下 (CAL_X1, CAL_Y1) */
#define CAL_X0   40
#define CAL_Y0   60
#define CAL_X1   200
#define CAL_Y1   260

typedef struct {
    int32_t ax, ay;   /* 左上参考点对应的驱动原始坐标 */
    int32_t bx, by;   /* 右下参考点对应的驱动原始坐标 */
} calib_t;

static calib_t s_calib = { -1, -1, -1, -1 };

/* ---------- NVS 存取 ---------- */
static void calib_load(void)
{
    nvs_handle_t h;
    if (nvs_open("touch", NVS_READONLY, &h) == ESP_OK) {
        size_t sz = sizeof(s_calib);
        if (nvs_get_blob(h, "calib", &s_calib, &sz) != ESP_OK) {
            s_calib.ax = -1;   /* 未校准 */
        }
        nvs_close(h);
    }
}

static void calib_save(void)
{
    nvs_handle_t h;
    if (nvs_open("touch", NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_blob(h, "calib", &s_calib, sizeof(s_calib));
        nvs_commit(h);
        nvs_close(h);
    }
}

/* ---------- 驱动 ---------- */
static bool touch_read_raw(int *x, int *y)
{
    /* 关键：必须先调用 read_data 让驱动读取芯片、填充内部缓存，get_data 才有数据 */
    esp_err_t rd = esp_lcd_touch_read_data(s_tp);
    if (rd != ESP_OK) {
        ESP_LOGE(TAG, "touch read_data error: %s", esp_err_to_name(rd));
        return false;
    }

    esp_lcd_touch_point_data_t pts[1];
    uint8_t n = 0;
    esp_err_t err = esp_lcd_touch_get_data(s_tp, pts, &n, 1);
    if (err != ESP_OK) {
        static int64_t last_log = 0;
        int64_t now = esp_timer_get_time();
        if (now - last_log > 1000000) {
            last_log = now;
            ESP_LOGE(TAG, "touch get_data error: %s", esp_err_to_name(err));
        }
        return false;
    }
    if (n == 0) {
        return false;
    }
    *x = pts[0].x;
    *y = pts[0].y;
    return true;
}

esp_err_t touch_init(void)
{
    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_io_spi_config_t io_cfg = ESP_LCD_TOUCH_IO_SPI_XPT2046_CONFIG(PIN_TOUCH_CS);
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_cfg, &io),
                        TAG, "touch panel IO fail");

    esp_lcd_touch_config_t tp_cfg = {
        .x_max = LCD_H_RES,
        .y_max = LCD_V_RES,
        .rst_gpio_num = -1,
        .int_gpio_num = GPIO_NUM_NC,
        .levels = { .reset = 0, .interrupt = 0 },
        .flags  = { .swap_xy = 0, .mirror_x = 0, .mirror_y = 0 },
    };
    ESP_RETURN_ON_ERROR(esp_lcd_touch_new_spi_xpt2046(io, &tp_cfg, &s_tp), TAG, "new XPT2046 fail");

    calib_load();
    ESP_LOGI(TAG, "XPT2046 touch ready, calibrated=%d", s_calib.ax >= 0);
    return ESP_OK;
}

bool touch_read(int *x, int *y)
{
    int rx, ry;
    if (!touch_read_raw(&rx, &ry)) return false;

    if (s_calib.ax >= 0 && s_calib.bx > s_calib.ax) {
        *x = CAL_X0 + (int)((long)(rx - s_calib.ax) * (CAL_X1 - CAL_X0) / (s_calib.bx - s_calib.ax));
        *y = CAL_Y0 + (int)((long)(ry - s_calib.ay) * (CAL_Y1 - CAL_Y0) / (s_calib.by - s_calib.ay));
    } else {
        *x = rx;
        *y = ry;
    }
    if (*x < 0) *x = 0;
    if (*x >= LCD_H_RES) *x = LCD_H_RES - 1;
    if (*y < 0) *y = 0;
    if (*y >= LCD_V_RES) *y = LCD_V_RES - 1;
    return true;
}

/* ---------- 校准界面 ---------- */
static void draw_cross(int cx, int cy, uint16_t c)
{
    gfx_draw_line(cx - 20, cy, cx + 20, cy, 3, c);
    gfx_draw_line(cx, cy - 20, cx, cy + 20, 3, c);
    gfx_fill_circle(cx, cy, 4, CLR_WHITE);
}

static void calib_screen(const char *line1, const char *line2, int cx, int cy)
{
    gfx_clear(RGB565(245, 246, 250));
    gfx_fill_round_rect(14, 30, 212, 36, 8, RGB565(210, 220, 255));
    gfx_text_center(120, 40, line1, 2, RGB565(40, 60, 120));
    gfx_text_center(120, 110, line2, 2, RGB565(60, 60, 80));
    draw_cross(cx, cy, CLR_RED);
    lcd_flush();
}

/* 等待用户按下目标点并采样平均 */
static bool calib_sample(int cx, int cy, int32_t *ox, int32_t *oy)
{
    calib_screen("TOUCH CALIBRATION", "TAP THE CROSS AND HOLD", cx, cy);

    bool pressed = false;
    long sx = 0, sy = 0;
    int count = 0;
    int64_t start = 0;

    for (;;) {
        int x, y;
        bool got = touch_read_raw(&x, &y);
        int64_t now = esp_timer_get_time();
        if (got) {
            if (!pressed) {
                pressed = true;
                sx = sy = 0;
                count = 0;
                start = now;
            }
            sx += x;
            sy += y;
            count++;
            if (now - start > 600 * 1000 && count > 0) {
                *ox = (int32_t)(sx / count);
                *oy = (int32_t)(sy / count);
                return true;
            }
        } else {
            pressed = false;   /* 松开则重新等待 */
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void touch_calibrate_if_needed(void)
{
    if (s_calib.ax >= 0) return;   /* 已校准 */

    int32_t ax, ay, bx, by;
    calib_sample(CAL_X0, CAL_Y0, &ax, &ay);
    calib_sample(CAL_X1, CAL_Y1, &bx, &by);

    s_calib.ax = ax; s_calib.ay = ay;
    s_calib.bx = bx; s_calib.by = by;
    calib_save();

    gfx_clear(RGB565(245, 246, 250));
    gfx_text_center(120, 140, "CALIBRATION DONE", 2, RGB565(40, 120, 80));
    gfx_text_center(120, 180, "HAVE FUN! <3", 2, RGB565(80, 80, 100));
    lcd_flush();
    vTaskDelay(pdMS_TO_TICKS(1200));
}
