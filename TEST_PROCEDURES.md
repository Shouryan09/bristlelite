# BristleLite test procedures

Do these in order. Each has a pass mark. If one fails, fix it before moving on, and write down every result, including failures. The pass marks are my engineering choices, not a published standard, unless the test says otherwise.

**This is a bench prototype. Don't put it in anyone's mouth.** Tests 7 to 9 use eggshells and model teeth. "Before anyone uses it" at the end lists what would have to come first.

**You need:** multimeter, kitchen scale (1 g steps), calipers, phone with slow-motion video, small screwdriver, brown and white eggs, a dental practice model (typodont), Chrome on a computer.

## Safety while testing

- **Violet light:** never look into the LED or the fiber tips, and don't point them at anyone. Look at the lit surface from the side.
- **Battery:** don't pinch, pierce or solder near the bare pouch. If it swells, gets hot or smells, disconnect it, move it outside onto concrete, and don't use it again. Never charge it unattended.
- **Water:** never open, charge or plug in the brush while it's wet.

## Part A: before the battery goes in

### 1. Wiring check
Battery disconnected, USB unplugged.

| Measure | Pass |
|---|---|
| Battery + pad to battery - pad | No beep on the continuity setting |
| 3V3 to GND | No beep |
| Violet LED: 33 ohm resistor in series | 31 to 35 ohm |
| D7 to transistor base | About 1000 ohm |
| Battery plug polarity against the board's + mark | Matches. **Check twice**, because plugs from different makers are wired either way round |

### 2. Power and battery reading
1. Plug in USB only. Upload the sketch and open the Serial Monitor. It should say both sensors are `ok`.
2. Connect the battery. Compare the `battery` figure with the multimeter at the battery pads.
3. Set `BATT_SCALE` in the sketch to multimeter volts / reported volts and upload again.

**Pass:** within 0.03 V afterwards. No part feels warm after 5 minutes.

## Part B: motion

### 3. Button, modes and charging lockout
| Do | Pass |
|---|---|
| Unplug USB, press once | Rotary starts |
| Hold 1 second, twice | Changes to vibration, then both |
| Press once | Everything stops |
| Start it, then plug in USB | Stops within 1 second |
| Press the button while plugged in | Nothing moves. **If it moves, stop and fix this first** |

### 4. Swing and speed
Stick a paper pointer on the head and film it in slow motion against a printed protractor.

**Pass:** total swing 46 to 58 degrees; speed 15 to 28 full swings a second on a battery over 3.9 V; no clicking or rubbing. The calculated values are about 52 degrees and 22 a second.

That is slower than a shop-bought round-head brush. The motor was picked to be gentle on a small battery.

### 5. Pressure
1. Plug in USB so the motor can't run. Open the Serial Monitor and note the `raw` number with nothing touching the head.
2. Rest the handle level on a block and press the bristles down on the scale. 100 g is about 1 N.
3. Note `raw` at 0, 100, 150, 200, 250, 300 and 400 g, going up and then back down. Repeat 3 times.
4. For each, divide newtons by (raw - raw at zero). Put the average in `FORCE_N_PER_G` and upload.

| Check | Pass |
|---|---|
| Reading at 1.5 N and 2.5 N | Within 0.4 N of the scale |
| Going up against coming down | Within 0.5 N |
| Red light | On between 2.2 and 2.9 N, off again below 2 N |
| Motor | Slows at the red light, stops at about 4 N |

### 6. Jam and light cut-offs
Two things must work even when the code doesn't: the fuse in the motor wire, and the watchdog.

**Part 1, on the breadboard, before the motor goes in the handle.** Put the multimeter (amps setting) in the motor wire, in series with the fuse. Use a fully charged battery.

