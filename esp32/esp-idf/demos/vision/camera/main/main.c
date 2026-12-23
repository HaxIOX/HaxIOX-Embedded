/**
 * This example takes a picture every 5s and print its size on serial monitor.
 */

// =============================== SETUP ======================================

// 1. Board setup (Uncomment):
// #define BOARD_WROVER_KIT
// #define BOARD_ESP32CAM_AITHINKER
// #define BOARD_ESP32S3_WROOM
// #define BOARD_ESP32S3_GOOUUU

/**
 * 2. Kconfig setup
 *
 * If you have a Kconfig file, copy the content from
 *  https://github.com/espressif/esp32-camera/blob/master/Kconfig into it.
 * In case you haven't, copy and paste this Kconfig file inside the src directory.
 * This Kconfig file has definitions that allows more control over the camera and
 * how it will be initialized.
 */

/**
 * 3. Enable PSRAM on sdkconfig:
 *
 * CONFIG_ESP32_SPIRAM_SUPPORT=y
 *
 * More info on
 * https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/kconfig.html#config-esp32-spiram-support
 */

// ================================ CODE ======================================

#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sys/param.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// support IDF 5.x
#ifndef portTICK_RATE_MS
#define portTICK_RATE_MS portTICK_PERIOD_MS
#endif

#include "esp_camera.h"

#define BOARD_WROVER_KIT 1

// WROVER-KIT PIN Map
#ifdef BOARD_WROVER_KIT
// === 按“2”的接线改好的“1”风格宏 ===
#define CAM_PIN_PWDN   -1    // Power Down 引脚（不用）
#define CAM_PIN_RESET  16    // Reset 引脚（不用）
#define CAM_PIN_XCLK   12    // XCLK
#define CAM_PIN_SIOD   18    // SCCB (I2C) SDA
#define CAM_PIN_SIOC   17    // SCCB (I2C) SCL

#define CAM_PIN_D7     13    // Y9 → D7
#define CAM_PIN_D6     11    // Y8 → D6
#define CAM_PIN_D5     10    // Y7 → D5
#define CAM_PIN_D4      8    // Y6 → D4
#define CAM_PIN_D3      6    // Y5 → D3
#define CAM_PIN_D2      4    // Y4 → D2
#define CAM_PIN_D1      5    // Y3 → D1
#define CAM_PIN_D0      7    // Y2 → D0

#define CAM_PIN_VSYNC  15    // VSYNC
#define CAM_PIN_HREF   14    // HREF
#define CAM_PIN_PCLK   9    // PCLK

// #define CAM_PIN_PWDN -1 // Power Down引脚
// #define CAM_PIN_RESET 14 // Reset引脚
// #define CAM_PIN_XCLK 15 // 不使用外部时钟，摄像头有24MHz自带晶振
// #define CAM_PIN_SIOD 4  // SCCB (I2C) SDA
// #define CAM_PIN_SIOC 5 // SCCB (I2C) SCL

// #define CAM_PIN_D7 16    // DVP Data 7
// #define CAM_PIN_D6 17   // DVP Data 6
// #define CAM_PIN_D5 18   // DVP Data 5
// #define CAM_PIN_D4 12   // DVP Data 4
// #define CAM_PIN_D3 10   // DVP Data 3
// #define CAM_PIN_D2 8   // DVP Data 2
// #define CAM_PIN_D1 9   // DVP Data 1
// #define CAM_PIN_D0 11   // DVP Data 0
// #define CAM_PIN_VSYNC 6 // VSYNC
// #define CAM_PIN_HREF 7  // HREF
// #define CAM_PIN_PCLK 13  // PCLK

// #define CAM_PIN_PWDN -1  //power down is not used
// #define CAM_PIN_RESET -1 //software reset will be performed
// #define CAM_PIN_XCLK 21
// #define CAM_PIN_SIOD 26
// #define CAM_PIN_SIOC 27

// #define CAM_PIN_D7 35
// #define CAM_PIN_D6 34
// #define CAM_PIN_D5 39
// #define CAM_PIN_D4 36
// #define CAM_PIN_D3 19
// #define CAM_PIN_D2 18
// #define CAM_PIN_D1 5
// #define CAM_PIN_D0 4
// #define CAM_PIN_VSYNC 25
// #define CAM_PIN_HREF 23
// #define CAM_PIN_PCLK 22

#endif

// ESP32Cam (AiThinker) PIN Map


static const char *TAG = "example:take_picture";

#if ESP_CAMERA_SUPPORTED
static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
    .pin_sccb_sda = CAM_PIN_SIOD,
    .pin_sccb_scl = CAM_PIN_SIOC,

    .pin_d7 = CAM_PIN_D7,
    .pin_d6 = CAM_PIN_D6,
    .pin_d5 = CAM_PIN_D5,
    .pin_d4 = CAM_PIN_D4,
    .pin_d3 = CAM_PIN_D3,
    .pin_d2 = CAM_PIN_D2,
    .pin_d1 = CAM_PIN_D1,
    .pin_d0 = CAM_PIN_D0,
    .pin_vsync = CAM_PIN_VSYNC,
    .pin_href = CAM_PIN_HREF,
    .pin_pclk = CAM_PIN_PCLK,

    //XCLK 20MHz or 10MHz for OV2640 double FPS (Experimental)
   .xclk_freq_hz = 10000000, // 降至 10MHz
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    // .pixel_format = PIXFORMAT_RGB565, //YUV422,GRAYSCALE,RGB565,JPEG
    .pixel_format = PIXFORMAT_JPEG, //YUV422,GRAYSCALE,RGB565,JPEG
.jpeg_quality = 10, // 0-63, 数字越小，质量越高
.fb_count = 2,      // 使用JPEG时，建议 fb_count >= 2 以获得更好的性能
    .frame_size = FRAMESIZE_QVGA,    //QQVGA-UXGA, For ESP32, do not use sizes above QVGA when not JPEG. The performance of the ESP32-S series has improved a lot, but JPEG mode always gives better frame rates.

    .jpeg_quality = 12, //0-63, for OV series camera sensors, lower number means higher quality
    .fb_count = 1,       //When jpeg mode is used, if fb_count more than one, the driver will work in continuous mode.
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

static esp_err_t init_camera(void)
{
    //initialize the camera
    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Camera Init Failed");
        return err;
    }

    return ESP_OK;
}
#endif

void app_main(void)
{
#if ESP_CAMERA_SUPPORTED
    if(ESP_OK != init_camera()) {
        return;
    }

    while (1)
    {
        ESP_LOGI(TAG, "Taking picture...");

        
        // camera_fb_t *pic = esp_camera_fb_get();

        // // use pic->buf to access the image
        // ESP_LOGI(TAG, "Picture taken! Its size was: %zu bytes", pic->len);
        // esp_camera_fb_return(pic);

        camera_fb_t *pic = esp_camera_fb_get();

if (pic) {
    // 只有在成功获取到图片时才处理
    ESP_LOGI(TAG, "Picture taken! Its size was: %zu bytes", pic->len);
    esp_camera_fb_return(pic);
} else {
    ESP_LOGE(TAG, "Failed to get picture frame");
}

        vTaskDelay(5000 / portTICK_RATE_MS);
    }
#else
    ESP_LOGE(TAG, "Camera support is not available for this chip");
    return;
#endif
}
