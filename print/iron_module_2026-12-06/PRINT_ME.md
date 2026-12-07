# Nature Made Iron module: print set (6 Dec)

> **7 Dec:** print the motor mount from `print/motor_mount_m16_2026-12-07/` instead of
> `07_motor_mount_FLIP_front_wall_down.stl`. The motor screws to it with 2 × M1.6 × 3, so it
> cannot slide back along the mount.

This set is for the single beam break on the chute, so the back plate has **no beam mount**. It
keeps the heat-set stand tabs and the 6383K213 bearing seats. It is the same as the 2 Dec iron
set except for the back plate and the motor gears.

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `02_disc_iron_nm70_back_face_down.stl` | PLA | as saved | 1 |
| `03_backplate_iron_6383K213_NO_BEAM_front_face_down.stl` | PLA | as saved | 1 |
| `04_stub_iron_insert_columns_flange_down.stl` | PLA | as saved | 1 |
| `05_canister_iron_FLIP_open_top_down.stl` | PLA | **turn over** (open top on the bed) | 1 |
| `06_stand_base_down.stl` | PLA | as saved | 1 |
| `07_motor_mount_FLIP_front_wall_down.stl`, `07_strap_FLIP.stl` | PLA | **turn over** | 1 each |
| `07_shaft_gear_gear_face_down.stl` | PETG, 100 % infill | as saved | 1 |
| `07_motor_gear_PETG_bore_031_1sq.stl`, `..._033_2sq.stl` | PETG, 100 % infill, 0.12–0.16 mm layers | as saved | 1 each; keep the tighter one that pushes on by hand (your current gear is +0.35) |

- **PLA parts:** 0.20 mm layers, 3 walls, 15 % infill, no supports.
- **Overhang:** the back plate has 111 mm² (bridges and teardrop roofs only). The other parts have none.

## M3 × 6 heat-set inserts (12)

- Back plate: 4 in the stub bosses, 2 in the motor posts, and 4 in the stand tabs (pressed in
  from each tab's outer face, flush).
- Stub: 2 in its columns.

## Screws

- Stand to tabs: 4 × **M3 × 10** (not 12).
- Stub to back plate: 4 × M3 × 12.
- Motor mount to posts: 2 × M3 × 12.
- Motor to mount: 2 × M3 × 8.
- Strap: 2 × M3 × 16.
- Canister to stub: 2 × M3 × 10.
- Set screw and nut on the shaft gear.

Bearings: 2 × 6383K213.

## Checks (6 Dec)

- **Bearing seats:** Ø21.2 counterbore, flat flange shoulder 2.46 mm deep, bore Ø17.56. The disc
  runs 0.40 mm off the plate with no washer. The disc face is about 3.8 mm above the back plate.
- **Interference:** none between parts or screws (`verify_module.py iron_nm70`, V2_BEAM=0).
- **Firmware:** default build (8 notches, 25 rpm).

STEP files are in `step/`.
