#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_TSL2591.h>
#include "sensor.h"
#include "mqtt.h" // For client.publish
#include <PubSubClient.h>
#include <ArduinoJson.h>

#define MQ3_PIN 4
extern char *mqttSensor;

Adafruit_TSL2591 tsl = Adafruit_TSL2591(2591);

void Sensors_init()
{
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  Wire.begin(10, 8);
  if (!tsl.begin())
  {
    Serial.println("[SENSOR] TSL2591 initialization failed");
    while (1);//Enable for production
  }
  tsl.setGain(TSL2591_GAIN_HIGH);
  tsl.setTiming(TSL2591_INTEGRATIONTIME_200MS);
  Serial.println("[SENSOR] Initialization completed");
}
//3.3v input
// float MQ_3_read()
// {
//   int adcValue = analogRead(MQ3_PIN);
//   float voltage = adcValue * (3.3 / 4095.0);
//   voltage = constrain(voltage, 1.9, 3.3);
//   float percent = ((voltage - 1.9) / (3.3 - 1.9)) * 100.0;
//   return adcValue;
//   // return constrain(percent, 0, 100);
// }

//5v input
float MQ_3_read() {
  int adcValue = analogRead(MQ3_PIN);
  // Original voltage is at ADC point, multiply by (Rtop+Rbot)/Rbot to get MQ-3 voltage
  float voltage = adcValue * (3.3f / 4095.0f) * (30.0f / 18.0f);
  // MQ-3 output range is approximately 1.9-5.0V at 5V supply
  voltage = constrain(voltage, 1.9f, 5.0f);
  // Map to 0-100%
  float percent = (voltage - 1.9f) / (5.0f - 1.9f) * 100.0f;
  return constrain(percent, 0.0f, 100.0f);
}


float TSL2591_read()
{
  uint16_t vis = tsl.getLuminosity(TSL2591_VISIBLE);
  uint16_t ir = tsl.getLuminosity(TSL2591_INFRARED);
  return tsl.calculateLux(vis, ir);
}

void publishSensorData()
{
  float alcohol = MQ_3_read();
  float lux = TSL2591_read();

  JsonDocument doc;
  doc["alcohol"] = alcohol;
  doc["lux"] = lux;

  char buffer[128];
  serializeJson(doc, buffer);

  Serial.printf("[SENSOR] Data: %s\n", buffer);
  mqttPublish(mqttSensor, buffer);
  // delay(1000);  // 1 second delay
}
