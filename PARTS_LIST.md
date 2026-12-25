# BristleLite parts list

For one working prototype, matched to the 3D design and the firmware. US dollars before shipping and tax, from 24 December 2026. **~** marks my estimate; the others came from shop listings and may have changed.

## Electronics

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Main board | Seeed XIAO nRF52840 **Sense**. [RobotShop](https://robotshop.com/products/seeed-studio-xiao-nrf52840-sense) | 1 | $16.82 | $16.82 | The plain version has no motion sensor. Bluetooth, charger and USB-C are built in |
| Color sensor | Adafruit AS7341 breakout. [4698](https://www.adafruit.com/products/4698) | 1 | $18.95 | $18.95 | |
| Brush motor | Pololu 10:1 micro metal gearmotor, MP 6 V. [2363](https://www.pololu.com/product/2363) | 1 | $23.95 | $23.95 | Not HP: that one could pull too much from this battery if it jams |
| Vibration motor | Adafruit mini motor disc, 10 mm. [1201](https://www.adafruit.com/product/1201) | 1 | $1.95 | $1.95 | |
| Motor driver | Pololu DRV8833 carrier. [2130](https://www.pololu.com/product/2130) | 1 | $10.95 | $10.95 | Older listings show $4.95 |
| Battery | 3.7 V 400 mAh LiPo with protection, 36 × 17 × 7.8 mm. [Adafruit 3898](https://www.adafruit.com/product/3898) | 1 | $6.95 | $6.95 | One reseller marks it retired. Any protected cell must be no larger than this |
| Force sensor | Interlink FSR 400 **Short**. [Interlink](https://www.interlinkelectronics.com/fsr-400-short) | 1 | $2.99 | $2.99 | Buy a spare; soldering heat can ruin the tail |
| Violet LED | 405 nm, 5 mm, 15° beam, such as VCC VAOL-5EUV0T4 | 2 | ~$1.00 | $2.00 | **405 nm only. Never UV-C** |
| Button | Tact switch, 6 × 6 × 5 mm | 1 | ~$0.30 | $0.30 | |
| Small LEDs | 3 mm: 1 red/green two-color, 1 red | 1 | ~$1.00 | $1.00 | |
| Resettable fuse | Bourns MF-R010 or Littelfuse 60R010: holds 0.10 A, trips at 0.20 A, body up to 7.4 × 3.1 × 12.7 mm | 2 | ~$0.50 | $1.00 | **Don't leave this out.** It's what protects a jammed motor. One is a spare |
| Small parts | 2N3904 transistor; resistors 33, 330 × 3, 1k, 10k × 2 ohm | 1 | ~$2.00 | $2.00 | |
| Wire and plugs | 30 AWG silicone wire, JST-PH battery plug, heat-shrink | 1 | ~$8.00 | $8.00 | |

Subtotal: **$97**

## Mechanical parts

| Part | What to buy | Qty | Each | Total | Notes |
|---|---|--:|--:|--:|---|
| Brush heads | Oral-B style round replacement heads | 1 pack | ~$12.00 | $12.00 | Buy these first: Stage 1 measures one |
| Shaft bearings | MR63ZZ (SMR63ZZ), 3 × 6 × 2.5 mm, stainless | 2 | $5.29 | $10.58 | [Zoro](https://www.zoro.com) lists 73 N of load. The upper one may see about 62 N, so don't use a cheaper one rated below 73 N |
| Brush shaft | **Hardened** stainless rod or dowel pin, 3 mm, at least 44 mm long | 1 | ~$4.00 | $4.00 | Ordinary soft 304 rod would bend |
| Crank pin | Stainless dowel, 2 × 8 mm | 1 | ~$0.50 | $0.50 | |
| Pivot rod | Stainless rod, 2 mm, cut to 25 mm | 1 | ~$1.00 | $1.00 | |
| Set screws | M2 × 3 mm, stainless, 7 needed; M2 × 4 mm, 2 needed; M2 × 5 mm, 3 needed | 1 kit | ~$7.00 | $7.00 | 0.9 mm hex key usually included |
| Cap screws | M2 × 6 mm countersunk, stainless | 2 | ~$0.30 | $0.60 | |
| Motor screws | M1.6 × 4 mm socket head | 2 | ~$0.50 | $1.00 | No longer than 4 mm |
| O-rings | NBR 70: 24 × 2 mm and 3 × 1 mm | 1 each | ~$1.00 | $2.00 | Inside diameter × thickness |
| Light fiber | Clear PMMA, 1.5 mm, 1 m | 1 | ~$3.50 | $3.50 | Enough for four tries |
| Yellow filter | Rosco #10 Medium Yellow gel. [Markertek](https://www.markertek.com) | 1 sheet | $12.00 | $12.00 | You need 5 × 5 mm. Ask your theater teacher for a scrap. I found no data for 405 nm, so test 7 decides |
| Pads | Domed silicone bumper 5 × 1.55 mm; soft silicone foam 1.7 mm thick | 1 each | ~$3.00 | $6.00 | |

Subtotal: **~$60**

## Printing

| Material | Used | Spool | Cost of what you use |
|---|--:|--:|--:|
| White PETG | 45.7 g | ~$20 | ~$0.91 |
| Teal PETG | 13.6 g | ~$20 | ~$0.27 |
| Navy PETG | 38.3 g | ~$20 | ~$0.77 |
| Navy TPU 95A | 1.5 g | ~$25 | ~$0.04 |

About **$2** of plastic for one set, or ~$85 if you have to buy all four spools. The colors are only for looks, so use what you have.

## Supplies

| Item | Cost |
|---|--:|
| Neutral-cure electronics silicone | ~$10 |
| Kapton tape | ~$6 |
| Epoxy, silicone grease, threadlocker | ~$15 |
| Navy acrylic paint | ~$2 |
| Fine sandpaper, 400 to 2000 grit | ~$6 |

Subtotal: **~$39**, less if you have some already.

## Total

| | |
|---|--:|
| Electronics | $97 |
| Mechanical | ~$60 |
| Plastic used | ~$2 |
| Supplies | ~$39 |
| **One prototype** | **~$198** |

Add shipping from several shops, and ~$85 if you need all four spools. For testing you also need a dental practice model (~$15 to $30) and eggs.

**This isn't the pitch's $10.40 a unit.** That would be a factory price for custom boards and molded parts in large numbers. This is one brush made from ready-made boards at shop prices. If judges ask, give both numbers and say which is which.
