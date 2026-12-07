# Assumptions and gaps

Each item says what is missing, what was assumed instead, and how to close it.
Items marked **MEASURE** need a team member with calipers or a bench supply.

## Evidence

| # | Gap | Assumption | How to close |
| --- | --- | --- | --- |
| A1 | No jam videos or photos. The Drive videos (IMG_4151–4153, IMG_4298/4299, MOTOR_VIDEO and the sensor tests) could not be downloaded here: Drive downloads are blocked by the network proxy, and the files are 9–264 MB. The team also said it has no jam clips. P4 describes clips 1 and 2 as moving "smoothly by hand". | The sim check (PLAN 4.3) is checked against the team's verbal description ("jams in several places, not consistent") and the P3 note that the plate-to-canister gap lets pills wedge. Neither is a measured jam location. | Record 10 cycles per pill on the current prototype and note each jam's location (canister rim, pocket, brush, drop hole or chute). Compare against the V0 jam-site table in `results/`. |
| A2 | Real pill dimensions are not recorded anywhere. | `iron` (Nature Made Iron 65 mg): Ø 9.5 × 5.0 mm, 0.40 g, round biconvex. This is an estimate for a small coated mineral tablet, not a measurement. "Nature Valley" in chat is taken to mean Nature Made. | **MEASURE** 10 tablets (diameter, thickness, mass); put the mean ± 3σ in `sim/pills.py`, then rerun `make cad sim`. |
| A3 | Other pills in the envelope. | `small` Ø 6.0 × 2.8, `caplet` 19.0 × 8.5 × 6.5, `cap0` size-0 capsule 21.7 × Ø 7.65. These are typical values for the class, not specific products. `docs/PILL_SHAPES.md` compares them with published sizes of everyday products: capsule sizes are standard, but no source gives tablet widths or thicknesses. | Replace them with the team's actual products if they are known. |
| A4 | Which Onshape tab is current. | The synced assembly `Pill_Dispenser_Clip_On_Canister` (2026-11-09) is the prototype that jams. Parts named `REFERENCE_ONLY_Flexible_Bristles` are modelled as a real compliant brush. | Confirm that the printed prototype matches this tab and has a physical brush. |
| A5 | Scope. | One canister and one pill type per module, dispensing one pill per command. A six-pill system is six modules (or one motor per module, as in the research doc). | The team confirms the scope. |

## Motor and drive

| # | Gap | Assumption | How to close |
| --- | --- | --- | --- |
| M1 | The Pololu #5229 spec page is blocked from this machine. | 12 V no-load speed 35 rpm (BOM note). The sim limits torque to 1.0 N·m, Pololu's recommended maximum for micro-metal gearboxes (10 kg·cm), not the higher stall torque. Gear ratio 1000.0:1 exactly as computed in the firmware (≈ 986.4:1), 12 CPR, so 11 836.9 counts per output turn. | **MEASURE** no-load rpm at 12 V with the encoder test (`pio run -e motor-tb6612`). |
| M2 | Motor driver. | TB6612FNG (BOM and P4). The DRV8833 in the old source program is not used. | — |
| M3 | Board. | Original Adafruit HUZZAH32 (product 3591), per the BOM and repo. P4 lists a "Feather ESP32 V2"; if that is the board, pin numbers change (see `docs/hardware.md`). | Check the silkscreen on the board. |

## Simulation

