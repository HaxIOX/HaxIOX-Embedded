#ifndef TYPES_H
#define TYPES_H

#include <stdint.h>

typedef enum {
    APP_EVENT_UNKNOWN = 0,
    APP_EVENT_CAM_ON,
    APP_EVENT_CAM_OFF,
    APP_EVENT_PREPARE_PHOTO,
    APP_EVENT_CAPTURE_PHOTO,
    APP_EVENT_SHOW_NOTIFICATION,
    APP_EVENT_HIDE_NOTIFICATION,
    APP_EVENT_SET_BATTERY,
} app_event_id_t;

typedef struct {
    app_event_id_t event_id;
    union {
        struct {
            char title[32];
            char message[64];
        } notification;
        uint8_t battery_level;
    } data;
} app_event_t;

#endif // TYPES_H
