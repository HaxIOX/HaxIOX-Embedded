#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

/* SPI从机配置 (SPI3_HOST) */
#define SPI_SLAVE_HOST SPI3_HOST
#define PIN_NUM_MISO 41
#define PIN_NUM_MOSI 2
#define PIN_NUM_CLK 1
#define PIN_NUM_CS 42

/* 摄像头引脚配置 */
#define CAM_PIN_PWDN -1
#define CAM_PIN_RESET -1
#define CAM_PIN_XCLK 12
#define CAM_PIN_SIOD 18
#define CAM_PIN_SIOC 17
#define CAM_PIN_D7 13
#define CAM_PIN_D6 11
#define CAM_PIN_D5 10
#define CAM_PIN_D4 8
#define CAM_PIN_D3 6
#define CAM_PIN_D2 4
#define CAM_PIN_D1 5
#define CAM_PIN_D0 7
#define CAM_PIN_VSYNC 15
#define CAM_PIN_HREF 14
#define CAM_PIN_PCLK 9

/* LCD配置 (SPI2_HOST) */
#define LCD_HOST SPI2_HOST
#define LCD_PIXEL_CLOCK_HZ (40 * 1000 * 1000)
#define PIN_NUM_LCD_SCLK 43
#define PIN_NUM_LCD_MOSI 44
#define PIN_NUM_LCD_RST 48
#define PIN_NUM_LCD_DC 47
#define PIN_NUM_LCD_CS 21
#define LCD_H_RES 135
#define LCD_V_RES 240
#define LCD_X_OFFSET 52
#define LCD_Y_OFFSET 40
#define LCD_CMD_BITS 8
#define LCD_PARAM_BITS 8

/* LVGL配置 */
#define LVGL_DRAW_BUF_LINES 40
#define LVGL_TICK_PERIOD_MS 2
#define LVGL_TASK_MAX_DELAY_MS 20
#define LVGL_TASK_MIN_DELAY_MS 1
#define LVGL_TASK_STACK_SIZE (8 * 1024)
#define LVGL_TASK_PRIORITY 4

/* SD卡配置 */
#define SD_MOUNT_POINT "/sdcard"

/* 拍照配置 */
#define JPEG_QUALITY 12

#endif // CONFIG_H
