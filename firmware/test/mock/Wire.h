#pragma once
#include "Arduino.h"
extern bool sensorDead;
struct TwoWire { void begin() {} void beginTransmission(uint8_t) {} uint8_t endTransmission() { return sensorDead ? 2 : 0; } }; extern TwoWire Wire;
