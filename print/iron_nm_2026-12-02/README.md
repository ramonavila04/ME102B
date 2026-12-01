# One Nature Made Iron module (8.1 × 5.0 mm tablet) for bearing 6383K213 (2 Dec)

Same module as the Sambucol set (`print/module_6383K213_2026-12-01/`). Only four parts are
specific to the tablet: the **disc, back plate, stub and canister**. Stand, gears, motor
mount and strap are the same files as the Sambucol set and are copied here so the folder is
complete.

The checks below come from `cad/variants/v2_v7_x2d/verify_module.py iron_nm70`:
- every part is watertight with walls of at least 1.19 mm;
- the disc face is 3.79 mm above the back plate, with a 0.40 mm running gap and no washer;
- the gears mesh across their full 6 mm width;
- no parts overlap and no screws clash.

PLA, 0.20 mm layers, 3 walls, 15 % infill, no supports, unless noted. Elephant-foot
compensation 0.15 mm.

| File | On the bed | Notes |
| --- | --- | --- |
| `02_disc_iron_nm70_back_face_down.stl` | as saved | 8 open notches, 8.95 wide × 3.39 deep (70 % of the 5.0 mm tablet); D-bore for the 1/4" D-shaft |
| `03_backplate_iron_6383K213_OPAQUE_front_face_down.stl` | as saved | **opaque** filament (the beam looks across the duct). Flat square bearing shoulder |
| `04_stub_iron_insert_columns_flange_down.stl` | as saved | two insert columns for the canister screws |
| `05_canister_iron_FLIP_open_top_down.stl` | **turn over**: open top on the bed | |
| `06_stand_base_down.stl` | as saved | same as Sambucol |
| `07_motor_mount_FLIP_front_wall_down.stl` | **turn over**: front wall on the bed | same as Sambucol |
| `07_strap_FLIP.stl` | **turn over**: flat face on the bed | same as Sambucol |
| `07_shaft_gear_gear_face_down.stl` | as saved | 100 % infill, 0.12–0.16 mm layers |
| `07_motor_gear_bore_035_1dot.stl` … `_065_4dot.stl` | as saved | 100 % infill; keep the tightest that pushes on by hand |

`step/`: editable STEP files (exact solids) of the disc, back plate, stub and canister, for
Onshape.

**Do not mix kits.** The disc depth sets where the back plate and stub sit. The iron back
plate, stub and canister go with the iron disc only, and the Sambucol ones with the Sambucol
disc only.

## Hardware and assembly

Same as the Sambucol module: see `print/module_6383K213_2026-12-01/README.md` (hardware)
and `print/overnight_2026-11-30/ASSEMBLY.md` (steps). **Check at step 4:** the disc face is
**about 3.8 mm** above the back plate's face (Sambucol: 3.2), and the disc turns freely.

## Firmware

The default build is the iron block: 8 pockets, 45°, 25 rpm, a rock after 8 empty pockets,
and 0.32 g minimum tablet mass. No flag needed:

```bash
pio run -e motion
```

With the partner's Arduino sketch, set 8 pockets. Weigh one tablet: the threshold assumes
0.40 g.

## Simulated (results/overnight_2026-12-02.md)

| Disc | 200-trial campaign (3–20 tablets, μ 0.2–0.6) | High friction (μ 0.5–0.8, 4 tablets, 40 trials) |
| --- | --- | --- |
| **70 % notch** (this set) | **598 / 600**: no doubles, no jams; 1 miss, 1 lost (sim artifact) | 3 misses in ~31 trials (stopped) |
| 70 % + 20° undercut (rejected) | 388 / 390 in 130 trials (stopped): **1 double**, 1 lost (sim artifact) | 118 / 120 |
| 91 % notch (first design) | 196 / 200 trials: **2 doubles**, 1 miss, 1 jam | 117 / 118 |

The undercut disc was rejected: a tablet tilted under the undercut wall hung over the exit and
fell with the next one (seed 1116; the plain 70 % disc passes that trial). "Lost" in both
campaigns is a simulator artifact: a tablet at rest in the pool was thrown out at 1.3–1.7 m/s,
15–20 times the disc's rim speed (0.08 m/s).
