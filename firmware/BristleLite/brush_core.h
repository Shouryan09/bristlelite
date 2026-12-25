// BristleLite brush logic. No hardware calls in here, so the same file runs
// in the toothbrush and in firmware/test/test.cpp on a computer.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace bl {

// ---------- Settings you may want to change ----------
const float PRESS_WARN_N = 2.5f;       // too hard: slow down, red light on
const float PRESS_CLEAR_N = 2.0f;      // light goes off again below this
const float PRESS_STOP_N = 4.0f;       // much too hard: motor off until released
const float ZONE_BASE_S = 10.0f;       // 12 zones x 10 s = 2 minutes
const float ZONE_EXTRA_S = 10.0f;      // most extra time one zone can earn
const float SESSION_MAX_S = 300.0f;    // brushing always ends by here
const float SCAN_MAX_S = 120.0f;       // the violet light always ends by here
const int   SCAN_READS = 5;            // good readings per zone
const float SCAN_MOVE_S = 2.0f;        // light off while you move to the next zone
const float SCAN_MIN_BATT_V = 3.70f;   // below this the violet LED is too dim
const float START_MIN_BATT_V = 3.50f;
const float STOP_BATT_V = 3.30f;       // cut off (held for 2 s) to protect the battery
const float STALL_VIB_G = 0.03f;       // motor on but the handle this still = jammed
const float STALL_S = 1.5f;
const uint32_t HOLD_MS = 1000;         // button hold = change mode
const uint32_t DEBOUNCE_MS = 25;

const int ZONES = 12;                  // quadrant * 3 + surface
enum State : uint8_t { IDLE, SCAN, BRUSH, PAUSED, CHARGING, FAULT };
enum Mode : uint8_t { ROTARY, VIBRATION, BOTH };
enum Flag : uint8_t { F_PRESSURE = 1, F_CHARGING = 2, F_SCANNED = 4, F_STALL = 8, F_LOWBATT = 16, F_REFSET = 32 };
enum Error : uint8_t { E_NONE, E_LOW_BATTERY, E_STALL, E_SENSOR, E_ON_CHARGER, E_NO_READING, E_TIMEOUT, E_NO_REFERENCE };
enum Op : uint8_t { OP_BRUSH = 1, OP_STOP, OP_SCAN, OP_MODE, OP_PLAN, OP_ZERO, OP_REF, OP_NEXT, OP_TRAIN };

struct In {
  uint32_t ms = 0;
  bool button = false, usb = false, sensorOk = true;
  float pressureN = 0, battV = 3.9f, vibG = 0.2f;
};
struct Out {
  float motor = 0, vib = 0;            // 0..1
  bool red = false, green = false, warn = false;
  bool wantReading = false;            // the sketch should take one light reading now
};
// Light with the LED on minus light with it off.
struct Spectrum { float f415 = 0, f515 = 0, f555 = 0, f630 = 0, f680 = 0, clear = 0; bool saturated = false; };
struct Model {                         // logistic regression, trained in the app
  float bias = -2.2f, w1 = 3.0f, w2 = 0.5f;
  float ref = 0.25f;                   // red/green ratio of a clean tooth
  float spare = 0;
};
struct Reading { uint8_t zone = 0, count = 0; Spectrum s; uint8_t plaque = 0, quality = 0; bool training = false; };

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
inline float green(const Spectrum &s) { return s.f515 + s.f555; }
inline float redF(const Spectrum &s) { return s.f630 + s.f680; }
inline float ratioRG(const Spectrum &s) { return green(s) > 0 ? redF(s) / green(s) : 0; }

