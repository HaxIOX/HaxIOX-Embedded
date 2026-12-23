/*
 * SPDX-FileCopyrightText: 2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#pragma once
#include <stdint.h>
#include "esp_err.h"

#define IMAGE_W 135//320
#define IMAGE_H 240//240

/**
 * @brief Decode the jpeg ``image.jpg`` embedded into the program file into pixel data.
 *
 * @param pixels A pointer to a pointer for an array of rows, which themselves are an array of pixels.
 *        Effectively, you can get the pixel data by doing ``decode_image(&myPixels); pixelval=myPixels[ypos][xpos];``
 * @return - ESP_ERR_NOT_SUPPORTED if image is malformed or a progressive jpeg file
 *         - ESP_ERR_NO_MEM if out of memory
 *         - ESP_OK on succesful decode
 */
esp_err_t decode_image(uint16_t **pixels);



/*
 * SPDX-FileCopyrightText: 2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

// #pragma once
// #include <stdint.h>
// #include "esp_err.h"

// // 定义LCD屏幕尺寸（根据你的ST7789 1.14寸屏幕调整）
// #define IMAGE_W 135
// #define IMAGE_H 240

// // 声明全局像素数据指针
// extern uint16_t *pixels;

// /**
//  * @brief Decode the jpeg ``image.jpg`` embedded into the program file into pixel data.
//  *
//  * @param pixels_out A pointer to store the decoded pixel data pointer
//  * @return - ESP_ERR_NOT_SUPPORTED if image is malformed or a progressive jpeg file
//  *         - ESP_ERR_NO_MEM if out of memory
//  *         - ESP_OK on successful decode
//  */
// esp_err_t decode_image(uint16_t **pixels_out);