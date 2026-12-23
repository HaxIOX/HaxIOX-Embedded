#ifndef WIFI_SNIFFER_H
#define WIFI_SNIFFER_H

#include "common.h"

/**
 * @brief 初始化WiFi嗅探功能
 */
esp_err_t wifi_sniffer_init(void);

/**
 * @brief 创建WiFi嗅探相关任务
 */
void wifi_sniffer_tasks_create(void);

/**
 * @brief 启动WiFi混杂模式
 */
esp_err_t wifi_sniffer_start(void);

/**
 * @brief 停止WiFi混杂模式
 */
esp_err_t wifi_sniffer_stop(void);
void sniffer_cb(void *buf, wifi_promiscuous_pkt_type_t type);
void sniffer_task(void *pv);
void channel_hop_task(void *pv);
#endif // WIFI_SNIFFER_H