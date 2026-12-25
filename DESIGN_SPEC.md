# BristleLite prototype: design spec

One working prototype, matched to the "Product Design" slide. The CAD, firmware, app and guides all follow this file.

## From the pitch

| Pitch says | Prototype |
|---|---|
| Handle 7", 1.25" across; head 2.5" | Handle 177.8 mm long, 31.75 mm across; 63.5 mm of brush head showing; 241.3 mm overall |
| UV light emitter and color sensor at the head | 405 nm violet LED and AS7341 color sensor sealed in the **middle of the handle**; two clear plastic light fibers carry the light up to and back from a clip beside the bristles. No electricity goes in the mouth, and heads stay replaceable |
| Bristle: rotary + vibratory | Gearmotor and crank swing the head back and forth; a separate coin motor vibrates it |
| On/off switch, also picks rotary or vibration | One button on the front: short press on/off, hold 1 s to change mode |
| Battery indicator | Battery-shaped window low on the front, green/red LED behind it |
| Bluetooth chip | Seeed XIAO nRF52840 Sense, at the base |
| Charging port | USB-C at the base, behind a plug |
| Pressure sensitivity | The drive sled pivots slightly and presses on a force sensor |

## Axes

Z up, base of the handle at z = 0, bristles and button face -Y (the front). Handle axis is x = y = 0.

## Bought parts (sizes to model)

| Part | Size, mm |
|---|---|
| Seeed XIAO nRF52840 Sense | 21 x 17.8 board, about 5 thick over the USB-C shell; USB-C on a short edge, facing down |
| LiPo 400 mAh, Adafruit 3898 | 36 x 17 x 7.8 |
| Gearmotor, Pololu 2363, 10:1 MP 6 V | 10 x 12 x 25 body, 3 mm D-shaft 9 long |
| Motor driver, Pololu 2130 (DRV8833) | 12.7 x 20.3 board |
| Color sensor, Adafruit 4698 (AS7341) | about 25.4 x 17.8 board (check yours), sensor at the centre |
| Violet LED, 405 nm | 5 mm round, 8.6 long |
| Coin vibration motor | 10 dia x 3 |
| Force sensor, Interlink FSR 400 Short | 5.6 dia x 0.3, tail to about 20 long |
| Tact switch | 6 x 6 x 5 |
| Battery LED, 2-lead-pair red/green, and a red pressure LED | 3 mm round |
| Light fibers, clear PMMA | 1.5 dia, two |
| Output shaft, **hardened** stainless | 3 dia, 44 long, two flats 0.3 deep on the same side |
| Shaft bearings, two MR63ZZ | 3 x 6 x 2.5 |
| Crank pin and pivot pins, stainless | 2 dia |
| O-rings | base cap 24 x 2, output shaft 3 x 1 |
| Brush head | bought, Oral-B style round replacement head |

## Mechanism

- The motor stands parallel to the handle axis, its shaft 4.5 mm off the axis. A crank disc on it carries a 2 mm pin 2.0 mm off centre.
- The pin runs in the slot of a rocker fixed to the output shaft, which lies on the handle axis. Swing is asin(2.0 / 4.5) = about +/-26 degrees, once per motor turn. About 1350 rpm at 3.7 V.
- The output shaft ends in a swappable tip that fits the bought head. **The head's socket size is not published**, so the tip's diameter and flat are parameters and a fit gauge with a range of pegs is printed first.
- The sled carrying motor and sensor hangs on a 2 mm cross pin low in the handle and leans on the force sensor near the top (pivot at z = 30, sensor at z = 150). Bristle load on the front (+Y push) loads the sensor with about 1.7 times the push. The firmware is calibrated at the bristles, so it reads the real push.
- The shaft runs in two bearings. The drive tip slides over it from the top, keyed by the flat, and four set screws trap its flange.
- The color sensor sits at z = 87, tilted 45 degrees, with yellow film over it to block violet. The violet LED is beside it. Every fiber bend has a 25 mm radius.
- **Head lock:** a collar on the neck, held by two screws in drilled dimples, sits between two cheeks on the light clip so the neck can't turn. A keeper slides over it, locked by two screws, so the head can't pull off. The neck can still lean on the sled, so the force sensor still works.
- **Light path:** the hood sits 3 mm behind the bristle tips so it can't hit teeth first. That puts the fiber ends 10.3 mm from the tooth, about three times as far as in the first version, so the signal is weaker. Tests 7 and 8 decide whether it's enough.

