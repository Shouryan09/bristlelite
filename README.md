# BristleLite

Code and build guides for a prototype smart toothbrush. It scans for red glow under violet light, brushes the worst zones longer, watches how hard you press, and talks to an app.

The code was written with Claude, an AI assistant.

**It's for model teeth on a bench. Don't put it in anyone's mouth.** `TEST_PROCEDURES.md` lists what would have to come first.

## Start here

1. **See the app now, no brush needed.** In Terminal, run `sh app/run.sh` from this folder, then open http://localhost:8080 in Chrome and choose the demo brush.
2. **Build it:** follow `BUILD_GUIDE.md`. Print only the fit gauge first.

## What's here

| File or folder | What it is |
|---|---|
| `BUILD_GUIDE.md` | Six stages, with a check after each |
| `PARTS_LIST.md` | What to buy, with prices |
| `TEST_PROCEDURES.md` | 14 tests with pass marks, and a results sheet |
| `DESIGN_SPEC.md` | How it works, wiring, Bluetooth details |
| `firmware/BristleLite/` | The code for the brush. `firmware/test/run.sh` tests it on your computer |
| `app/` | The app. `app/run.sh` starts it |

The guides mention a `CAD/` folder of print files, which is not in this repository.

## What's proven and what isn't

- **After a safety review**, the design got a motor fuse, a watchdog, and changes to the head and light clip. Those are meant to lower the risks, not remove them. Have someone qualified check it before you build or demonstrate it.
- **Checked on the computer:** firmware logic, app, part fits, strength estimates and slicing.
- **Compiled for the real board** without errors, but never run on one.
- **Not done yet:** nothing has been printed or built.
- **"AI" here** is a small model you train yourself with example readings. Until you do, its scores mean nothing.
- **Red glow isn't the same as plaque.** Don't claim it detects cavities or gum disease.
