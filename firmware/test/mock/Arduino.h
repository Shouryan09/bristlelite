// Just enough stand-ins to compile the real sketch on a computer.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
enum { D0, D1, D2, D3, D4, D5, D6, D7, D8, D9, D10 }; const int A0 = 0;
enum PinName { P0_14 = 114, P0_31 = 131 };
enum { LOW, HIGH }; enum { INPUT, OUTPUT, INPUT_PULLUP }; enum { FALLING = 3 };
extern uint32_t t_ms; extern int pinOut[256]; extern int adc[256]; extern int digIn[256]; extern uint32_t violetOnMs;
inline uint32_t millis() { return t_ms; }
void advance(uint32_t ms);
inline void delay(uint32_t ms) { advance(ms); }
inline void pinMode(int, int) {}
inline void digitalWrite(int p, int v) { pinOut[p] = v ? 255 : 0; }
inline void analogWrite(int p, int v) { pinOut[p] = v; }
inline int digitalRead(int p) { return digIn[p]; }
inline int analogRead(int p) { return adc[p]; }
inline void analogReadResolution(int) {}
const int AT_40_US = 5; inline void analogAcquisitionTime(int) {}
inline int digitalPinToInterrupt(int p) { return p; }
extern void (*isr)(); inline void attachInterrupt(int, void (*f)(), int) { isr = f; }
struct Ser { void begin(int) {} operator bool() { return false; } template <class T> void print(T) {} void print(float, int) {} template <class T> void println(T) {} };
extern Ser Serial;
struct Asleep {};
struct Off { void operator=(int) { throw Asleep(); } };   // the real chip stops here
struct Pwr { uint32_t USBREGSTATUS = 0; Off SYSTEMOFF; }; extern Pwr pwr;
#define NRF_POWER (&pwr)
struct WatchdogReset {}; extern uint32_t fedAt;
struct Feed { void operator=(uint32_t v) { if (v == 0x6E524635) fedAt = t_ms; } };
struct Start { bool on = false; void operator=(int) { on = true; fedAt = t_ms; } };
struct Wdt { uint32_t CONFIG = 0, CRV = 0, RREN = 0; Start TASKS_START; Feed RR[8]; }; extern Wdt wdt;
#define NRF_WDT (&wdt)
enum { PIN_LSM6DS3TR_C_POWER = 15, NRF_GPIO_PIN_PULLUP = 3, NRF_GPIO_PIN_SENSE_LOW = 3 };
inline int digitalPinToPinName(int p) { return p; }
inline void nrf_gpio_cfg_sense_input(int, int, int) {}
#define POWER_USBREGSTATUS_VBUSDETECT_Msk 1u
