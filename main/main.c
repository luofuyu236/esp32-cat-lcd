/*
 * main.c - 电子小猫入口
 *
 * 初始化 LCD、触摸、按键，然后在一个任务里循环：读触摸 -> 更新小猫 -> 渲染 -> 刷屏
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"
#include "driver/gpio.h"

#include "hw_config.h"
#include "gfx.h"
#include "lcd.h"
#include "touch.h"
#include "cat.h"

static const char *TAG = "main";
static uint16_t *s_fb = NULL;

/* ---------------- 按键 ---------------- */
static bool btn_is_down(void)
{
    return gpio_get_level(PIN_BTN) == 0;   /* 低电平有效 */
}

/* 检测一次"按下沿"（带 200ms 消抖） */
static bool btn_edge_pressed(void)
{
    static bool prev = true;
    static uint32_t last_time = 0;
    bool cur = btn_is_down();
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
    bool ret = false;
    if (!cur && prev) {                    /* 刚按下 */
        if (now - last_time > 200) ret = true;
        last_time = now;
    }
    prev = cur;
    return ret;
}

/* ---------------- 主循环任务 ---------------- */
static void app_task(void *arg)
{
    cat_init();
    ESP_LOGI(TAG, "cat app task started");

    for (;;) {
        uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);

        /* 触摸 */
        int tx = 0, ty = 0;
        bool pressed = touch_read(&tx, &ty);
        cat_on_touch(tx, ty, pressed);

        /* 按键切换表情 */
        if (btn_edge_pressed()) {
            cat_next_expr();
            ESP_LOGI(TAG, "switch expression");
        }

        /* 渲染并刷新 */
        cat_render(now);
        lcd_flush();

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* ---------------- 入口 ---------------- */
void app_main(void)
{
    /* NVS：存储触摸校准参数 */
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    /* LCD */
    ESP_ERROR_CHECK(lcd_init());

    /* 帧缓冲：优先内部 SRAM（可 DMA），失败则退回普通堆 */
    size_t fb_size = (size_t)LCD_H_RES * LCD_V_RES * 2;
    s_fb = heap_caps_malloc(fb_size, MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
    if (!s_fb) {
        s_fb = heap_caps_malloc(fb_size, MALLOC_CAP_8BIT);
    }
    if (!s_fb) {
        ESP_LOGE(TAG, "framebuffer alloc failed (%u bytes)", (unsigned)fb_size);
        return;
    }
    ESP_LOGI(TAG, "framebuffer @ %p (%u KB)", s_fb, (unsigned)(fb_size / 1024));
    gfx_init(s_fb);

    /* 开机自检画面：若能看到红底 + 白字，说明背光和显示通路正常 */
    gfx_clear(RGB565(230, 60, 60));
    gfx_text_center(120, 140, "HELLO CAT!", 3, CLR_WHITE);
    gfx_text_center(120, 182, "BACKLIGHT TEST", 1, CLR_WHITE);
    lcd_flush();
    vTaskDelay(pdMS_TO_TICKS(1000));

    /* 触摸 */
    ESP_ERROR_CHECK(touch_init());
    touch_calibrate_if_needed();   /* 首次运行会显示校准界面 */

    /* 按键引脚 */
    gpio_config_t io = {
        .pin_bit_mask  = (1ULL << PIN_BTN),
        .mode          = GPIO_MODE_INPUT,
        .pull_up_en    = GPIO_PULLUP_ENABLE,
        .pull_down_en  = GPIO_PULLDOWN_DISABLE,
        .intr_type     = GPIO_INTR_DISABLE,
    };
    gpio_config(&io);

    /* 渲染任务 */
    xTaskCreatePinnedToCore(app_task, "cat_app", 8192, NULL, 5, NULL, 1);
}