| Do | Pass |
|---|---|
| Run the motor freely for 2 minutes | Stays under 0.10 A |
| Hold the shaft still with taped pliers in rotary mode, moving the breadboard gently so the code can't notice | Current falls below 0.05 A within 60 seconds, and the motor stays touchable (under 50 °C) |
| Repeat in "both" mode | Same |
| Hold it jammed for 4 minutes, with the fuse wrapped as in the build guide and a thermometer probe taped to it | The outside of the fuse stays under 60 °C |
| Switch off, wait 1 minute, start again | Runs normally |

**If the fuse doesn't trip, stop.** Don't close the handle until it does. If it trips in normal running, ask before fitting a bigger one: a bigger one may never trip.

**Part 2, light.** Start a scan with the LED pointed at a wall. Pull the color sensor's 3V3 wire while the light is on. **Pass:** the light goes off within 1 second and stays off, the app says the light sensor stopped answering, and the button still works. Plug the wire back in and press the board's reset button before each repeat. Do it 10 times.

**Part 3, in the finished brush.**
1. Hold the head still with taped pliers, 5 times in each of the three modes, once with the handle clamped and the rest while moving it as if brushing.
2. Then brush a model for 2 minutes normally, 5 times.

**Pass:** the motor stops pushing within 60 seconds every time, the handle never feels hot, and it never stops by itself in normal brushing. In rotary mode with a steady handle the code should stop it within 3 seconds. If that fails, raise `STALL_VIB_G` in `brush_core.h`; if it stops by itself, lower it. Serial Monitor's `shake` figure shows what the handle feels. Vibration mode doesn't use the gearmotor, so there just check nothing gets hot.

## Part C: light sensing

### 7. Does it see red glow at all?
Brown eggshell contains protoporphyrin, a pigment that glows red under violet light, like the pigments in some older plaque. White eggshell has very little.

1. In a dim room, use a white eggshell for **Settings > Read a clean tooth**.
2. Take 10 "clean" readings on white shell and 10 "plaque" readings on brown shell, moving to a new spot each time. Hold the fiber ends 10 mm away, at a slant. In the finished brush, just rest the bristle tips on the shell.
3. Press **Train** and note the numbers.

**Pass:** right at least 90% of the time. If not, check in this order: fibers polished flat, yellow filter over the sensor and not over the LED, LED facing its fiber, no violet light leaking directly from the LED to the sensor. **This is the biggest unknown in the design:** the light travels about 10 mm each way, so the signal may be too weak. Find out on the breadboard, before you print the rest.

### 8. Distance and room light
In the finished brush, repeat on brown shell with the bristle tips just touching, pressed in 2 mm, and held 2 mm and 5 mm off. Then touch again with a bright lamp on.

**Pass:** touching, pressed in and 2 mm off agree within 15 points. At 5 mm off or in bright light it may give no reading, but it must not give a confident wrong one.

### 9. Blind test on model teeth
This is the number to quote to judges.

1. Mix brown eggshell powder into clear nail varnish. Paint it on half of 40 numbered spots on the model, and plain varnish on the other half. Have someone else pick which and keep the list.
2. **Don't train on any of these spots.**
3. Take one reading at each and write down plaque (50 or more) or clean.
4. Compare with the list.

| | Really painted | Really plain |
|---|---|---|
| Brush said plaque | | |
| Brush said clean | | |

Report both: painted spots found / 20, and false alarms / 20. **Pass for a prototype:** at least 16 found and at most 4 false alarms.

This shows the sensor and model work on a known glowing target. It does **not** show that they find plaque in people.

## Part D: the whole brush

### 10. Automatic adjustment
Paint only one zone of the model (say lower left, inside). Scan, then brush.

**Pass:** that zone gets the worst grade and at least 4 seconds more than a clean zone, 5 runs out of 5.

### 11. Bluetooth and app
| Do | Pass |
|---|---|
| Connect 10 times | Works at least 9 times |
| Walk away | Still connected at 5 m |
| Switch Chrome's Bluetooth off during brushing | The brush finishes on its own; the app says it disconnected |
| Reconnect | Clean-tooth reading and training are still there |

### 12. Splashes
**Do this during the build, after Stage 4, before any electronics go in.**

