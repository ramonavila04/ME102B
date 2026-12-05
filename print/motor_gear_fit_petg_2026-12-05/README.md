# Motor gear fit set, PETG (5 Dec)

From the 4 Dec assembly: the +0.35 mm gear was slightly loose on the motor's 3 mm D-shaft.
This set is centred on +0.35, in 0.02 mm steps. Each gear has **square pits** on its top face
(the earlier sets used dots and bars), so the sets can't be mixed up.

| File | Bore Ø (shaft 3.00) | Across the flat (shaft 2.50) | Marks |
| --- | --- | --- | --- |
| `07_motor_gear_PETG_bore_031_1sq.stl` | 3.31 | 2.81 | 1 square (tightest) |
| `07_motor_gear_PETG_bore_033_2sq.stl` | 3.33 | 2.83 | 2 squares |
| `07_motor_gear_PETG_bore_035_3sq.stl` | 3.35 | 2.85 | 3 squares (same as the gear you have) |
| `07_motor_gear_PETG_bore_037_4sq.stl` | 3.37 | 2.87 | 4 squares |

Print all four in PETG at 100 % infill, 0.12–0.16 mm layers, gear face down (pits up), with the
same settings as the gear you tested. Keep the tightest gear that pushes onto the shaft by hand
with no rotational play. Each bore has a 0.5 mm lead-in at both ends. STEP files are in `step/`.

The 1/4" output-shaft gear is a different part. Its bore is +0.20 (`SHAFT_SNUG`), and this
set does not change it.

Rebuild: `python print/motor_gear_fit_petg_2026-12-05/make_set.py`
