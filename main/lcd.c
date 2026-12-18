/*
 * lcd.c - ILI9341 LCD 驱动（基于 esp_lcd 官方组件 esp_lcd_ili9341）
 */
#include "lcd.h"
#include "hw_config.h"
#include "gfx.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_ili9341_init_cmds_1.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_check.h"

static const char *TAG = "lcd";
static esp_lcd_panel_handle_t s_panel = NULL;

static esp_err_t lcd_bus_init(void)
{
    spi_bus_config_t bus = {
        .sclk_io_num     = PIN_LCD_SCLK,
        .mosi_io_num     = PIN_LCD_MOSI,
        .miso_io_num     = PIN_LCD_MISO,   /* 触摸读取需要 MISO */
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = LCD_H_RES * LCD_V_RES * 2,
    };
    return spi_bus_initialize(LCD_SPI_HOST, &bus, SPI_DMA_CH_AUTO);
}

static esp_err_t lcd_bl_on(void)
{
    /* 用普通 GPIO 高电平点亮背光（比 PWM 更可靠，若需调光可再改回 LEDC） */
    gpio_config_t bl = {
        .pin_bit_mask  = (1ULL << PIN_LCD_BL),
        .mode          = GPIO_MODE_OUTPUT,
        .pull_up_en    = GPIO_PULLUP_DISABLE,
        .pull_down_en  = GPIO_PULLDOWN_DISABLE,
        .intr_type     = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&bl), TAG, "backlight GPIO config fail");
    ESP_RETURN_ON_ERROR(gpio_set_level(PIN_LCD_BL, 1), TAG, "backlight set level fail");
    ESP_LOGI(TAG, "backlight ON (GPIO%d)", PIN_LCD_BL);
    return ESP_OK;
}

esp_err_t lcd_init(void)
{
    ESP_RETURN_ON_ERROR(lcd_bus_init(), TAG, "SPI bus init failed");

    /* 尽早点亮背光，方便肉眼确认 */
    lcd_bl_on();

    /* 创建 LCD panel IO（写数据，带 DC 脚） */
    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num     = PIN_LCD_CS,
        .dc_gpio_num     = PIN_LCD_DC,
        .spi_mode        = 0,
        .pclk_hz         = LCD_PIXEL_CLOCK_HZ,
        .trans_queue_depth = 10,
        .on_color_trans_done = NULL,
        .user_ctx        = NULL,
        .lcd_cmd_bits    = 8,
        .lcd_param_bits  = 8,
        .flags = {
            .dc_high_on_cmd  = 0,
            .dc_low_on_data  = 0,
            .dc_low_on_param = 0,
            .octal_mode      = 0,
            .quad_mode       = 0,
            .sio_mode        = 0,
            .lsb_first       = 0,
            .cs_high_active  = 0,
        },
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_cfg, &io),
                        TAG, "LCD panel IO fail");

    /* 使用官方组件自带的厂商初始化命令（提高画质） */
    ili9341_vendor_config_t vendor = {
        .init_cmds      = ili9341_lcd_init_vendor,
        .init_cmds_size = sizeof(ili9341_lcd_init_vendor) / sizeof(ili9341_lcd_init_cmd_t),
    };
    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = PIN_LCD_RST,
        .rgb_ele_order  = LCD_RGB_ELEMENT_ORDER_RGB,   /* 本屏用 RGB 顺序（配反相关闭） */
        .bits_per_pixel = 16,
        .vendor_config  = &vendor,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_ili9341(io, &panel_cfg, &s_panel), TAG, "new ILI9341 panel fail");

    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(s_panel), TAG, "panel reset fail");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_panel), TAG, "panel init fail");

#if LCD_SWAP_XY
    esp_lcd_panel_swap_xy(s_panel, true);
#endif
#if LCD_MIRROR_X
    esp_lcd_panel_mirror(s_panel, true, false);
#endif
#if LCD_MIRROR_Y
    esp_lcd_panel_mirror(s_panel, false, true);
#endif
    esp_lcd_panel_invert_color(s_panel, LCD_INVERT_COLOR ? true : false);
    esp_lcd_panel_disp_on_off(s_panel, true);

    ESP_LOGI(TAG, "ILI9341 ready (%dx%d)", LCD_H_RES, LCD_V_RES);
    return ESP_OK;
}

void lcd_flush(void)
{
    if (g_fb && s_panel) {
        esp_lcd_panel_draw_bitmap(s_panel, 0, 0, LCD_H_RES, LCD_V_RES, g_fb);
    }
}
