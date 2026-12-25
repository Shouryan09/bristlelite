// Runs the real sketch (BristleLite.ino) against pretend hardware.
#include "Arduino.h"
#include "../BristleLite/BristleLite.ino"
#include <string>
uint32_t t_ms = 1000, violetOnMs = 0; int pinOut[256], adc[256], digIn[256]; void (*isr)(); Ser Serial; Pwr pwr; Wdt wdt; uint32_t fedAt = 0; TwoWire Wire; BLEc BLE;
float shake = 0.3f, redness = 1; bool sensorDead = false, sensorHangs = false, sensorDiesMidRead = false; uint32_t cutAt = 0; void (*cutFn)() = nullptr; uint32_t violetRun = 0, violetLongest = 0; int room = 100;
int fails = 0, checks = 0; bool violetWhileMotor = false, runOnUsb = false;
void advance1() { t_ms++; if (cutFn && t_ms >= cutAt) { auto f = cutFn; cutFn = nullptr; f(); }
  if (pinOut[D7]) { violetOnMs++; if (++violetRun > violetLongest) violetLongest = violetRun; } else violetRun = 0; if (pinOut[D7] && (pinOut[D2] || pinOut[D6])) violetWhileMotor = true;
  if (wdt.TASKS_START.on && t_ms - fedAt > (wdt.CRV + 1) * 1000u / 32768) { memset(pinOut, 0, sizeof pinOut); fedAt = t_ms; throw WatchdogReset(); } }
