# BristleLite build guide

Work through the stages in order. Each ends with a check; don't go on until it passes. Parts are in `PARTS_LIST.md`, tests in `TEST_PROCEDURES.md`.

The sizes come from CAD and calculations. **Nobody has built this yet**, so Stages 1 and 2 are there to catch mistakes while they're cheap.

**Time:** about 10 hours of printing, and I'd allow two or three weekends for the rest.
**Tools:** calipers, multimeter, fine-tip soldering iron, small screwdrivers, 0.9 mm and 1.5 mm hex keys (the 1.5 mm one short), tweezers, flush cutters, rotary tool with cutting and grinding discs, fine sandpaper (400 to 2000 grit), M2 tap, safety glasses.

`CAD/Pictures` shows it from outside, cut away and exploded. The 3D design (not in this repository) can be turned around and pulled apart, which helps in Stage 4.

## Safety

- **This is a bench prototype for model teeth. Don't put it in anyone's mouth.** Printed plastic holds bacteria and isn't mouth-safe.
- **Violet LED:** 405 nm only, never UV-C. Don't look into it or into the fiber tips.
- **Battery:** connect it last. Never solder to the pouch, pinch it or poke it. If it swells, gets hot or smells, unplug it, move it outside onto concrete and don't use it again.
- **Cutting and grinding the shaft:** wear safety glasses and hold the rod in a vise. Hardened steel throws sparks and can snap.
- **Never charge it unattended, or while it's wet or open.**
- **Have an adult do the shaft cutting and grinding, or stand right beside you.** The same goes for soldering and lithium batteries if you're new to them.

## Stage 1: Measure before you print

Several sizes are my best guesses, because the makers don't publish them. Check these first.

| Measure | CAD assumes | If yours differs |
|---|---|---|
| Color sensor board | 25.4 × 17.8 mm, sensor in the middle | Tell me the size; the sled needs changing |
| Battery | 36 × 17 × 7.8 mm | Smaller is fine. Bigger won't fit |
| Brush head socket | 5.0 mm round with a flat 2.0 mm from the center, 17 mm deep | The fit gauge below finds this |
| Brush head neck, 2 mm above its base | 10.65 mm wide | Change **Neck width, 2 mm above its base** on the collar |
| Brush head neck, 8 mm above its base | 10.15 mm wide | Change **Neck width, 8 mm above its base** on the collar |
| Thickness of the neck's wall near its base | More than 1.5 mm | **Thinner than that, stop and tell me.** The screws could touch the turning shaft |

**Then print only `1_fit_gauge`** (44 minutes). It has pegs of 4.4, 4.7, 5.0, 5.3, 5.6 and 6.0 mm.

1. Push the brush head onto each peg. The right one goes on by hand and doesn't wobble.
2. Look into the socket for its flat, and measure how far it is from the center.
3. If the answer isn't 5.0 mm, open the 3D design, click **Drive tip**, and change **Tip diameter** and **Flat, from the center**. Then export that part and print it instead of plate 3.
4. If your neck widths differ from the table, open the 3D design, click **Neck collar**, change them, and export that part. Print it instead of the collars on plate 10.

**Check:** the head grips a peg, and you know which size.

## Stage 2: Prove the electronics on the table

Do this before printing the rest. If the light sensing doesn't work here, it won't work in the handle.