| # | Gap | Assumption |
| --- | --- | --- |
| S1 | Friction of PLA against coated tablets. | μ drawn uniformly from 0.20–0.60 per trial, separately for pill–part and pill–pill contacts. Static and kinetic are equal, which MuJoCo requires. |
| S2 | Pill stiffness and crushing. | Pills are rigid; MuJoCo's soft contact gives about 0.05 mm of effective compliance. A real pill can chip instead of stalling, so the sim's jam count is a lower bound on damage events. |
| S3 | Brush bristles. | Modelled as 12 hinged flaps with torsional springs, tuned so the tip deflects 3 mm under 0.05 N. The real stiffness is unknown. |
| S4 | Jam definition. | Rotor speed below 10 % of command for more than 0.3 s, or the cycle not finishing within 3× nominal time. Any stall is a jam, even if a reverse-and-retry would clear it. |
| S6 | Collision shapes. | Each part is collided as convex pieces that never protrude more than 0.15 mm beyond the CAD surface near the pills (0.25 mm on back plates and hoppers, up to 0.6 mm on canister walls far from the mechanism). An earlier version bounded only the average and let slivers protrude up to 1.45 mm; all results from it were discarded. |
| S5 | Printed clearance. | A clearance in the CAD is the as-modelled gap. The sim uses the as-modelled gap. A real print can be 0.1–0.2 mm tighter on each side. |

## Electronics

| # | Gap | Assumption |
| --- | --- | --- |
| E1 | Pin conflicts. | `potentiometer_code_to_screen.ino` (Drive, 2026-11-08) uses GPIO32 for the potentiometer and GPIO13 for TFT D/C. `include/pins.h` uses GPIO32 for motor enable and GPIO13 for the LED. The integrated pin map reassigns pins; see `docs/wiring.md`. |
| E2 | Wokwi. | `wokwi.com` is blocked from this machine, so firmware logic is verified with PlatformIO native unit tests instead of a Wokwi run. |
| E3 | RTC. | Adafruit #3013, a DS3231 on I²C, with a CR1220 cell as listed on BOM Sheet3. |
| E4 | Display. | Adafruit #1770, a 2.8" ILI9341 TFT on SPI, as in the team sketch. The 3" IPS from the P3 slides is not used. |

## V7 module, chute and pill cup

| # | Gap | Assumption | How to close |
| --- | --- | --- | --- |
| V1 | V7 geometry. | Funnel post, weighing tray and front panel positions are read from `cad/onshape/V7_Pill_Dispenser_Heat_Inserts.step`. No V7 part has been measured. | **MEASURE** the three funnel post positions and the tray pocket (51 × 22.8 mm) on the printed V7 before printing the chute. |
| V2 | Printed spur-gear mesh. | Mesh stiffness 158 N·m/rad (ISO 6336 steel value scaled by E), damping ratio 0.2, efficiency 0.9, backlash 3° (worst case). None is measured. | Turn the disc by hand and read the backlash at the gear pitch circle (3° = 0.55 mm). |
| V3 | Motor held along its axis. | 7 Dec: 2 × M1.6 × 3 screw the gearbox face to the mount's 3 mm front wall (heads sunk on the gear side), so the motor cannot slide back. The strap's 0.6 mm rib still clamps it sideways. The drawing does not give the tapped holes' depth; the screws go 1.6 mm in. | Thread an M1.6 × 3 into a bare motor by hand: it should seat on its head with the output shaft still turning freely. |
| V4 | Pill cup on the scale. | The cup (about 7 g of PLA at 100 % infill) sits on the weighing tray and is tared out. With 4 iron pills, the TAL221's load is under 10 g of its 100 g range. | Tare with the empty cup, then check the reading for one pill. |
| V5 | Drop simulation scope. | Pills are released one at a time from a seated pocket position with random speed (0–65 mm/s), tilt and spin; parts are rigid, and the enclosure is cropped to the region pills can reach. | Drop 20 pills of each kit by hand through the printed chute and count those that miss the cup. |

## Test pills, X2D housing (29 Nov)

