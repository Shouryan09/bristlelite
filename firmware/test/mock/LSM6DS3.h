#pragma once
#include "Arduino.h"
enum status_t { IMU_SUCCESS }; const int I2C_MODE = 0; extern float shake; extern uint32_t t_ms;
struct LSM6DS3 { LSM6DS3(uint8_t, uint8_t) {} status_t begin() { return IMU_SUCCESS; }
  float readFloatAccelX() { return 0; } float readFloatAccelY() { return shake * ((t_ms / 5) % 2 ? 1 : -1); } float readFloatAccelZ() { return 1; } };
