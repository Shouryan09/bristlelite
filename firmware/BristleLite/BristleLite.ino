// BristleLite smart toothbrush: Seeed XIAO nRF52840 Sense.
//
// Board package: "Seeed nRF52 mbed-enabled Boards", board "XIAO nRF52840 Sense".
// Libraries: ArduinoBLE, Adafruit AS7341, Seeed Arduino LSM6DS3.
// Decisions are in brush_core.h. This file only reads sensors, drives parts and
// talks Bluetooth. Wiring is in DESIGN_SPEC.md.
#include <Adafruit_AS7341.h>
#include <ArduinoBLE.h>
#include <LSM6DS3.h>
#include <Wire.h>
#include <mbed.h>
#include "brush_core.h"
using namespace bl;

const int PIN_FORCE = A0, PIN_BUTTON = D1, PIN_MOTOR = D2, PIN_WARN = D3, PIN_VIB = D6,
          PIN_VIOLET = D7, PIN_DRIVER_ON = D8, PIN_GREEN = D9, PIN_RED = D10;

// ---------- Numbers you measure in TEST_PROCEDURES.md ----------
float FORCE_N_PER_G = 1.30f;    // newtons at the bristles per unit of sensor conductance (test 5)
float BATT_SCALE = 1.000f;      // multimeter volts / reported volts (test 2)

#define UUID(n) "b157000" n "-5c1e-4b1d-9e0a-627269737401"
BLEService service(UUID("1"));
BLECharacteristic chStatus(UUID("2"), BLERead | BLENotify, STATUS_LEN, true);
BLECharacteristic chReading(UUID("3"), BLERead | BLENotify, READING_LEN, true);
BLECharacteristic chCommand(UUID("4"), BLEWrite, 16);
BLECharacteristic chModel(UUID("5"), BLERead | BLEWrite, MODEL_LEN, true);

Adafruit_AS7341 light;
LSM6DS3 imu(I2C_MODE, 0x6A);
Core core;
In in;
bool lightOk = false, imuOk = false;
uint32_t lastBusy = 0;
float forceZero = 0, roll = 0, pitch = 0;

float forceConductance() {            // sensor to 3V3, 10k to ground
  float v = 0;
  for (int i = 0; i < 8; i++) v += analogRead(PIN_FORCE);
  v /= 8 * 4095.0f;                   // fraction of 3.3 V
  if (v > 0.97f) v = 0.97f;
  return v / (1 - v);                 // 10k / sensor resistance; close to linear in force
}

float batteryVolts() {                // 1M / 510k divider on the board
  return analogRead(P0_31) / 4095.0f * 3.3f * (1510.0f / 510.0f) * BATT_SCALE;
}

void readImu() {
  static float gx = 0, gy = 0, gz = 1, ac = 0;
  // Jam detection here only works in rotary mode with a steady handle. The fuse in the motor lead
  // is the real protection, in every mode.
  if (!imuOk) { in.vibG = 1; return; }     // no motion sensor: don't report false jams
  float x = imu.readFloatAccelX(), y = imu.readFloatAccelY(), z = imu.readFloatAccelZ();
  gx += 0.05f * (x - gx); gy += 0.05f * (y - gy); gz += 0.05f * (z - gz);   // slow part = which way is down
  float dx = x - gx, dy = y - gy, dz = z - gz;
  ac += 0.05f * (dx * dx + dy * dy + dz * dz - ac);                        // fast part = shaking
  in.vibG = sqrtf(ac);
  roll = atan2f(gy, gz) * 57.3f;
  pitch = atan2f(-gx, sqrtf(gy * gy + gz * gz)) * 57.3f;
}

// If the code ever hangs, this hardware timer resets the chip within 2 s, which turns
// every output off. Only loop() may feed it. It stops by itself in deep sleep.
void startWatchdog() {
  NRF_WDT->CONFIG = 1;                 // keep counting while the processor idles
  NRF_WDT->CRV = 2 * 32768 - 1;        // 2 s
  NRF_WDT->RREN = 1;
  NRF_WDT->TASKS_START = 1;
}
void feedWatchdog() { NRF_WDT->RR[0] = 0x6E524635; }

