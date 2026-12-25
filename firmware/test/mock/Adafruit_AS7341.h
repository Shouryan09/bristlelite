#pragma once
#include "Arduino.h"
const uint8_t AS7341_I2CADDR_DEFAULT = 0x39;
enum as7341_gain_t { AS7341_GAIN_256X };
enum as7341_color_channel_t { AS7341_CHANNEL_415nm_F1, AS7341_CHANNEL_515nm_F4, AS7341_CHANNEL_555nm_F5, AS7341_CHANNEL_630nm_F7, AS7341_CHANNEL_680nm_F8, AS7341_CHANNEL_CLEAR };
extern bool sensorDead, sensorHangs, sensorDiesMidRead; extern float redness; extern int room;
struct Adafruit_AS7341 { bool lit = false;
  bool begin() { return true; } void powerEnable(bool) {} bool setATIME(uint8_t) { return true; } bool setASTEP(uint16_t) { return true; } bool setGain(as7341_gain_t) { return true; }
  uint32_t t0 = 0; bool startReading() { lit = pinOut[D7]; t0 = t_ms; if (sensorDead) advance(1000); return true; }   // like the real library, never reports failure
  bool checkReadingProgress() { if (sensorDiesMidRead && lit && t_ms - t0 >= 50) { sensorDead = true; advance(1000); } return sensorDead || (!sensorHangs && t_ms - t0 >= 100); }
  bool getAllChannels(uint16_t *b) { for (int i = 0; i < 6; i++) b[i] = getChannel((as7341_color_channel_t)i); return true; }
  uint16_t getChannel(as7341_color_channel_t c) { const float g[] = {900, 500, 500, 250, 250, 1500};
    float v = lit ? g[c] : 0; if (c == 3) v *= redness * 1.4f; if (c == 4) v *= redness * 0.6f; return (uint16_t)(v + room); } };
