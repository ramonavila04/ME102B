# St John's Wort module: print set (5 Dec)

> **7 Dec:** print the motor mount from `print/motor_mount_m16_2026-12-07/` instead of
> `07_motor_mount_FLIP_front_wall_down.stl`. The motor screws to it with 2 × M1.6 × 3, so it
> cannot slide back along the mount.

This set is for the single beam break at the funnel spout (`cad/variants/v7_funnel_beam/`), so
the back plate has **no beam mount**. It keeps the 2 Dec heat-set stand tabs and the 6383K213
bearing seats.

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `02_disc_sjw_NO_HUB_back_face_down.stl` | PLA | as saved | 1 |
| `03_backplate_sjw_6383K213_NO_BEAM_front_face_down.stl` | PLA | as saved | 1 |
| `04_stub_sjw_insert_columns_flange_down.stl` | PLA | as saved | 1 |
| `05_canister_sjw_FLIP_open_top_down.stl` | PLA | **turn over** (open top on the bed) | 1 |
| `06_stand_base_down.stl` | PLA | as saved | 1 |
| `07_motor_mount_FLIP_front_wall_down.stl`, `07_strap_FLIP.stl` | PLA | **turn over** | 1 each |
| `07_shaft_gear_gear_face_down.stl` | PETG, 100 % infill | as saved | 1 |
| `07_motor_gear_PETG_bore_031..037_*sq.stl` | PETG, 100 % infill, 0.12–0.16 mm layers | as saved | 1 each (keep the tightest that pushes on by hand) |

- **PLA parts:** 0.20 mm layers, 3 walls, 15 % infill, no supports.
- **Overhang:** the back plate has 111 mm² (bridges and teardrop roofs only). The other parts have none.

## Hardware for this module

- 2 × 6383K213 flanged bearings.
- M3 × 6 heat-set inserts:
  - 4 in the stub bosses on the back plate;
  - 2 in the motor posts;
  - 4 in the stand tabs, pressed into each tab's outer face, flush;
  - 2 in the stub's columns.
- Screws:
  - stand to tabs: 4 × M3 × 10;
  - stub to back plate: 4 × M3 × 12;
  - motor mount to posts: 2 × M3 × 12;
  - motor to mount: 2 × M3 × 8;
  - strap: 2 × M3 × 16;
  - canister to stub: 2 × M3 × 10;
  - set screw and nut on the shaft gear.

## Checks (5 Dec)

- **Bearing seats:** Ø21.2 counterbore, flat flange shoulder 2.46 mm deep, bore Ø17.56. The front
  inner race is 0.40 mm proud, so the disc runs 0.40 mm off the plate with no washer. The disc
  face is about 4.6 mm above the back plate.
- **Interference:** none between parts or screws in the module (`verify_module.py sjw_nh`, V2_BEAM=0).
- **Firmware:** `-DMECH_PILL_SJW` (4 notches, 5 rpm, rock after 4 empty notches).

STEP files are in `step/`. The module and dispenser assemblies are
`cad/variants/v2_v7_x2d/assembly/module_sjw_nh.step` and `dispenser_sjw_nh.step`.
