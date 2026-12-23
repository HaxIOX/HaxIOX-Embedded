#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include <string.h> // 用于 strcpy

static const char *TAG = "LCD_COLOR_TEST";

// --- 您的引脚和屏幕分辨率定义 (请保持不变) ---
#define LCD_HOST        SPI2_HOST
#define LCD_PIXEL_CLOCK_HZ (20 * 1000 * 1000)
#define LCD_CMD_BITS    8
#define LCD_PARAM_BITS  8

#define PIN_NUM_SCLK    12
#define PIN_NUM_MOSI    11
#define PIN_NUM_RST     9
#define PIN_NUM_CS      10
#define PIN_NUM_DC      8
#define PIN_NUM_BK_LIGHT 7 // Set to -1 if not used

#define LCD_H_RES       135
#define LCD_V_RES       240
int x_offset = 52;
int y_offset =40;
#define LCD_DRAW_BUFFER_SIZE (LCD_H_RES * LCD_V_RES * 2)

// 定义一个结构体来保存颜色名称和它的16位色值
typedef struct {
    char name[20];
    uint16_t color_code;
} color_test_t;

void app_main(void)
{
    // --- 屏幕初始化部分 (与之前的代码完全相同) ---
    ESP_LOGI(TAG, "初始化SPI总线");
    spi_bus_config_t buscfg = {
        .sclk_io_num = PIN_NUM_SCLK,
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_DRAW_BUFFER_SIZE,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));

    ESP_LOGI(TAG, "安装 panel IO");
    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = PIN_NUM_DC,
        .cs_gpio_num = PIN_NUM_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .spi_mode = 0,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = LCD_CMD_BITS,
        .lcd_param_bits = LCD_PARAM_BITS,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));

    ESP_LOGI(TAG, "安装 ST7789 panel 驱动");
    esp_lcd_panel_handle_t panel_handle = NULL;
    // 注意：这里我们先用回 RGB 顺序，因为 BGR 并不是问题的根源
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_NUM_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
     ESP_LOGI(TAG, "开启颜色反转 (Enabling Color Inversion)");
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, true));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

    if (PIN_NUM_BK_LIGHT > 0) {
        gpio_set_direction(PIN_NUM_BK_LIGHT, GPIO_MODE_OUTPUT);
        gpio_set_level(PIN_NUM_BK_LIGHT, 1);
    }
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel_handle, x_offset, y_offset));
    ESP_LOGI(TAG, "准备绘图缓冲区");
    uint16_t *draw_buffer = malloc(LCD_DRAW_BUFFER_SIZE);
    if (!draw_buffer) {
        ESP_LOGE(TAG, "分配绘图缓冲区失败");
        return;
    }
// 创建颜色映射函数
uint16_t fix_color_precise(uint16_t color) {
    // RGB565格式：红色(15-11位5位) 绿色(10-5位6位) 蓝色(4-0位5位)
    uint16_t r = color & 0xF800;           // 提取红色，保持不变
    uint16_t g = (color & 0x07E0) >> 5;    // 提取绿色6位值
    uint16_t b = color & 0x001F;           // 提取蓝色5位值
    
    // 重新组合为 R-B-G 顺序
    // 蓝色(5位) -> 绿色位置(6位)：左移1位扩展，再移到绿色位置
    uint16_t new_g_pos = (b << 1) << 5;    // 蓝色扩展到绿色位置
    // 绿色(6位) -> 蓝色位置(5位)：右移1位压缩到蓝色位置  
    uint16_t new_b_pos = g >> 1;           // 绿色压缩到蓝色位置
    
    return r | new_g_pos | new_b_pos;
}
    // --- 全颜色循环测试 ---
    // 定义一个测试颜色数组
// 修改您的测试颜色数组
color_test_t test_colors[] = {
    {"RED (红色)",      fix_color_precise(0xF800)},
    {"GREEN (绿色)",    fix_color_precise(0x07E0)},
    {"BLUE (蓝色)",     fix_color_precise(0x001F)},
    //   {"YELLOW (黄色)",  fix_color_precise(0xFFE0)},
    //     {"ORANGE (橙色)",  fix_color_precise(0xFC00)},
    //     {"PURPLE (紫色)",  fix_color_precise(0xF81F)},
    //     {"PINK (粉色)",    fix_color_precise(0xF81F)},
    //     {"BROWN (棕色)",   fix_color_precise(0xA145)},
    //     {"GRAY (灰色)",    fix_color_precise(0x8410)},
    //     {"CYAN (青色)",    fix_color_precise(0x07FF)},
    //     {"MAGENTA (品红/紫色)", fix_color_precise(0xF81F)},
    //     {"WHITE (白色)",   fix_color_precise(0xFFFF)},
    //     {"BLACK (黑色)",   fix_color_precise(0x0000)},
};
// 先测试这些基础颜色，确认映射关系
uint16_t fix_color_precise_precise(uint16_t color) {
    // 提取RGB分量
    uint8_t r = (color & 0xF800) >> 11;  // 5位红色
    uint8_t g = (color & 0x07E0) >> 5;   // 6位绿色  
    uint8_t b = (color & 0x001F);        // 5位蓝色
    
    // 重新打包为R-B-G顺序，保持精度
    uint16_t new_color = (r << 11) |     // 红色位置不变
                        (b << 6) |       // 蓝色->绿色位置，左移1位扩展
                        (g >> 1);        // 绿色->蓝色位置，右移1位压缩
    
    return new_color;
}
// color_test_t test_colors[] = {
//     {"RED",     0xF800},
//     {"GREEN",   0x001F},  // 实际显示绿色
//     {"BLUE",    0x07E0},  // 实际显示蓝色
//     {"YELLOW",  0xF81F},  // 红+绿=红+蓝色通道
//     {"CYAN",    0x07FF},  // 绿+蓝=蓝色通道+绿色通道
//     {"MAGENTA", 0xF800|0x07E0}, // 红+蓝=红+绿色通道
// };
    int num_colors = sizeof(test_colors) / sizeof(test_colors[0]);

    while(1) {
        for (int i = 0; i < num_colors; i++) {
            ESP_LOGI(TAG, "正在显示: %s", test_colors[i].name);

            // 使用当前颜色填充整个缓冲区
            for (int j = 0; j < LCD_H_RES * LCD_V_RES; j++) {
                draw_buffer[j] = test_colors[i].color_code;
            }

            // 将缓冲区数据显示到屏幕
            ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel_handle, 0, 0, LCD_H_RES, LCD_V_RES, draw_buffer));

            // 等待2秒
            vTaskDelay(pdMS_TO_TICKS(2000));
        }
    }

    // 理论上不会运行到这里
    free(draw_buffer);
}