1. Put the sled with its shaft and seals into the shell, with dry tissue around it. Fit the boot, clip, two scrap fibers and base cap, sealing them as in Stage 6. Tape over the charging opening.
2. Hold it nose-down, then upright, under a gentle shower for 5 minutes each.
3. Dry the outside, open it and look at the tissue. Peel off the silicone and clean the parts.
4. After the charging port is sealed in Stage 5, with the battery not connected: fit the USB plug and stand the base cap in 3 mm of water for 5 minutes. Look inside the cap.

**Pass:** completely dry. This is a splash check, not a rating. Printed plastic can seep between layers, so never put the brush under water.

### 13. Charging and battery life
1. Charge from about 3.6 V with a phone charger while you watch. **Pass:** ends at 4.15 to 4.22 V, and the handle stays below 40 °C.
2. Run 2-minute sessions until it stops. **Pass:** at least 20 sessions. My estimate is 30 to 45.
3. Leave it asleep for 7 days. **Pass:** loses less than 0.10 V. If it loses more, remove the small power LED on the color sensor board.

### 14. Strength
| Do | Pass |
|---|---|
| Press sideways on the head with 1 kg (10 N) for 10 seconds, each direction | Nothing cracks or stays bent |
| With the head locked on and wet, hang 3 kg (30 N) from its neck for 10 seconds, pulling straight off. Stand clear and catch the weight | Moves less than 1 mm; no cracks in the collar, keeper or clip |
| Take the head off and lock it back on 10 times, then repeat the pull | Same. **If the head or any lock part comes off, don't run the brush** |
| Twist the neck by hand | Turns no more than 3 degrees |
| Run it for 10 minutes, then check all four lock screws | None has moved |
| Drop from 1 m onto wood, on its side and its base, **battery out** | Shell stays closed; no loose or sharp pieces |

## Before anyone uses it

Passing everything above is not enough for use in a mouth. It would also need:

- **Mouth-safe materials.** Ordinary printed plastic has gaps that hold bacteria, and the filament isn't certified for this. The light clip and drive tip would have to be made from a biocompatible medical resin or molded.
- **A light safety check** of the violet output by someone with the right meter (the usual standard is IEC 62471).
- **Electrical and battery checks** by a qualified lab, and proper waterproofing.
- **Permission for any test with people.** School science fairs normally require review-board approval and consent *before* you start. Ask your teacher or advisor.
- **FDA review.** In the US, devices that detect cavities with fluorescence are regulated as Class II and go through FDA's 510(k) process ([FDA product code NBL](https://www.accessdata.fda.gov/scripts/cdrh/cfdocs/cfpcd/classification.cfm?id=NBL)). Get advice before saying it detects cavities, plaque or gum disease.

## What the science supports

- Bacteria from the mouth make pigments (porphyrins) that glow red, with peaks at about 632 and 701 nm. The color sensor's 630 and 680 nm channels sit near those peaks. [Porphyrin study, Caries Research 2023](https://karger.com/cre/article/57/1/74/840860/Fluorescence-Spectroscopy-Shows-Porphyrins)
- Red glow is **not** the same as plaque. Search summaries of clinical studies describe only a weak-to-moderate link, people whose plaque never glows, and glow that fades under the light. I couldn't open those studies to confirm the figures, so read them before quoting any: [study 1](https://link.springer.com/article/10.1007/s00784-016-1761-z), [study 2](https://link.springer.com/article/10.1186/s12903-017-0472-4), [fading](https://livrepository.liverpool.ac.uk/id/eprint/1442).

## Results sheet

| Test | Date | Result | Pass? | What I changed |
|---|---|---|---|---|
| 1 | | | | |
| 2 | | | | |
| 3 | | | | |
| 4 | | | | |
| 5 | | | | |
| 6 | | | | |
| 7 | | | | |
| 8 | | | | |
| 9 | | | | |
| 10 | | | | |
| 11 | | | | |
| 12 | | | | |
| 13 | | | | |
| 14 | | | | |