void advance(uint32_t ms) { while (ms--) advance1(); }
void check(bool ok, const char *what) { checks++; if (!ok) fails++; printf("  %s  %s\n", ok ? "pass" : "FAIL", what); }
void setBatt(float v) { adc[P0_31] = (int)(v / (3.3f * 1510 / 510) * 4095 + .5f); }
void press(float n) { float g = n / FORCE_N_PER_G; adc[0] = (int)(4095 * g / (1 + g)); }
void run(float s) { uint32_t end = t_ms + (uint32_t)(s * 1000); while (t_ms < end) { loop(); if (pwr.USBREGSTATUS && (pinOut[D2] || pinOut[D6] || pinOut[D7])) runOnUsb = true; advance(5); } }
void tap(float s = 0.1f) { digIn[1] = 0; isr(); run(s); digIn[1] = 1; run(0.1f); }
void cmd(std::initializer_list<uint8_t> b) { uint8_t d[16]; int n = 0; for (uint8_t x : b) d[n++] = x; chCommand.send(d, n); }
void fresh() { core = Core(); in = In(); lightOk = true; sensorDead = sensorHangs = sensorDiesMidRead = false; shake = .3f; redness = 1; room = 100; pwr.USBREGSTATUS = 0; press(0); setBatt(3.95f); digIn[1] = 1; violetOnMs = 0; pressedAt = 0; lastBusy = 0; core.model.ref = .5f; core.refSet = true; run(1); }
int main() {
  digIn[1] = 1; setBatt(3.95f); setup(); 
  puts("Button and modes"); fresh();
  check(pinOut[D2] == 0 && pinOut[D7] == 0, "nothing runs at power-on");
  tap(); check(core.state == BRUSH && pinOut[D2] > 150 && pinOut[D6] == 0 && pinOut[D8], "short press starts rotary brushing");
  tap(1.2f); check(core.state == BRUSH && core.mode == VIBRATION && !pinOut[D2] && pinOut[D6], "holding switches to vibration, keeps going");
  tap(1.2f); check(core.mode == BOTH && pinOut[D2] && pinOut[D6], "holding again gives both");
  tap(); check(core.state == PAUSED && !pinOut[D2] && !pinOut[D8], "short press pauses and motor is off");
  float left = core.elapsed; run(3); tap(); check(core.state == BRUSH && core.elapsed < left + 1, "resumes where it stopped");
  digIn[1] = 0; run(.01f); digIn[1] = 1; run(.2f); check(core.state == BRUSH, "a 10 ms contact bounce is ignored");
  puts("Brushing cycle"); fresh(); cmd({OP_BRUSH}); run(119); check(core.state == BRUSH, "still brushing at 119 s");
  run(3); check(core.state == IDLE && !pinOut[D2], "ends by itself at 2 minutes");
  puts("Scan and automatic adjustment"); fresh(); room = 900; cmd({OP_SCAN}); run(1); check(violetOnMs == 0, "light stays off while you get into place");
  for (int i = 0; i < 60 && core.state == SCAN; i++) { redness = core.zone == 4 ? 3.f : 1.f; run(1); }
  check(core.scanned && core.state == IDLE, "all 12 zones scanned");
  check(core.plaque[4] > 60 && core.plaque[3] < 40, "red-glowing zone scores high, clean zone low");
  check(core.plan[4] > core.plan[3] + 4, "red-glowing zone gets more brushing time");
  printf("        zone 4: %.0f/100 -> %.1f s   zone 3: %.0f/100 -> %.1f s   violet light on %.1f s in all\n", core.plaque[4], core.plan[4], core.plaque[3], core.plan[3], violetOnMs / 1000.0);
  check(pinOut[D7] == 0, "violet light off after the scan");
  float total = core.planTotal(); cmd({OP_BRUSH}); run(total - 2); check(core.state == BRUSH, "adjusted plan runs its full length"); run(4); check(core.state == IDLE && core.plan[4] == ZONE_BASE_S, "plan is used once, then cleared");
  puts("Pressure"); fresh(); cmd({OP_BRUSH}); run(1); int full = pinOut[D2]; press(3); run(1);
  check(core.pressureHigh && pinOut[D2] < full && pinOut[D2] > 0 && pinOut[D3], "3 N: slows down, red light on");
  press(5); run(1); float z = core.zoneLeft; check(!pinOut[D2], "5 N: motor stops"); run(2); check(core.zoneLeft == z && core.state == BRUSH, "that time isn't counted, and it isn't called a jam");
  press(1); run(1); check(pinOut[D2] == full && !pinOut[D3], "back to normal once released");
  puts("Faults"); fresh(); cmd({OP_BRUSH}); run(1); shake = 0; run(3); check(core.state == FAULT && core.error == E_STALL && !pinOut[D2], "jammed motor is cut off");
  fresh(); cmd({OP_BRUSH}); run(1); pwr.USBREGSTATUS = 1; run(1); check(core.state == CHARGING && !pinOut[D2], "plugging in stops the motor"); 
  cmd({OP_BRUSH}); cmd({OP_SCAN}); cmd({OP_TRAIN, 0}); tap(); run(2); check(!pinOut[D2] && !pinOut[D7] && !runOnUsb, "nothing can start it while plugged in");
  fresh(); cmd({OP_BRUSH}); run(1); setBatt(3.2f); run(5); check(core.state == IDLE && core.error == E_LOW_BATTERY, "low battery stops it");
  cmd({OP_BRUSH}); check(core.state == IDLE, "and it won't restart");
  fresh(); setBatt(3.6f); run(3); cmd({OP_SCAN}); check(core.state == IDLE, "won't scan on a battery too low for the light");
  fresh(); cmd({OP_SCAN}); run(3); sensorDead = true; run(4); check(core.state == FAULT && core.error == E_SENSOR && !pinOut[D7], "sensor failure ends the scan, light off");
  fresh(); cmd({OP_SCAN}); run(3); { sensorHangs = true; violetOnMs = 0; uint32_t longest = 0; for (int i = 0; i < 800; i++) { uint32_t v = violetOnMs; loop(); if (violetOnMs - v > longest) longest = violetOnMs - v; advance(5); }
    check(core.state == FAULT && core.error == E_SENSOR && !pinOut[D7] && longest < 300, "sensor that never answers: light off within 0.3 s, scan ends"); }
  fresh(); cmd({OP_SCAN}); run(3); sensorHangs = true; tap(.05f); run(.6f); check(core.state == IDLE && !pinOut[D7], "button still stops a scan while the sensor hangs");
  fresh(); cmd({OP_BRUSH}); run(1); { bool reset = false; uint32_t t0 = t_ms; try { while (t_ms - t0 < 5000) advance(1); } catch (WatchdogReset) { reset = true; } check(reset && t_ms - t0 <= 2010 && !pinOut[D2], "hung code: watchdog cuts everything off in 2 s"); }
  fresh(); redness = 1; cmd({OP_SCAN}); room = 30000; run(125); check(core.state == IDLE && core.error == E_TIMEOUT && !core.scanned && !pinOut[D7], "swamped sensor: no false scores, gives up at 2 minutes");
  fresh(); cmd({OP_SCAN}); run(3); tap(.05f); run(.8f); check(core.state == IDLE && !pinOut[D7], "a quick press stops a scan");
  puts("Bluetooth"); fresh(); cmd({OP_BRUSH}); run(1); press(1.5f); run(2);
  const uint8_t *b = chStatus.value(); check(chStatus.valueLength() == 18 && b[0] == BRUSH && fabs((b[6] | b[7] << 8) / 100. - 1.5) < .05 && abs((b[14] | b[15] << 8) - 3950) < 15, "status packet decodes");
  float bad[5] = {NAN, 1, 1, 1, 0}, good[5] = {-1, 2, .1f, .5f, 0}; Model before = core.model;
  chModel.send((uint8_t *)bad, 20); check(core.model.w1 == before.w1, "broken model from the app is refused");
  chModel.send((uint8_t *)good, 20); check(core.model.w1 == 2 && core.refSet, "good model is stored");
  cmd({OP_MODE, 9}); cmd({}); cmd({OP_PLAN, 1}); cmd({77}); check(core.state == BRUSH && core.mode == ROTARY, "nonsense commands are ignored");
  uint8_t pl[13] = {OP_PLAN}; for (int i = 1; i < 13; i++) pl[i] = 255; chCommand.send(pl, 13); check(core.plan[0] <= 20, "an oversized plan is limited");
  fresh(); core.refSet = false; cmd({OP_SCAN}); check(core.state == IDLE && core.error == E_NO_REFERENCE, "won't scan before it has seen a clean tooth"); cmd({OP_REF}); check(!core.refSet, "no clean reference without a reading");
  redness = .8f; cmd({OP_TRAIN, 2}); run(1); cmd({OP_REF}); check(core.refSet && fabs(core.model.ref - .4f) < .02 && core.state == IDLE, "training reading, then clean reference");
  puts("Sleep"); fresh(); bool slept = false; run(170); try { run(20); } catch (Asleep) { slept = true; } check(slept && !pinOut[D2] && !pinOut[D7], "sleeps after 3 idle minutes");
  fresh(); slept = false; try { cmd({OP_BRUSH}); run(118); pwr.USBREGSTATUS = 1; run(300); } catch (Asleep) { slept = true; } check(!slept, "stays awake while brushing or charging");
  puts("Light timer"); fresh(); cmd({OP_SCAN}); run(3); sensorDead = true; violetOnMs = 0; run(8); check(core.error == E_SENSOR && violetOnMs == 0, "unplugged sensor: light never comes on, scan ends");
  fresh(); cmd({OP_SCAN}); run(3); sensorDiesMidRead = true; violetOnMs = 0; run(8); check(core.error == E_SENSOR && violetOnMs > 0 && violetOnMs <= 300 && !pinOut[D7], "sensor lost while the light is on: off within 0.3 s, scan ends");
  fresh(); cmd({OP_SCAN}); run(3); pressedAt = t_ms - 1300; run(1.5f); check(core.state == IDLE, "press during a slow read still stops the scan");
  fresh(); violetOn(); try { advance(1500); } catch (WatchdogReset) {} check(!pinOut[D7] && violetCut, "stuck code: the timer alone turns the light off");
  puts("Always"); check(violetLongest <= 300, "violet light never stayed on longer than 0.3 s at a time"); check(!violetWhileMotor, "violet light was never on with the motor running");
  printf("%d of %d checks passed\n", checks - fails, checks); return fails != 0;
}
