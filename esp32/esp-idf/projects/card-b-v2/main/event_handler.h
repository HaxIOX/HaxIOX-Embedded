#ifndef EVENT_HANDLER_H
#define EVENT_HANDLER_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

void event_handler_task_start(QueueHandle_t event_queue);

#endif // EVENT_HANDLER_H
