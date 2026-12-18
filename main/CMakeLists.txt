idf_component_register(SRCS "main.c" "lcd.c" "touch.c" "gfx.c" "cat.c"
                    INCLUDE_DIRS "."
                    REQUIRES driver esp_lcd nvs_flash esp_timer esp_lcd_ili9341 esp_lcd_touch esp_lcd_touch_xpt2046)