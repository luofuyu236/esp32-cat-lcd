# 电子小猫（ESP32-S3 + ILI9341 触摸屏）

在 **ESP32-S3** 上驱动 2.4 寸 ILI9341（240×320）LCD 与 XPT2046 电阻触摸，显示一只会动、会做表情的桌面电子小猫：
触摸互动、按键切换表情、首次运行触摸校准并保存到 NVS。

## 功能

- ILI9341 SPI 刷屏（双缓冲/帧缓冲，`lcd_flush()` 整帧发送）；`gfx.c` 提供清屏、画点、文字、居中文字等基础图形；
- 内置多套小猫表情/动画精灵（`cat.c` / `cat_sprite.h`），按键（GPIO4）切换表情；
- XPT2046 触摸读取与校准界面（结果存 NVS，`touch_calibrate_if_needed()`）；
- 开机自检：红底白字 "HELLO CAT! / BACKLIGHT TEST"，方便确认背光与显示通路；
- 用户自定义精灵：`main/cat_user_sprite*.h` 与 `tools/make_sprites.py`（把 GIF/图片转成 RGB565 头文件）。

## 硬件接线（默认配置见 `main/hw_config.h`）

| 功能 | 模块引脚 | ESP32-S3 GPIO |
| --- | --- | --- |
| LCD SCLK | SCK | GPIO12 |
| LCD MOSI | SDI | GPIO11 |
| LCD MISO | SDO（触摸共用） | GPIO13 |
| LCD CS | CS | GPIO10 |
| LCD DC | DC | GPIO9 |
| LCD RST | RESET | GPIO14 |
| LCD BL | LED（背光） | GPIO46 |
| 触摸 CS | T_CS | GPIO8 |
| 按键 | 按键→GND | GPIO4（内部上拉） |

屏幕方向/镜像/颜色反相可在 `main/hw_config.h` 中调整（`LCD_INVERT_COLOR`、`LCD_SWAP_XY` 等）。
接线不同时只改 `hw_config.h` 即可。

## 编译烧录

依赖：ESP-IDF ≥ 5.0（开发使用 5.x），组件在 `main/idf_component.yml` 中声明，
首次 `reconfigure`/`build` 会自动从 ESP 组件仓库下载到 `managed_components/`：

- `espressif/esp_lcd_ili9341 ^2.0.0`
- `atanisoft/esp_lcd_touch_xpt2046 1.0.6`

```bash
idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## 目录

```text
main/       应用源码（main.c / cat.c / gfx.c / lcd.c / touch.c / hw_config.h / 精灵数据）
tools/      图片转 RGB565、GIF 检查、精灵生成脚本
images/     精灵预览/原始图片
```
