# Nature Made Iron module: print set (2 Dec, final)

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `02_disc_iron_nm70_back_face_down.stl` | PLA | as saved | 1 |
| `03_backplate_iron_6383K213_BEAM_MOUNT_front_face_down.stl` | PLA, **opaque** | as saved | 1 |
| `04_stub_iron_insert_columns_flange_down.stl` | PLA | as saved | 1 |
| `05_canister_iron_FLIP_open_top_down.stl` | PLA | **turn over** (open top on the bed) | 1 |
| `06_stand_base_down.stl` | PLA | as saved | 1 |
| `07_motor_mount_FLIP_front_wall_down.stl`, `07_strap_FLIP.stl` | PLA | **turn over** | 1 each |
| `07_shaft_gear_gear_face_down.stl` | PETG, 100 % infill | as saved | 1 |
| `07_motor_gear_PETG_bore_015..030_*bar.stl` | PETG, 100 % infill, 0.12-0.16 mm layers | as saved | 1 each (keep the tightest that pushes on by hand) |
| `07_dowel_cap_x4_closed_end_down.stl` | PLA | as saved (4 caps) | 1 |

PLA parts: 0.20 mm layers, 3 walls, 15 % infill, no supports.

Hardware for this module:
- 2 × 6383K213 flanged bearings.
- M3 × 6 heat-set inserts:
  - 4 in the stub bosses on the back plate;
  - 2 in the motor posts;
  - **4 in the stand tabs** (new: pressed into each tab's outer face, flush);
  - plus the stub's own 2.
- Screws:
  - stand to tabs: 4 × **M3 × 10**;
  - stub to back plate: 4 × M3 × 12;
  - motor mount to posts: 2 × M3 × 12;
  - motor to mount: 2 × M3 × 8;
  - strap: 2 × M3 × 16;
  - canister to stub: 2 × M3 × 10;
  - set screw and nut on the shaft gear.
- Beam break (only if you count at the module): the Adafruit 2167 pair, 2 wood dowels Ø2.3 × 13.5 mm, 2 caps.

Checks:
- Bearing seats: Ø21.2 counterbore, flat flange shoulder 2.46 mm deep, bore Ø17.56. Front inner race
  0.40 mm proud, so the disc runs 0.40 mm off the plate with no washer.
- Disc face about 3.8 mm above the back plate.
- Firmware: default build (8 notches, 25 rpm).

Details and fitting steps: `../README.md`.
