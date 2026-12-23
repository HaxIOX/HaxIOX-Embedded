// radar.h
#pragma once
#include <Arduino.h>

#define FRAME_HEAD_1 0x53
#define FRAME_HEAD_2 0x59
#define FRAME_TAIL_1 0x54
#define FRAME_TAIL_2 0x43
#define CMD_SWITCH   0x00

#define CTRL_SLEEP    0x84
#define CTRL_HEART    0x85
#define CTRL_BREATH   0x81
#define CTRL_PRESENCE 0x80

#define FRAME_BUFFER_SIZE 64



extern const char* mqttStatus;
void receiveRadarFrame();
void sendCommand(uint8_t ctrl, bool enable);
