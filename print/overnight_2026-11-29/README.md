# Overnight print set (29 Nov): one Sambucol test module on a Bambu X2D

PLA, 0.4 mm nozzle, 0.20 mm layers, 3 walls, 15 % infill unless noted. No supports on any
plate in folders 1–3. All parts are saved in their print orientation except the canister.

| Plate | Folder | What | Notes |
| --- | --- | --- | --- |
| A (first, short) | `1_first` | fit coupon | Check the bearing pockets, insert holes and bores against your bearings, inserts, shaft and motor before plate B. |
| B | `2_module_x1` | disc, back plate, stub, canister, stand, gears, motor mount, strap, spacers | **Back plate in an opaque colour** (the beam looks through its duct). **Canister: flip it so the open top is on the bed.** Gears (`07_shaft_gear`, `07_motor_gear`): 100 % infill and 0.12–0.16 mm layers (per-object settings); print a second pair as spares. |
| C | `3_chute_set` | chute, pill cup, 3 brackets | Only to test in the V7 housing (replaces the funnel). |
| D–F (optional) | `4_housing_optional` | new deck (modules screw down from above), lower body in two halves | Only to rebuild the housing on the X2D. The two lower-body halves need supports where the original V7 lower body did. |

Firmware for this disc (8 pockets, 45°): `PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SAMBUCOL_OPEN pio run -e motion`.
Hardware and assembly: `cad/variants/v2_v7_x2d/README.md`.

Disc: `sambucol_s70`, an open notch 70 % of the tablet's thickness deep (2.83 mm): a flat
tablet sits in it, but a tablet standing on edge is top-heavy and falls out, so two can't ride
up together. In the 40-trial hard case (4 tablets) it gave 120/120 good doses, against
119/120 for the 3.75 mm notch and 116/120 for the closed pocket (`results/sambucol_stress.md`).
Files 02–05 are a matched set (the disc depth moves the back plate and stub); never mix them
with another kit's. The 200-trial campaign runs overnight.