// 0 = ignore it. Low when the fibers are too far from the tooth or the light is swamped.
inline uint8_t quality(const Spectrum &s) {
  if (s.saturated || green(s) <= 0 || redF(s) < 0) return 0;
  return (uint8_t)clampf((green(s) - 60.0f) / 6.0f, 0, 100);
}
inline float feature1(const Spectrum &s, const Model &m) {
  return logf(fmaxf(ratioRG(s), 1e-3f) / fmaxf(m.ref, 1e-3f));     // redder than a clean tooth
}
inline float feature2(const Spectrum &s) {                         // 630 stands out over 680
  return logf((fmaxf(s.f630, 0) + 5.0f) / (fmaxf(s.f680, 0) + 5.0f));
}
inline float plaqueScore(const Spectrum &s, const Model &m) {      // 0..100
  float z = m.bias + m.w1 * feature1(s, m) + m.w2 * feature2(s);
  return 100.0f / (1.0f + expf(-clampf(z, -30, 30)));
}
inline bool modelOk(const Model &m) {
  return isfinite(m.bias) && isfinite(m.w1) && isfinite(m.w2) && isfinite(m.ref) &&
         fabsf(m.bias) <= 50 && fabsf(m.w1) <= 50 && fabsf(m.w2) <= 50 && m.ref > 0.001f && m.ref < 100;
}
// Typical curve for a small lithium-polymer cell at light load.
inline uint8_t batteryPercent(float v) {
  static const float V[] = {3.30f, 3.60f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
  static const float P[] = {0, 8, 20, 35, 50, 68, 82, 93, 100};
  if (v <= V[0]) return 0;
  for (int i = 1; i < 9; i++)
    if (v <= V[i]) return (uint8_t)(P[i - 1] + (P[i] - P[i - 1]) * (v - V[i - 1]) / (V[i] - V[i - 1]) + 0.5f);
  return 100;
}

class Core {
 public:
  State state = IDLE;
  Mode mode = ROTARY;
  uint8_t zone = 0, error = E_NONE;
  bool pressureHigh = false, scanned = false, stalled = false, refSet = false;
  float plan[ZONES], plaque[ZONES];
  float zoneLeft = 0, elapsed = 0;
  Model model;
  Out out;

  Core() { resetPlan(); }

  void tick(const In &in) {
    if (!started_) { last_ = in.ms; started_ = true; }
    float dt = clampf((uint32_t)(in.ms - last_) / 1000.0f, 0, 0.5f);
    last_ = in.ms;
    in_ = in;
    button(in);
    pressure(in);

    if (in.usb) {                                   // never run while plugged in
      if (state == SCAN || state == BRUSH || state == PAUSED) error = E_ON_CHARGER;
      state = CHARGING;
    } else if (state == CHARGING) state = IDLE;

    lowT_ = in.battV < STOP_BATT_V ? lowT_ + dt : 0;
    if (lowT_ > 2.0f && (state == BRUSH || state == SCAN || state == PAUSED)) stop(E_LOW_BATTERY);

    if (state == BRUSH) brush(in, dt);
    if (state == SCAN) {
      elapsed += dt;
      moveLeft_ = fmaxf(0, moveLeft_ - dt);
      if (!in.sensorOk) stop(E_SENSOR);
      else if (elapsed > SCAN_MAX_S) stop(E_TIMEOUT);
    }
    outputs(in);
  }

  // Returns false if it was refused; `error` says why.
  bool command(const uint8_t *d, int n) {
    if (n < 1) return false;
    switch (d[0]) {
      case OP_BRUSH: return startBrush();
      case OP_STOP: stop(E_NONE); return true;
      case OP_SCAN: return startScan();
      case OP_MODE: if (n < 2 || d[1] > BOTH) return false; mode = (Mode)d[1]; return true;
      case OP_PLAN: {
        if (n < 1 + ZONES) return false;
        for (int i = 0; i < ZONES; i++) plan[i] = clampf(d[1 + i], 5, ZONE_BASE_S + ZONE_EXTRA_S);
        return true;
      }
      case OP_NEXT:
        if (state != BRUSH && state != SCAN) return false;
        nextZone(); return true;
      case OP_REF: {
        if (!haveLast_ || quality(last_s_) < 30) { error = E_NO_READING; return false; }
        model.ref = ratioRG(last_s_); refSet = true; return true;
      }
      case OP_TRAIN:
        if (n < 2 || d[1] >= ZONES || !ready(SCAN_MIN_BATT_V, true) || state == BRUSH || state == SCAN) return false;
        zone = d[1]; trainWant_ = true; return true;
      default: return false;                        // OP_ZERO is handled by the sketch
    }
  }

  // Hand over the reading that out.wantReading asked for. False = not good enough, not counted.
  bool addReading(const Spectrum &s, Reading &r) {
    r.s = s; r.zone = zone; r.quality = quality(s);
    r.plaque = r.quality ? (uint8_t)(plaqueScore(s, model) + 0.5f) : 0;
    r.training = trainWant_;
    r.count = (uint8_t)count_;
    bool good = r.quality >= 30;
    if (good) { last_s_ = s; haveLast_ = true; }
    if (trainWant_) { trainWant_ = false; return good; }
    if (state != SCAN || !good) return false;
    sum_ += r.plaque; r.count = (uint8_t)++count_;
    if (count_ >= SCAN_READS) nextZone();
    return true;
  }

  uint8_t flags(const In &in) const {
    return (pressureHigh ? F_PRESSURE : 0) | (in.usb ? F_CHARGING : 0) | (scanned ? F_SCANNED : 0) |
           (stalled ? F_STALL : 0) | (in.battV < START_MIN_BATT_V ? F_LOWBATT : 0) | (refSet ? F_REFSET : 0);
  }
  float planTotal() const { float t = 0; for (float p : plan) t += p; return t; }

 private:
  In in_;
  uint32_t last_ = 0, edge_ = 0, down_ = 0;
  bool started_ = false, raw_ = false, held_ = false, longDone_ = false, trainWant_ = false, haveLast_ = false;
  bool pressStop_ = false;
  float lowT_ = 0, stallT_ = 0, sum_ = 0, moveLeft_ = 0;
  int count_ = 0;
  Spectrum last_s_;

  void resetPlan() { for (int i = 0; i < ZONES; i++) { plan[i] = ZONE_BASE_S; plaque[i] = -1; } }

  bool ready(float minV, bool needSensor) {
    if (in_.usb) { error = E_ON_CHARGER; return false; }
    if (in_.battV < minV) { error = E_LOW_BATTERY; return false; }
    if (needSensor && !in_.sensorOk) { error = E_SENSOR; return false; }
    return true;
  }
  bool startBrush() {
    if (state == BRUSH) return true;
    if (!ready(START_MIN_BATT_V, false)) return false;
    if (state != PAUSED) { zone = 0; zoneLeft = plan[0]; elapsed = 0; }
    state = BRUSH; stalled = false; stallT_ = 0; error = E_NONE; trainWant_ = false;
    return true;
  }
  bool startScan() {
    if (state == BRUSH || !ready(SCAN_MIN_BATT_V, true)) return false;
    if (!refSet) { error = E_NO_REFERENCE; return false; }   // scores mean nothing without a clean tooth to compare
    state = SCAN; zone = 0; count_ = 0; moveLeft_ = SCAN_MOVE_S; sum_ = 0; elapsed = 0; scanned = false; error = E_NONE; trainWant_ = false;
    resetPlan();
    return true;
  }
  void stop(uint8_t why) {
    if (state != CHARGING) state = (why == E_STALL || why == E_SENSOR) ? FAULT : IDLE;
    error = why; trainWant_ = false;
  }
  void nextZone() {
    if (state == SCAN) {
      if (count_ > 0) {
        plaque[zone] = sum_ / count_;
        plan[zone] = ZONE_BASE_S + ZONE_EXTRA_S * plaque[zone] / 100.0f;   // this is the auto-adjusted cycle
      }
      count_ = 0; sum_ = 0; moveLeft_ = SCAN_MOVE_S;
      if (zone + 1 >= ZONES) { scanned = true; state = IDLE; } else zone++;
    } else if (state == BRUSH) {
      if (zone + 1 >= ZONES) { state = IDLE; zoneLeft = 0; scanned = false; resetPlan(); }   // a plan is for one brushing
      else { zone++; zoneLeft = plan[zone]; }
    }
  }
  void brush(const In &in, float dt) {
    elapsed += dt;
    if (elapsed > SESSION_MAX_S) { stop(E_TIMEOUT); return; }
    // The coin motor shakes the handle too, so a jam only shows in rotary mode.
    bool still = mode == ROTARY && !pressStop_ && in.vibG < STALL_VIB_G;
    stallT_ = still ? stallT_ + dt : 0;
    if (stallT_ > STALL_S) { stalled = true; stop(E_STALL); return; }
    if (pressStop_) return;                         // time doesn't count while the motor is held off
    zoneLeft -= dt;
    if (zoneLeft <= 0) nextZone();
  }
  void pressure(const In &in) {
    if (in.pressureN > PRESS_WARN_N) pressureHigh = true;
    else if (in.pressureN < PRESS_CLEAR_N) pressureHigh = false;
    if (in.pressureN > PRESS_STOP_N) pressStop_ = true;
    else if (in.pressureN < PRESS_CLEAR_N) pressStop_ = false;
  }
  void button(const In &in) {
    if (in.button != raw_) { raw_ = in.button; edge_ = in.ms; }
    if ((uint32_t)(in.ms - edge_) < DEBOUNCE_MS || in.button != raw_) return;
    if (raw_ && !held_) { held_ = true; down_ = in.ms; longDone_ = false; }
    if (raw_ && held_ && !longDone_ && (uint32_t)(in.ms - down_) >= HOLD_MS) {
      longDone_ = true; mode = (Mode)((mode + 1) % 3);
    }
    if (!raw_ && held_) {
      held_ = false;
      if (longDone_) return;
      if (state == BRUSH) state = PAUSED;
      else if (state == SCAN) stop(E_NONE);
      else startBrush();
    }
  }
  void outputs(const In &in) {
    out = Out();
    if (state == BRUSH && !pressStop_) {
      // More plaque in this zone = a little faster, on top of the extra time.
      float level = 0.80f + 0.20f * clampf(plaque[zone] < 0 ? 0.5f : plaque[zone] / 100.0f, 0, 1);
      if (pressureHigh) level = 0.55f;
      if (mode != VIBRATION) out.motor = level;
      if (mode != ROTARY) out.vib = 0.8f;
    }
    out.wantReading = (state == SCAN && moveLeft_ <= 0) || trainWant_;
    out.warn = (state == BRUSH && pressureHigh) || (state == FAULT && (in.ms / 250) % 2);
    uint8_t pct = batteryPercent(in.battV);
    bool blink = (in.ms / 500) % 2;
    if (state == CHARGING) out.green = blink || in.battV > 4.17f;
    else if (state != IDLE || trainWant_) { out.green = pct > 20; out.red = pct <= 20; }
  }
};

// ---------- Bluetooth packets (little-endian, see DESIGN_SPEC.md) ----------
inline void put16(uint8_t *b, float v) { uint16_t u = (uint16_t)clampf(v + 0.5f, 0, 65535); b[0] = u & 255; b[1] = u >> 8; }
const int STATUS_LEN = 18, READING_LEN = 16, MODEL_LEN = 20;

inline void packStatus(uint8_t *b, const Core &c, const In &in, float roll, float pitch) {
  memset(b, 0, STATUS_LEN);
  b[0] = c.state; b[1] = c.zone; b[2] = c.mode; b[3] = c.flags(in);
  b[4] = batteryPercent(in.battV); b[5] = (uint8_t)(fmaxf(c.out.motor, c.out.vib) * 100);
  put16(b + 6, in.pressureN * 100); put16(b + 8, c.zoneLeft * 10); put16(b + 10, c.elapsed * 10);
  b[12] = (uint8_t)(int8_t)clampf(roll / 2, -90, 90); b[13] = (uint8_t)(int8_t)clampf(pitch / 2, -45, 45);
  put16(b + 14, in.battV * 1000); b[16] = c.error; b[17] = 1;
}
inline void packReading(uint8_t *b, const Reading &r) {
  b[0] = r.zone; b[1] = r.count | (r.training ? 0x80 : 0);
  put16(b + 2, r.s.f415); put16(b + 4, r.s.f515); put16(b + 6, r.s.f555);
  put16(b + 8, r.s.f630); put16(b + 10, r.s.f680); put16(b + 12, r.s.clear);
  b[14] = r.plaque; b[15] = r.quality;
}
inline void packModel(uint8_t *b, const Model &m) {
  float f[5] = {m.bias, m.w1, m.w2, m.ref, m.spare}; memcpy(b, f, MODEL_LEN);
}
inline bool unpackModel(const uint8_t *b, int n, Model &m) {
  if (n != MODEL_LEN) return false;
  float f[5]; memcpy(f, b, MODEL_LEN);
  Model t; t.bias = f[0]; t.w1 = f[1]; t.w2 = f[2]; t.ref = f[3]; t.spare = isfinite(f[4]) ? f[4] : 0;
  if (!modelOk(t)) return false;
  m = t; return true;
}
}  // namespace bl
