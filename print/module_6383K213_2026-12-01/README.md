# One Sambucol module for bearing 6383K213: complete fresh print (1 Dec)

Everything printed for one module, normalized to **McMaster 6383K213** bearings (flange
Ø20.50 × 1.27, inner race 1.59 proud, from McMaster's drawing). Checked together with
`cad/variants/v2_v7_x2d/verify_module.py`: disc face 3.23 mm above the back plate (0.40 mm
running gap), full 6 mm gear mesh, no part or screw collides.

PLA, 0.20 mm layers, 3 walls, 15 % infill, no supports, unless noted. Elephant-foot
compensation 0.15 mm.

| File | On the bed | Notes |
| --- | --- | --- |
| `02_disc_sambucol_s70_back_face_down.stl` | as saved | 8 notches 10.85 × 2.83; D-bore for the 1/4" D-shaft |
| `03_backplate_6383K213_OPAQUE_front_face_down.stl` | as saved | **opaque** filament (the beam looks across the duct) |
| `04_stub_insert_columns_flange_down.stl` | as saved | two insert columns for the canister screws |
| `05_canister_FLIP_open_top_down.stl` | **turn over**: open top on the bed | |
| `06_stand_base_down.stl` | as saved | |
| `07_motor_mount_FLIP_front_wall_down.stl` | **turn over**: front wall on the bed | |
| `07_strap_FLIP.stl` | **turn over**: flat face on the bed | |
| `07_shaft_gear_gear_face_down.stl` | as saved | 100 % infill, 0.12–0.16 mm layers |
| `07_motor_gear_bore_035_1dot.stl` … `_065_4dot.stl` | as saved | 100 % infill; keep the tightest that pushes on by hand |

## Hardware

| Item | Qty |
| --- | --- |
| Bearing McMaster 6383K213 | 2 |
| 1/4" D-shaft 8632T139, 2" long (uncut) | 1 |
| Pololu micro metal gearmotor with encoder | 1 |
| M3 heat-set inserts: back plate 4 (stub bosses) + 2 (motor posts); stub 2 (columns) | 8 |
| M3 × 12: stub to back plate (2), motor mount to posts (2), stand to back-plate tabs (4) | 8 |
| M3 × 16: strap (2) | 2 |
| M3 × 10: canister ears into the stub's inserts (2) | 2 |
| M3 nuts: stand tabs (4, in the pockets), strap (2) | 6 |
| M3 × 6 set screw + nut: shaft gear | 1 each |
| IR break-beam pair, 3 mm | 1 |

**No washer and no spacers anywhere.**

## Key points (full steps: `print/overnight_2026-11-30/ASSEMBLY.md`)

1. Inserts in flush; nuts into the four tab pockets (tape them in).
2. **Front bearing:** body into the bore, flange on top, sitting flat on the square shoulder
   at the bottom of its recess (below the plate surface). **Rear bearing:** into the back of the tube, flange on the
   tube end.
3. Disc on the shaft (shaft end no higher than the disc's centre boss), shaft through both
   bearings. Shaft gear on behind, pushed against the rear bearing's inner race, set screw on
   the flat. **Check: disc face about 3.2 mm above the back plate's face, turns freely.**
4. Stub: 2 × M3 × 12 in the flange holes nearest the relief groove.
5. Motor gear lined up with the shaft gear (about 1.5 mm short of the motor shaft's end).
   Motor in the mount, **encoder connector up toward the shaft**. Mount to the posts first,
   then the strap.
6. Beam break, then the back plate into the stand (4 × M3 × 12 into the tab nuts).
7. Canister: key in the relief groove, ears on the stub's columns, 2 × M3 × 10.

Firmware: `PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SAMBUCOL_OPEN pio run -e motion`
(8 pockets, 45°). Load about 20 tablets for the functionality test.
