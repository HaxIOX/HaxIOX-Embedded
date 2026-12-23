#ifndef UART_HANDLER_H
#define UART_HANDLER_H

#include "common.h"

/**
 * @brief 初始化UART配置
 */
void init_uart(void);

/**
 * @brief 创建UART相关任务
 */
void uart_tasks_create(void);

/**
 * @brief 处理并转发UART数据
 * @param data_line 接收到的数据行
 */

void add_json_block_common(cJSON *parent_array, const uint8_t *data, const char *block_name, uint8_t msg_type, uint8_t version);
void parse_basic_id_and_add_json(cJSON *blocks_array, const uint8_t *data);
void parse_location_and_add_json(cJSON *blocks_array, const uint8_t *data);
void parse_system_and_add_json(cJSON *blocks_array, const uint8_t *data);
void parse_unknown_block_and_add_json(cJSON *blocks_array, const uint8_t *data, uint8_t msg_type);
void process_and_forward_uart_data(const char *data_line);
#endif // UART_HANDLER_H