// A hardware timer turns the violet light off by itself, whatever the code or sensor is doing.
const uint32_t VIOLET_LIMIT_MS = 300;  // a normal flash is about 100 ms
mbed::Timeout violetTimer;
volatile bool violetCut = false;
void cutViolet() { digitalWrite(PIN_VIOLET, LOW); violetCut = true; }
void violetOn() {
  violetCut = false;
  violetTimer.attach(cutViolet, std::chrono::milliseconds(VIOLET_LIMIT_MS));
  digitalWrite(PIN_VIOLET, HIGH);
}
void violetOff() { digitalWrite(PIN_VIOLET, LOW); violetTimer.detach(); }

// The library reports success, with old numbers, if the sensor is unplugged. So ask it directly.
bool sensorAnswers() {
  Wire.beginTransmission(AS7341_I2CADDR_DEFAULT);
  return Wire.endTransmission() == 0;
}

// The library's readAllChannels() waits forever if the sensor stops answering. This gives up.
const uint32_t READ_LIMIT_MS = 250;    // a normal reading takes about 100 ms
bool readChannels(uint16_t *raw) {
  uint32_t t0 = millis();
  if (!sensorAnswers() || !light.startReading()) return false;
  while (!light.checkReadingProgress()) {
    if (millis() - t0 > READ_LIMIT_MS) return false;
    delay(1);
  }
  return sensorAnswers() && light.getAllChannels(raw);
}

// One reading: LED off, then on, then subtract. The LED is on for about 0.1 s.
bool readSpectrum(Spectrum &s) {
  const as7341_color_channel_t ch[6] = {AS7341_CHANNEL_415nm_F1, AS7341_CHANNEL_515nm_F4, AS7341_CHANNEL_555nm_F5,
                                        AS7341_CHANNEL_630nm_F7, AS7341_CHANNEL_680nm_F8, AS7341_CHANNEL_CLEAR};
  float dark[6], lit[6];
  uint16_t raw[12];
  if (!readChannels(raw)) return false;
  for (int i = 0; i < 6; i++) dark[i] = raw[ch[i]];
  violetOn();
  delay(2);
  bool ok = readChannels(raw);
  violetOff();                         // off before anything else can go wrong
  if (!ok || violetCut) return false;  // a reading that lost its light partway is no good
  s.saturated = false;
  for (int i = 0; i < 6; i++) {
    lit[i] = raw[ch[i]];
    if (i && i < 5 && lit[i] > 17000) s.saturated = true;   // full scale is 18000 at these settings
  }
  s.f415 = lit[0] - dark[0]; s.f515 = lit[1] - dark[1]; s.f555 = lit[2] - dark[2];
  s.f630 = lit[3] - dark[3]; s.f680 = lit[4] - dark[4]; s.clear = lit[5] - dark[5];
  return true;
}

// A light reading blocks for 0.2 s, so a quick press is remembered here.
volatile uint32_t pressedAt = 0;
void onPress() { pressedAt = millis() | 1; }

void drive(const Out &o) {
  bool any = o.motor > 0 || o.vib > 0;
  digitalWrite(PIN_DRIVER_ON, any);
  analogWrite(PIN_MOTOR, (int)(o.motor * 255));
  analogWrite(PIN_VIB, (int)(o.vib * 255));
  digitalWrite(PIN_WARN, o.warn);
  digitalWrite(PIN_GREEN, o.green);
  digitalWrite(PIN_RED, o.red);
}

void publishModel() { uint8_t b[MODEL_LEN]; packModel(b, core.model); chModel.writeValue(b, MODEL_LEN); }

void onCommand(BLEDevice, BLECharacteristic c) {
  const uint8_t *d = c.value();
  int n = c.valueLength();
  if (n > 0 && d[0] == OP_ZERO) { if (core.state != BRUSH) forceZero = forceConductance(); return; }
  core.command(d, n);
  if (n > 0 && d[0] == OP_REF) publishModel();
}
void onModel(BLEDevice, BLECharacteristic c) {
  if (unpackModel(c.value(), c.valueLength(), core.model)) core.refSet = true;
  publishModel();                      // the app reads back what was really accepted
}

