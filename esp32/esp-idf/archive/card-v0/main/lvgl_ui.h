#ifndef UI_H
#define UI_H

#include "lvgl.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化UI系统，创建并显示主菜单
 */
void ui_init(void);

/**
 * @brief UI层处理"向上"按键事件
 */
void ui_handle_button_up(void);

/**
 * @brief UI层处理"向下"按键事件
 */
void ui_handle_button_down(void);

/**
 * @brief UI层处理"确认"按键事件
 */
void ui_handle_button_confirm(void);

#ifdef __cplusplus
}
#endif

#endif // UI_H