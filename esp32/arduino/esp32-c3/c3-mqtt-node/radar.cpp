#include "radar.h"
#include <Arduino.h>
#include <PubSubClient.h>
#include "mqtt.h"

uint8_t frameBuffer[FRAME_BUFFER_SIZE];
int frameIndex = 0;
bool receiving = false;

void sendCommand(uint8_t ctrl, bool enable)
{
  uint8_t frame[10];
  frame[0] = FRAME_HEAD_1;
  frame[1] = FRAME_HEAD_2;
  frame[2] = ctrl;
  frame[3] = CMD_SWITCH;
  frame[4] = 0x00;
  frame[5] = 0x01;
  frame[6] = enable ? 0x01 : 0x00;
  frame[7] = (frame[0] + frame[1] + frame[2] + frame[3] + frame[4] + frame[5] + frame[6]) & 0xFF;
  frame[8] = FRAME_TAIL_1;
  frame[9] = FRAME_TAIL_2;

  Serial.print("[RADAR] Sending command: ");
  for (int i = 0; i < 10; i++)
  {
    if (frame[i] < 0x10)
      Serial.print("0");
    Serial.print(frame[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  Serial0.write(frame, 10);
}

void receiveRadarFrame()
{
  while (Serial0.available())
  {
    uint8_t byteReceived = Serial0.read();

    if (!receiving)
    {
      if (byteReceived == FRAME_HEAD_1)
      {
        frameBuffer[0] = byteReceived;
        frameIndex = 1;
        receiving = true;
      }
      continue;
    }

    if (frameIndex < FRAME_BUFFER_SIZE)
    {
      frameBuffer[frameIndex++] = byteReceived;
    }
    else
    {
      receiving = false;
      frameIndex = 0;
      return;
    }

    if (frameIndex == 2 && frameBuffer[1] != FRAME_HEAD_2)
    {
      receiving = false;
      frameIndex = 0;
      return;
    }

    if (frameIndex >= 4 &&
        frameBuffer[frameIndex - 2] == FRAME_TAIL_1 &&
        frameBuffer[frameIndex - 1] == FRAME_TAIL_2)
    {
      Serial.print("[RADAR] Received complete frame: ");
      String payload = "";
      for (int i = 0; i < frameIndex; i++)
      {
        if (frameBuffer[i] < 0x10)
          Serial.print("0");
        Serial.print(frameBuffer[i], HEX);
        Serial.print(" ");

        char hexStr[4];
        sprintf(hexStr, "%02X", frameBuffer[i]);
        payload += hexStr;
        if (i < frameIndex - 1)
          payload += " ";
      }
      Serial.println();
      mqttPublish(mqttStatus, payload.c_str());
      receiving = false;
      frameIndex = 0;
    }
  }
}