void setup() {
  // Everything that moves or shines goes off first.
  const int outs[] = {PIN_MOTOR, PIN_VIB, PIN_VIOLET, PIN_DRIVER_ON, PIN_WARN, PIN_GREEN, PIN_RED};
  for (int p : outs) { pinMode(p, OUTPUT); digitalWrite(p, LOW); }
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BUTTON), onPress, FALLING);
  pinMode(P0_14, OUTPUT);
  digitalWrite(P0_14, LOW);            // keep LOW always: HIGH while charging can over-volt P0.31
  analogReadResolution(12);
  analogAcquisitionTime(AT_40_US);     // the battery divider is 1M / 510k: too weak a source for the default 10 us
  Serial.begin(115200);

  imuOk = imu.begin() == IMU_SUCCESS;
  Wire.begin();
  lightOk = light.begin();
  if (lightOk) {
    light.setATIME(29); light.setASTEP(599);   // 50 ms per pass, two passes per read
    light.setGain(AS7341_GAIN_256X);
  }
  delay(200);
  forceZero = forceConductance();      // don't press the bristles while switching on

  if (BLE.begin()) {
    BLE.setLocalName("BristleLite");
    BLE.setDeviceName("BristleLite");
    BLE.setAdvertisedService(service);
    service.addCharacteristic(chStatus); service.addCharacteristic(chReading);
    service.addCharacteristic(chCommand); service.addCharacteristic(chModel);
    BLE.addService(service);
    chCommand.setEventHandler(BLEWritten, onCommand);
    chModel.setEventHandler(BLEWritten, onModel);
    publishModel();
    BLE.advertise();
  }
  Serial.print("BristleLite 1  light sensor "); Serial.print(lightOk ? "ok" : "MISSING");
  Serial.print("  motion sensor "); Serial.println(imuOk ? "ok" : "MISSING");
  startWatchdog();
}

// Deep sleep. A button press or plugging in the charger restarts the brush.
void goToSleep() {
  drive(Out());
  violetOff();
  if (lightOk) light.powerEnable(false);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, LOW);
  nrf_gpio_cfg_sense_input(digitalPinToPinName(PIN_BUTTON), NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
  delay(50);
  NRF_POWER->SYSTEMOFF = 1;
  while (true) {}
}

// During a scan, keep a quick press "held" for 0.6 s from when loop() first sees it.
bool quickPress(uint32_t now) {
  static uint32_t seenAt = 0;
  if (core.state != SCAN || !pressedAt) { pressedAt = 0; seenAt = 0; return false; }
  if (!seenAt) seenAt = now | 1;
  if (now - seenAt < 600) return true;
  pressedAt = 0; seenAt = 0;
  return false;
}

void loop() {
  static uint32_t tFast = 0, tStatus = 0, tBatt = 0;
  static int badReads = 0;
  feedWatchdog();
  BLE.poll();
  uint32_t now = millis();
  if (now - tFast < 5) return;
  tFast = now;

  readImu();
  in.ms = now;
  in.button = digitalRead(PIN_BUTTON) == LOW ||
              quickPress(now);
  static bool released = false;                // the press that wakes it must not also start it
  if (!released) { released = !in.button; in.button = false; }
  in.usb = NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk;
  in.sensorOk = lightOk;
  float n = (forceConductance() - forceZero) * FORCE_N_PER_G;
  in.pressureN += 0.2f * ((n > 0 ? n : 0) - in.pressureN);
  if (tBatt == 0 || now - tBatt > 100) {
    in.battV = tBatt == 0 ? batteryVolts() : in.battV + 0.1f * (batteryVolts() - in.battV);
    tBatt = now;
  }

  core.tick(in);
  drive(core.out);

  bool resting = (core.state == IDLE || core.state == FAULT) && !in.button && !core.out.wantReading;
  if (!resting || lastBusy == 0) lastBusy = now;
  if (now - lastBusy > (BLE.connected() ? 600000UL : 180000UL)) goToSleep();   // 10 min with the app, 3 without

  if (core.out.wantReading) {
    Spectrum s;
    if (readSpectrum(s)) {
      badReads = 0;
      Reading r;
      core.addReading(s, r);
      uint8_t b[READING_LEN]; packReading(b, r);
      chReading.writeValue(b, READING_LEN);
    } else if (++badReads >= 3) { lightOk = false; }   // the next tick stops the scan
  }

  if (now - tStatus >= 100) {
    tStatus = now;
    uint8_t b[STATUS_LEN]; packStatus(b, core, in, roll, pitch);
    chStatus.writeValue(b, STATUS_LEN);
    if (Serial) {
      Serial.print("state "); Serial.print(core.state); Serial.print("  zone "); Serial.print(core.zone);
      Serial.print("  force "); Serial.print(in.pressureN, 2); Serial.print(" N (raw "); Serial.print(forceConductance(), 3);
      Serial.print(")  battery "); Serial.print(in.battV, 2); Serial.print(" V  shake "); Serial.print(in.vibG, 3);
      Serial.print(" g  error "); Serial.println(core.error);
    }
  }
}
