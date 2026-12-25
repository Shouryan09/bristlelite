#pragma once
#include "Arduino.h"
enum { BLERead = 2, BLEWrite = 8, BLENotify = 16, BLEWritten = 3 };
struct BLEDevice {}; struct BLECharacteristic; typedef void (*Handler)(BLEDevice, BLECharacteristic);
struct Store { uint8_t v[32]; int n = 0; int writes = 0; Handler h = nullptr; };
struct BLECharacteristic { Store *s; int size;
  BLECharacteristic(const char *, uint16_t, int n, bool = false) : s(new Store), size(n) {}
  int writeValue(const uint8_t *b, int n, bool = true) { if (n > size) return 0; memcpy(s->v, b, n); s->n = n; s->writes++; return 1; }
  const uint8_t *value() const { return s->v; } int valueLength() const { return s->n; }
  void setEventHandler(int, Handler h) { s->h = h; }
  void send(const uint8_t *b, int n) { writeValue(b, n); s->h(BLEDevice(), *this); } };
struct BLEService { BLEService(const char *) {} void addCharacteristic(BLECharacteristic &) {} };
struct BLEc { bool begin() { return true; } void setLocalName(const char *) {} void setDeviceName(const char *) {} void setAdvertisedService(BLEService &) {}
  void addService(BLEService &) {} void advertise() {} void poll() {} bool connected() { return false; } }; extern BLEc BLE;