1. Install the Arduino IDE. Add the **Seeed nRF52 mbed-enabled Boards** package, and pick **XIAO nRF52840 Sense**. Use the USB drivers and package address from [Seeed's guide](https://wiki.seeedstudio.com/XIAO_BLE/).
2. Install the libraries **ArduinoBLE**, **Adafruit AS7341** and **Seeed Arduino LSM6DS3**.
3. Open `firmware/BristleLite/BristleLite.ino` and press Verify. It compiled without errors for this board on 24 December 2026, with board package 2.9.3, ArduinoBLE 2.1.1, Adafruit AS7341 1.4.1 and Seeed Arduino LSM6DS3 2.0.8. If yours gives an error, install those versions. If an upload won't start, press the board's tiny reset button twice quickly and try again.
4. Build the circuit on a breadboard from the table below. Leave the battery off.
5. Do tests 1 and 2. Then connect the battery, unplug USB, and check that the button starts each motor.
6. Tape one fiber to the LED and one to the sensor, with a yellow film square over the sensor. Do test 7 with brown and white eggshells.

| Board pin | Goes to |
|---|---|
| D0 | Force sensor, whose other leg goes to 3V3. Also 10k from D0 to GND |
| D1 | Button, other leg to GND |
| D2 | Motor driver AIN1. Connect AIN2 to GND. Gearmotor on the A outputs, **with the resettable fuse in one of its two wires** |
| D3 | 330 ohm, then the red pressure LED, then GND |
| D4, D5 | Color sensor SDA, SCL. Its power goes to 3V3 and GND |
| D6 | Motor driver BIN1. Connect BIN2 to GND. Coin motor on the B outputs |
| D7 | 1k, then the 2N3904's base. Emitter to GND. Also 10k from the base to GND |
| D8 | Motor driver nSLEEP |
| D9, D10 | 330 ohm each, then the battery LED's green and red legs. Common leg to GND |
| Battery + | Battery plug +, motor driver VIN, and 33 ohm then the violet LED's long leg |
| Battery - / GND | Battery plug -, and every GND above |

The violet LED's short leg goes to the 2N3904's collector. If your two-color LED's shared leg is positive, buy the common-cathode kind instead.

**Check:** tests 1, 2, 6 (parts 1 and 2) and 7 pass.

## Stage 3: Print

For the Bambu Lab A1, 0.4 mm nozzle, Textured PEI plate. All ten files sliced without errors, but none has been printed.

1. Open each file with **File > Open Project**, so its settings load. Don't download the parts from the 3D page and print those: they lose the settings.
2. Dry the filament first. Damp PETG and TPU string badly.
3. TPU goes on the external spool holder, not in the AMS lite.

| Plate | Filament | Time | Grams | Notes |
|---|---|--:|--:|---|
| 1 Fit gauge | White PETG | 44 min | 5.9 | Done in Stage 1 |
| 2 Handle shell | White PETG | 3 h 21 min | 38.6 | Prints upright. Don't bump it |
| 3 Drive tips | White PETG | 37 min | 1.2 | Three, so you have two spares |
| 4 Face plate | Teal PETG | 47 min | 2.2 | |
| 5 Crank, rocker, light clip | Teal PETG | 1 h 3 min | 7.3 | Has supports |
| 6 Sled | Navy PETG | 1 h 44 min | 27.7 | Has supports. Clear them gently from the small fuse pegs |
| 7 Base cap | Navy PETG | 48 min | 8.7 | |
| 8 Button, USB plug, nose boot | Navy TPU | 22 min | 1.5 | Has supports |
| 9 Display head | Teal PETG | 40 min | 4.1 | For showing only. It doesn't brush |
| 10 Head lock | Navy PETG | 22 min | 1.9 | Two collars and two keepers, so you have a spare of each |

4. Pick supports off with tweezers. Clear every hole with a drill bit turned by hand.
5. Tap all the M2 holes carefully, a quarter turn at a time.
6. Rub navy acrylic paint into the engraved name and wipe the surface.

**Check:** the sled slides into the empty shell and back out without force. The bearings press in by thumb.

## Stage 4: The drive

1. **Cut the shaft.** Cut the hardened 3 mm rod to 44 mm. Grind two flats 0.3 mm deep on the same side: one over the bottom 4.5 mm for the rocker's screw, and one over the top 21 mm where the drive tip goes. Leave the middle fully round for the bearings and seal. Remove every burr. Ordinary soft stainless isn't strong enough here.
2. **Bearings.** Press the lower bearing into the sled's head, then the 3 × 1 mm O-ring, then the upper bearing. Put a little silicone grease on the O-ring.
3. **Motor.** Solder two 15 cm wires to it first. Put it in **from the back**, slide it up about 9 mm, and fit two M1.6 × 4 screws from above with the short hex key.
4. **Fuse.** Solder the resettable fuse into one motor wire and cover it with heat-shrink, then wrap it in 2 or 3 layers of Kapton tape. A tripped fuse gets hot, so its body must sit in air, not against the plastic. It goes in the hollow in the sled's wall, on the side opposite the coin motor: feed its leads down first, bring the body in from the front about 6 mm high, then lower it between the two small fingers. Only the little pegs should touch it. `CAD/Pictures/fuse_mount.png` shows it. **Do test 6, part 1 before this step.**
5. **Crank.** Press the 2 × 8 mm pin into it. Bring the crank in from the front and lower it onto the motor's D-shaped shaft.
6. **Rocker.** Slide it in from the front so the crank's pin sits in its slot. Put a dab of grease in the slot.
7. **Shaft.** Push it down through the bearings into the rocker. Tighten the M2 × 3 screw onto the flat with a drop of threadlocker. Keep liquid threadlocker off printed plastic, because it can crack it.
8. **Drive tip.** Drop it on from the top, flat to flat, with a little epoxy inside. Fit its four M2 × 3 set screws until they just stop it lifting off. They must not press on it. **Do this before the sled goes into the shell**, which covers them.
9. **Splash check now, while there's nothing to ruin.** Do test 12.

**Check:** turn the crank by hand through 10 full turns. The tip swings about 26° each way with no catch. Then do test 4 on battery power.

## Stage 5: Electronics into the sled

1. Fit the parts dry first, to work out wire lengths.
2. Fit the violet LED in its hole. Lay a 5 × 5 mm square of yellow film in the seat, then slide in the color sensor, which holds it there. **The film goes over the sensor, not the LED.**
3. Fit the coin motor, button, red LED and motor driver.
4. Stick the force sensor on the back of the sled, with the domed 5 × 1.55 mm silicone pad on top. Put the 4 × 1.7 mm foam pad on the front. Solder its legs quickly; too much heat ruins them.
5. Solder everything to the main board except the battery. Leave enough wire to swing the base cap aside.
6. Load the firmware one last time and check that the app connects.
7. **Seal the charging port.** Put the board in the base cap's well with the USB-C socket in its opening. Tape over the socket from outside. Fill the well around the board with **neutral-cure** electronics silicone, up to about 15 mm above the base. Not bathroom silicone that smells of vinegar, which eats copper. Leave it a full day, then do the last step of test 12.
8. Put the 24 × 2 mm O-ring on the base cap. Join the cap to the sled with the 2 × 25 mm pin.
9. **Battery last.** Check the plug's + and - against the board with a multimeter. Slide the cell into its pocket from the back, lead the wires through the notch, and hold it with Kapton tape. Don't squeeze it. Snap the plug into its cradle.

**Check:** nothing touches the battery except its pocket and tape. Tests 2, 3 and 13 (part 1) pass with the sled still outside the shell.

## Stage 6: Close it up

1. Tuck every wire away from the crank. Turn the crank by hand once more.
2. Slide the whole cartridge up into the shell. Fit the two M2 × 6 screws through the base.
3. Push the head gently. The sled should lean very slightly and spring back. If the app shows pressure with nothing touching the head, sand the rear pad. If it rattles, add a layer of tape under the pad.
4. Glue the nose boot in with silicone.
5. **Fibers.** Cut two: about 109 mm for the violet light and 123 mm for the sensor. Polish both ends of each on 400, 1000, then 2000 grit until they shine.
6. Push both up into the clip from below. Lower the clip and fibers onto the nose together. The violet one goes to the LED, the other to the sensor. **Never force a fiber around a tight bend.**
7. Fit the clip's three M2 × 5 screws, then seal the screws and fiber holes with silicone.
8. Glue on the face plate, then the button pad.
9. Leave it a day to cure. Fit the USB plug.
10. **Lock the brush head on.** `CAD/Pictures/head_lock.png` shows the finished lock.
    1. Hold the collar on the neck, 2 mm above the neck's base, **with its open side facing the same way as the bristles**. Mark the neck through its two screw holes.
    2. Take it off. Drill a dimple at each mark, 2.1 mm wide and **1 mm deep, not through**. Put tape on the drill bit as a depth mark.
    3. Refit the collar. Tighten two M2 × 3 screws into the dimples until they sit just below its sides.
    4. Push the head down onto the drive tip. The collar goes between the clip's two cheeks.
    5. Slide the keeper into the cheeks' grooves from behind, over the collar. Lock it with two **M2 × 4** screws. Stop each one 1.3 mm below the surface. Fill both holes flush with silicone and **leave it a full day to cure**.
    6. Pull the head firmly and try to twist its neck. It should move less than 1 mm and turn only 2 or 3 degrees.

**Before every run,** check that both silicone plugs are whole and pull on the head. Never run it without the collar, the keeper and all four screws. To change heads, take out the keeper's screws and slide it off. Each new head needs its own dimples.

**Check:** do tests 3 to 8, then 9 to 11, 13 and 14.

## If something's wrong

| Problem | Try |
|---|---|
| Won't start on battery | Is USB still plugged in? It won't run while charging. Is the battery plug seated? |
| App can't find it | It sleeps after 3 idle minutes. Press the button once. Use Chrome, not Safari |
| Motor hums but the head doesn't move | Loose rocker screw, or the pin has left its slot |
| Stops after a second or two | It thinks it's jammed. See test 6 |
| Motor slows and stops but the brush still seems on | The fuse tripped. Switch off, wait a minute and find what jammed it |
| Red light always on | Zero the pressure in Settings with nothing touching the head, then check the rear pad |
| "No clear reading" | Rest the bristle tips on the tooth, polish the fibers again, dim the room |
| Clean and glowing spots score the same | Film missing or over the wrong part, or violet light leaking to the sensor. Check that the fibers aren't swapped |
| Can't scan | Do "Read a clean tooth" in Settings first, and charge above 3.7 V |