## Printed parts

Shell (nose included), teal face plate, base cap, sled, crank disc, rocker, drive tip, light clip, neck collar, head keeper, nose boot, button pad, USB plug, tip fit gauge, display-only head. PETG, with TPU for the soft parts (nose boot, button pad, USB plug). For a Bambu Lab A1 with AMS lite, 0.4 mm nozzle, 256 mm cube, 4 colors at most.

## Look

White body with a teal front sweep, a navy oval button pad, "BristleLite" engraved down the front and filled with navy paint, battery window near the base, like the slide.

## Wiring (XIAO pins)

| Pin | Goes to |
|---|---|
| D0 | Force sensor divider (sensor to 3V3, 10k to GND) |
| D1 | Button to GND |
| D2 | DRV8833 AIN1 (brush motor); AIN2 to GND |
| D3 | Red pressure LED through 330 ohm |
| D4 / D5 | AS7341 SDA / SCL |
| D6 | DRV8833 BIN1 (coin motor); BIN2 to GND |
| D7 | 2N3904 base through 1k, and 10k from base to GND so the light stays off during a reset; collector to the violet LED, 33 ohm to battery + |
| D8 | DRV8833 nSLEEP |
| D9 / D10 | Battery LED green / red, each through 330 ohm |
| BAT+ / BAT- | Battery through a JST-PH plug |

DRV8833 VIN is battery +, GND common. A resettable fuse (0.10 A hold, 0.20 A trip) sits in one gearmotor lead.

## Cut-offs

- **Jammed motor:** the fuse, in every mode. The firmware's own jam check only works in rotary mode with a steady handle.
- **Violet light:** a hardware timer turns it off 0.3 s after it comes on, whatever the sensor or code is doing. The firmware also checks that the sensor answers before it lights up.
- **Hung code:** a hardware watchdog resets the chip within 2 s, which turns all outputs off.
- **USB plugged in:** motors and violet light are held off by the firmware.

## Bluetooth

Service `b1570001-5c1e-4b1d-9e0a-627269737401`. All numbers little-endian.

| Characteristic | Use | Bytes |
|---|---|---|
| `b1570002-...` | Status, notify 10 Hz | u8 state, u8 zone, u8 mode, u8 flags, u8 battery %, u8 motor %, u16 pressure cN, u16 zone left 0.1 s, u16 session time 0.1 s, i8 roll/2, i8 pitch/2, u16 battery mV, u8 last error, u8 firmware version |
| `b1570003-...` | Scan reading, notify | u8 zone, u8 count, u16 F415, F515, F555, F630, F680, Clear (light minus dark), u8 plaque 0-100, u8 quality 0-100 |
| `b1570004-...` | Command, write | u8 opcode + data |
| `b1570005-...` | Model, read/write | 5 floats: bias, w1, w2, clean red/green ratio, spare |

Errors: 1 low battery, 2 jammed, 3 light sensor, 4 on charger, 5 no usable reading, 6 timed out, 7 no clean reference yet.
States: 0 idle, 1 scan, 2 brush, 3 paused, 4 charging, 5 fault. Modes: 0 rotary, 1 vibration, 2 both.
Flags: bit0 too much pressure, bit1 charging, bit2 scan done, bit3 motor stalled, bit4 low battery, bit5 clean reference set.
Opcodes: 1 start brush, 2 stop, 3 start scan, 4 set mode [mode], 5 set plan [12 x seconds], 6 zero the pressure, 7 save the clean reference, 8 next zone, 9 one training reading [zone].

12 zones = quadrant x 3 + surface. Quadrants: 0 upper left, 1 upper right, 2 lower left, 3 lower right. Surfaces: 0 outside, 1 chewing, 2 inside.
