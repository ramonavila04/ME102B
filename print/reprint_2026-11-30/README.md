# Reprint, 30 Nov: fit the team's BOM bearings and the motor shaft

Your bearings (BOM, McMaster 6383K213) are 1/4" bore × 11/16" OD (17.5 mm measured) and
flanged; the first set was drawn for an R4-ZZ (5/8" OD), which is not what was bought. The
motor gear's bore was too tight for the 3 mm D-shaft. Reprint these seven; every other part
from the overnight set is unchanged and still good.

| File | Replaces | Change |
| --- | --- | --- |
| `01_fit_coupon_BOM_bearing.stl` | 01 | bearing pockets Ø17.46 + 0 / 0.1 / 0.2 / 0.3 with a seat for the Ø20.4 × 1.1 flange; motor bores +0.15 / 0.25 / 0.35 |
| `03_backplate_sambucol_s70_OPAQUE.stl` | 03 | bearing pockets for the BOM bearing: front one has a conical seat for its flange, the tube is bored straight through (the flanges locate both bearings) |
| `07_motor_gear.stl` | 07 motor gear | bore +0.35 over the 3 mm D-shaft (your coupon's "35" hole) |
| `07_spacer.stl` | 07 front spacer | bore +0.30 over the 1/4" shaft (slides freely, coupon "0.3"); Ø9.2 outside |
| `07_motor_mount.stl`, `07_strap.stl` | 07 motor mount, strap | strap screws are now M3 × 8 (you have no M2): Ø3.4 holes in the strap, Ø2.5 pilots in wider (7 mm) ears |
| `05_canister_sambucol_s70_crushribs_FLIP_open_top_down.stl` | 05 canister | four crush ribs on the cap slab (0.15 mm into the bore, all clear of the relief groove): press it into the stub and it holds by friction, no glue (flip: open top on the bed) |
| `07_rear_spacer.stl` | 07 rear spacer | bore +0.30 (slides), Ø9.2 outside, 1.1 mm longer, so the shaft gear clears the rear bearing's flange |

Print the coupon first and check: the bearing presses in by thumb or vice and stays, its
flange sits flat in the seat; the motor shaft pushes into one of the motor bores with light
force. If the best fit is not the "0.1" bearing pocket or the "25" motor bore, tell Claude
which one fitted and the back plate and gear are regenerated to match.

Assembly changes:
- **Front bearing:** from the disc side, body into the bore, flange on top, down in its recess (flange below the plate surface, inner race about flush with the plate face).
- **Rear bearing:** press it in from the back, until its flange sits on the end of the tube.
- **Shaft:** the BOM 1/4" D-profile shaft (McMaster 8632T139, 11/17 order) has its flat along
  its whole length, so there are no flats to file. Its flat is 1/8" wide, about 5.9 mm across
  (listing); the disc's D-bore is cut for that (the next disc file). Cut it to about 41 mm or use it longer: extra length just sits behind the
  shaft gear.
- **Optional collar:** a BOM shaft collar (9414T6) behind the shaft gear adds a second grip.

Firmware for the Sambucol disc now rocks every 4 empty pockets (was 8):
`PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SAMBUCOL_OPEN pio run -e motion`.

Coupon results used (30 Nov, X2D): bearing pocket +0.10 (unchanged), motor D-shaft +0.35,
1/4" shaft +0.30 to slide (spacers) and +0.20 snug (shaft gear; the disc follows next).
