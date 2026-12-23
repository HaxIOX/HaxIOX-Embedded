#pragma once

#include <string.h>
#include "math.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_check.h"
#include "driver/i2c.h"
#include "driver/spi_master.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lcd_types.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_camera.h"

#ifdef __cplusplus
extern "C"
{
#endif
// ======================= 硬件引脚配置 ============================
// LCD 引脚
#define LCD_HOST            SPI2_HOST
#define LCD_PIN_NUM_SCLK    39
#define LCD_PIN_NUM_MOSI    40
#define LCD_PIN_NUM_RST     41
#define LCD_PIN_NUM_DC      42
#define LCD_PIN_NUM_CS      45
#define LCD_PIN_NUM_BK_LIGHT 47
#define LCD_H_RES           135
#define LCD_V_RES           240
#define LCD_PIXEL_CLOCK_HZ  (40 * 1000 * 1000)

// 摄像头引脚
#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   4
#define CAM_PIN_XCLK    -1
#define CAM_PIN_SIOD    2
#define CAM_PIN_SIOC    1
#define CAM_PIN_D7      9
#define CAM_PIN_D6      10
#define CAM_PIN_D5      11
#define CAM_PIN_D4      12
#define CAM_PIN_D3      14
#define CAM_PIN_D2      13
#define CAM_PIN_D1      16
#define CAM_PIN_D0      15
#define CAM_PIN_VSYNC   6
#define CAM_PIN_HREF    7
#define CAM_PIN_PCLK    8
#define XCLK_FREQ_HZ    24000000
/******************************************************************************/
/*************************** LCD & CAMERA *************************************/
esp_err_t bsp_lcd_init(void);
esp_err_t bsp_camera_init(void);
void lcd_draw_bitmap(int x_start, int y_start, int x_end, int y_end, const void *color_data);

#ifdef __cplusplus
}
#endif