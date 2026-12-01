# For review (2 Dec): St John's Wort and Nature Made Iron modules, jam-free chute

![Both modules](modules_preview.png)

## Assemblies (Onshape: import the STEP; every part is a named body)

| Assembly | Module only | Whole dispenser (6 modules on the V7, with the chute set) |
| --- | --- | --- |
| **St John's Wort** (no-hub disc, vertical canister) | [`module_sjw_nh.step`](../../cad/variants/v2_v7_x2d/assembly/module_sjw_nh.step) (+ `.stl`) | [`dispenser_sjw_nh.step`](../../cad/variants/v2_v7_x2d/assembly/dispenser_sjw_nh.step) |
| **Nature Made Iron** (70 % notch disc, vertical canister) | [`module_iron_nm70.step`](../../cad/variants/v2_v7_x2d/assembly/module_iron_nm70.step) (+ `.stl`) | [`dispenser_iron_nm70.step`](../../cad/variants/v2_v7_x2d/assembly/dispenser_iron_nm70.step) |

Folder: `cad/variants/v2_v7_x2d/assembly/`. In the dispenser files the V7 funnel is replaced by
the chute set (`08_*`).

## What changed since the last prints

1. **No beam break.** The back plate's duct has no IR holes (`03_backplate_*_NO_BEAM`). The duct
   itself stays the same length: it still carries the pill past the drive into the chute.
   **Firmware:** the dose has to be detected by the scale alone now. The repo firmware stops
   indexing when the beam sees a pill, so the sketch must instead stop on a weight increase of
   at least 80 % of one pill. The motion code is unchanged.
2. **Motor gear fit set, tighter, PETG.** The 1-dot gear (+0.35) was slightly loose. The new
   set is +0.15 / 0.20 / 0.25 / 0.30, marked with **1–4 bars** (the old set used dots). Keep
   the tightest one that pushes on by hand. Details:
   `print/motor_gear_fit_petg_2026-12-02/README.md`.
3. **Jam-free funnel: the chute set, v2** (`funnel_chute_v2/`). It replaces the original V7
   funnel and mounts on the V7's own three funnel posts.

## Why a chute and not a reshaped funnel

The V7 funnel's floor falls about 23° (tan 0.42). A pill with more friction than 0.42 against
PLA stops on it: 20 of 200 in simulation. A floor that never holds a pill must be steeper than
atan(0.6) = 31°. The chute's floor is 37° (tan 0.75).

A floor that steep, starting under the six duct ends, sits about 40 mm above the funnel's side
posts. A one-piece funnel would need legs reaching down to those posts, and with its floor on
the print bed the legs would point into the bed, so it can't be printed without supports. So the
chute is a trough plus three small brackets that bolt to the original posts.

**v2 change:** the pill cup's front wall is raised 20 mm, to z −95. Your 8.1 mm iron tablet
leaves the chute at about 1 m/s. With the old cup, 2 in 200 bounced off the cup's front wall
and out the window. The raised wall sits in front of the panel controls, and the cup still
comes out of the window: the path check passes with 1 mm of margin all the way.

## Simulated drop: duct → chute → cup on the scale (`python -m sim.v7_drop --chute`)

| Pill | Original V7 funnel | Chute v1 (old cup) | **Chute v2** | Chute v2, 4-pill dose |
| --- | --- | --- | --- | --- |
| Nature Made Iron 8.1 × 5.0 | FUNNEL_IRON | 197 / 200 (2 bounced out, 1 stuck) | **200 / 200** | DOSE_IRON |
| St John's Wort capsule | FUNNEL_SJW | (not run) | **200 / 200** | DOSE_SJW |

Friction 0.2–0.6, random module 1–6, pill tilt and speed at release. Fixed in the simulator
on the way: capsules used to start crossways in their pocket and were thrown out at the start.

## Print files

### `st_johns_wort/` (one module)

| File | On the bed | Notes |
| --- | --- | --- |
| `02_disc_sjw_NO_HUB_back_face_down.stl` | as saved | 4 notches 8.55 × 4.21 at 90°, no hub |
| `03_backplate_sjw_6383K213_NO_BEAM_front_face_down.stl` | as saved | flat bearing shoulder for 6383K213 |
| `04_stub_sjw_insert_columns_flange_down.stl` | as saved | 2 heat-set inserts in the columns |
| `05_canister_sjw_FLIP_open_top_down.stl` | **turn over** | 2 × M3 × 10 into the stub's inserts |
| shared: `06_stand`, `07_motor_mount`, `07_strap`, `07_shaft_gear`, `07_motor_gear_PETG_*` (4) | as named | gears: PETG, 100 % infill, 0.12–0.16 mm layers |

Disc face about **4.6 mm** above the back plate. Firmware: `-DMECH_PILL_SJW`
(4 notches, 5 rpm, rock after 4 empty notches).

### `nature_made_iron/` (one module)

| File | On the bed | Notes |
| --- | --- | --- |
| `02_disc_iron_nm70_back_face_down.stl` | as saved | 8 notches 8.95 wide × 3.39 deep |
| `03_backplate_iron_6383K213_NO_BEAM_front_face_down.stl` | as saved | |
| `04_stub_iron_insert_columns_flange_down.stl` | as saved | |
| `05_canister_iron_FLIP_open_top_down.stl` | **turn over** | |
| shared parts | as above | |

Disc face about **3.8 mm** above the back plate. Firmware: default build (8 notches, 25 rpm).

### `funnel_chute_v2/` (once per dispenser, replaces the V7 funnel)

| File | On the bed | Notes |
| --- | --- | --- |
| `08_chute_37deg.stl` | as saved (floor tilted 37°) | no supports |
| `08_pill_cup_tall_front_floor_down.stl` | floor down | sits in the weighing tray |
| `08_bracket_right.stl`, `08_bracket_left.stl` | as saved (on their side) | M3 insert each |
| `08_bracket_front.stl` | as saved (outer face down) | M3 insert |

Installation, unchanged from `cad/variants/v2_v7_module/README.md`:
1. Take out the V7 funnel.
2. Brackets onto the three funnel posts with M3 × 16.
3. Lower the chute in 40 mm behind its place, slide it forward, then screw it to the brackets
   from inside: M3 × 16 countersunk at the sides, M3 × 12 at the front.

All parts pass the print check (watertight, no supports, walls ≥ 1.2 mm). STEP files for
every part are in each folder's `step/`.
