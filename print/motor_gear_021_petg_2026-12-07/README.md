# Motor gear, PETG, bore +0.21 (7 Dec)

Three copies of the motor gear, with the bore chosen from the 7 Dec coupon (hole "21").

![Gears](gears_x3.png)

| File | What |
| --- | --- |
| `07_motor_gear_PETG_bore_021_x3.stl` | 3 gears on one plate, 30 mm apart |
| `07_motor_gear_PETG_bore_021.stl` | one gear |
| `step/07_motor_gear_PETG_bore_021.step` | one gear, for Onshape |

- **Bore:** Ø3.21 and 2.71 across the flat, on the motor's Ø3 D-shaft (2.5 across the flat),
  with a 0.5 mm lead-in at both ends. Otherwise this is the same gear as before: module 1.5,
  14 teeth, 6 mm wide.
- **Mark:** "21" is debossed on the top face, so these can't be mixed up with the earlier sets
  (dots, bars, squares).
- **Print:** PETG, 100 % infill, 0.12–0.16 mm layers, as saved (gear face down, "21" up). Use the
  same settings as the coupon.
- **Fit:** push the gear onto the shaft by hand with the flats lined up. If it is too tight, the
  coupon's next hole is +0.24.

The module's default bore (`MOTOR_BORE_CLEAR` in `cad/variants/v2_v7_module/build.py`) is still
+0.35. Once one of these fits, it changes to +0.21.

Rebuild: `python print/motor_gear_021_petg_2026-12-07/make_set.py`