| # | Gap | Assumption | How to close |
| --- | --- | --- | --- |
| P1 | St John's Wort capsule. | 21.75 mm × Ø7.75 mm measured by the team. Tolerance (±0.10 Ø, ±0.30 length) and mass (0.50 g) are assumed. The V2 capsule kit is experimental: never through a full campaign. | Weigh 10 capsules; measure 10 for spread. |
| P2 | Sambucol Black Elderberry tablet. | Ø10 × 4.2 mm measured by the team. Band (straight edge) height 2.2 mm, tolerance ±0.15 and mass 0.40 g are assumed. | Measure the straight edge with calipers; weigh 10 tablets. |
| X1 | Printer. | Bambu Lab X2D single-nozzle volume 256 × 256 × 260 mm (retailer and reseller spec sheets). | Check the slicer's plate size for the installed nozzle setup. |
| X2 | Team's drive parts. | Shaft Ø6.35 × 47.5 mm and coupler Ø10.75 × 20 mm come from the partner's 26 Nov build guide, not a measurement here. The geared module needs flats at 0–8.4 mm (disc) and at 37.4 mm (gear set screw) from the front end; a longer shaft just sticks out behind the gear. | Measure the shaft and look for its flats. |
| X3 | Thread-forming screws. | M3 × 12 thread-forming screws for plastics into Ø2.5 pilots in the back-plate tabs (5 mm of engagement). | Drive one into the fit coupon or a test tab first. |
| X4 | Lower-body joint. | Dovetails with 0.2 mm clearance, no fastener: the lobe is held down by its own weight and the weighing station. | Dry-fit; add a drop of CA if it lifts. |
| X5 | BOM bearing (McMaster 6383K213). | Bore 1/4" and OD 11/16" measured by the team (6.5, 17.5 mm). Flange Ø20.4 × 1.1 mm measured by the team. Width 1/4" (6.35 mm) is from a catalogue listing (mcmaster.com is blocked here). | Measure the width. |
| X6 | BOM D-profile shaft (McMaster 8632T139). | Ø1/4" (−0.003" to 0), flat 1/8" wide: 5.92 mm across the flat from the listing, **5.9 mm measured by the team**. The disc's D-bore is cut for that plus the team's snug fit (+0.20). | Closed. |

## Bearing and shaft from McMaster's drawings (1 Dec)

- Module 1 runs **6384K342**: flange Ø0.813" × 0.060" (20.65 × 1.52), race 0.375" vs ring 0.313" (1.58 proud),
  body 0.688" (17.48). The team also has 12 × 6383K213 (below). The CAD selects one with V2_BEARING
  (default 6383K213); `print/reprint_2026-12-01/` has a back plate for each.

- Bearing 6383K213: housing bore 0.690" (17.53), flange Ø0.807" × 0.050" (20.50 × 1.27),
  outer ring incl. flange 0.250" (6.35) wide, inner race 0.312" (7.92) wide, so it stands
  1.59 mm proud on the flange side. These replace the team's caliper values (20.4 × 1.1, ~1.45).
  The back plate's flange recess is Ø21.0 × 1.19 deep so the race holds the disc 0.4 mm off
  the plate with no washer.
- Shaft 8632T139: Ø0.250" +0/−0.003, flat 0.125" wide → 5.93 mm across the flat (design 5.92).
- Gearmotor (Pololu micro metal gearmotor, 12 CPR encoder; Pololu dimension drawing of 3 Apr 2024,
  received 7 Dec): gearbox 12.0 × 10.0, **12.5 mm long for 1000:1** (9 for other ratios), output shaft
  Ø3 D (2.5 across the flat) **10 mm** long behind a Ø4 × 0.7 boss, overall length **36 mm max** with the
  encoder (was modelled 32.5), 2 × M1.6 tapped holes in the gearbox face at ±4.5 mm from the shaft; the encoder board is 13.6 × 13 (3 mm proud of the 10 mm body on the connector side).
  Checked in CAD: connector side up (toward the shaft) clears everything; facing the base it
  hits the stand (93 mm³). The motor gear is aligned with the shaft gear 1.5 mm short of the
  shaft end, not flush.

## I1. Nature Made Iron 65 mg, measured (1 Dec)

Team calipers: Ø8.1 × 5.0 mm. The straight-side (band) height is not measured: 3.0 mm assumed
for kit `iron_nm`; mass 0.40 g assumed (as the old estimated `iron` kit). Weigh one tablet and
measure the band before trusting the scale threshold and the pocket depth.
