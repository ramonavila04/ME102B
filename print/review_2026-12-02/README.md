# For review (2 Dec): St John's Wort and Nature Made Iron modules, jam-free chute

![Both modules](modules_preview.png)

![Beam-break mount](beam_mount.png)

## Assemblies (Onshape: import the STEP; every part is a named body)

| Assembly | Module only | Whole dispenser (6 modules on the V7, with the chute set) |
| --- | --- | --- |
| **St John's Wort** (no-hub disc, vertical canister) | [`module_sjw_nh.step`](../../cad/variants/v2_v7_x2d/assembly/module_sjw_nh.step) (+ `.stl`) | [`dispenser_sjw_nh.step`](../../cad/variants/v2_v7_x2d/assembly/dispenser_sjw_nh.step) |
| **Sambucol** (s70 disc, vertical canister) | [`module_sambucol_s70.step`](../../cad/variants/v2_v7_x2d/assembly/module_sambucol_s70.step) (+ `.stl`) | [`dispenser_sambucol_s70.step`](../../cad/variants/v2_v7_x2d/assembly/dispenser_sambucol_s70.step) |
| **Nature Made Iron** (70 % notch disc, vertical canister) | [`module_iron_nm70.step`](../../cad/variants/v2_v7_x2d/assembly/module_iron_nm70.step) (+ `.stl`) | [`dispenser_iron_nm70.step`](../../cad/variants/v2_v7_x2d/assembly/dispenser_iron_nm70.step) |

Folder: `cad/variants/v2_v7_x2d/assembly/`. In the dispenser files the V7 funnel is replaced by
the chute set v4 (`08_*`).

## What changed since the last prints

1. **Beam break on the duct's lower surface, held by a wood dowel** (Sambucol and iron:
   `03_backplate_*_BEAM_MOUNT`, picture: `beam_mount.png`). It is for the Adafruit 2167 pair,
   dimensions from the GrabCAD model: housing 20 × 10 × 8 mm, Ø8 lens ring 1.02 proud, Ø3 LED
   2.15 beyond it, and a Ø2.4 through hole 10 mm from the lens centre.
   - **Beam position:** it runs across the duct 2.2 mm above its lower surface (the wall nearest
     the shaft, which the pills slide down), 24 mm behind the plate.
   - **Sensor seating:** each housing stands against a pad beside the duct, lens toward the duct
     and hole end pointing down toward the shaft, so **the leads come out of the bottom**. The
     lens ring sits in a Ø8.6 × 1.3 pocket, and the LED in a Ø3.6 pocket that opens into the
     duct. The two lenses face each other with a clear line of sight.
   - **Held by a wood dowel, no screws or glue:** the dowel goes through the housing's Ø2.4 hole
     into a Ø2.4 socket 2.5 mm deep in the pad. A printed push-on cap
     (`07_dowel_cap_x4_closed_end_down.stl`, Ø6 × 4, blind bore 3 deep) holds the housing
     against the pad. The dowel and the lens pocket together stop it turning.
   - **Dowel size:** built for a **Ø2.3 mm** dowel; cut each to **13.5 mm** (2.5 socket + 8
     housing + 3 cap). If yours is another size, tell me the diameter and I'll rebuild (one
     setting, `DOWEL_D`). The housing hole is Ø2.4, so the dowel can be at most about 2.35 mm.
   - **Checked:** no clash with any module part, the gears or the bearings. **1.47 mm**
     (Sambucol) and **1.34 mm** (iron) of clearance to the neighbouring module's housing and cap.
     0.6 mm or more to the shaft gear. Bearing bore clear; walls at least 1.28 mm (3 mm in front
     of the lenses); same overhang as the plate you already printed.
   - **Stand tabs: heat-set inserts instead of nut pockets** (2 Dec, Sambucol and iron plates).
     The tabs are 1 mm thicker (6 mm) to take the whole insert. Fixing: 4 × M3 × 10.
   - **St John's Wort is not converted yet.** Its folder still has the earlier clip version.
     Superseded on 5 Dec: print `print/sjw_module_2026-12-05/` (no beam mount on the plate,
     because the single beam break is now at the funnel spout).
   - **Firmware:** back to counting pills with the beam. The repo firmware already stops indexing
     at the first pill the beam sees.
2. **Motor gear fit set, tighter, PETG.** The 1-dot gear (+0.35) was slightly loose. The new
   set is +0.15 / 0.20 / 0.25 / 0.30, marked with **1–4 bars** (the old set used dots). Keep
   the tightest one that pushes on by hand. Details:
   `print/motor_gear_fit_petg_2026-12-02/README.md`.
3. **Jam-free funnel: the chute set, v4** (`funnel_chute_v4/`). It replaces the original V7
   funnel and mounts on the V7's own three funnel posts.

## Why a chute and not a reshaped funnel

The V7 funnel's floor falls about 23° (tan 0.42). A pill with more friction than 0.42 against
PLA stops on it. With your real pills the original funnel kept **40 of 100 capsules** and 3 of
100 iron tablets (table below). A floor that never holds a pill must be steeper than
atan(0.6) = 31°. The chute's floor is 37° (tan 0.75).

A floor that steep, starting under the six duct ends, sits about 40 mm above the funnel's side
posts. A one-piece funnel would need legs reaching down to those posts, and with its floor on
the print bed the legs would point into the bed, so it can't be printed without supports. So the
chute is a trough plus three small brackets that bolt to the original posts.

**What changed for v4, found by simulating your two pills:**
- **Pill cup front wall raised 20 mm, to z −95.** The 8.1 mm iron tablet leaves the chute at
  about 1 m/s, and 2 in 200 bounced off the old cup's front wall and out the window.
- **Pill cup 6.7 mm deeper (front to back).** The old cup was 17.8 mm inside and a 21.75 mm
  capsule couldn't lie flat. It is now 23.2 mm, and the bottom front edge has a 47° chamfer so
  it rides over the tray's front ramp when you take the cup out.
- **Chute trimmed vertically at the lip.** Its side walls used to lean over the cup by up to
  13 mm, and capsules came to rest on them, which would take weight off the scale.

**Taking the cup out (checked against the enclosure, tray, front panel and chute, ≥ 1 mm
clear):**
1. Slide it about 4 mm toward you. The chamfer rides up about 0.5 mm.
2. Lift it straight up about 12 mm.
3. Lift and pull together to 17 mm up.
4. Pull it out through the window.

## Simulated drop: duct → funnel or chute → cup on the scale (`python -m sim.v7_drop`)

| Pill, pills per dose | Original V7 funnel | Chute v1 (old cup) | **Chute v4** |
| --- | --- | --- | --- |
| Iron, 1 | 95 / 100 (3 stuck, 2 escaped) | 197 / 200 (2 bounced out) | **200 / 200** |
| Iron, 4 | | | **100 / 100** |
| St John's Wort, 1 | **60 / 100** (40 stuck on the funnel) | 200 / 200 | **200 / 200** |
| St John's Wort, 2 | | 89 / 100 | **99 / 100** |
| St John's Wort, 3 | | 75 / 100 | **97 / 100** |
| St John's Wort, 4 | | 60 / 100 | **91 / 100** |

Each trial draws friction 0.2–0.6, a random module 1–6, and the pill's tilt and speed when it
leaves the pocket. Every failure on the chute is a capsule left resting on the chute's lip, so
it is in the cup but not fully on the scale. **For St John's Wort, empty the cup after 3
capsules.** A normal dose is 1–2 capsules. Results: `results/v7_drop_chute_v4/`,
`results/v7_drop/`.

## Print files

### `st_johns_wort/` (one module)

| File | On the bed | Notes |
| --- | --- | --- |
| `02_disc_sjw_NO_HUB_back_face_down.stl` | as saved | 4 notches 8.55 × 4.21 at 90°, no hub |
| `03_backplate_sjw_6383K213_BEAM_MOUNT_front_face_down.stl` | as saved | flat bearing shoulder for 6383K213; beam-break pockets on the duct; opaque filament |
| `07_beam_clip_x2_flat.stl` | flat (print 2) | holds each sensor: M3 × 8 + insert |
| `04_stub_sjw_insert_columns_flange_down.stl` | as saved | 2 heat-set inserts in the columns |
| `05_canister_sjw_FLIP_open_top_down.stl` | **turn over** | 2 × M3 × 10 into the stub's inserts |
| shared: `06_stand`, `07_motor_mount`, `07_strap`, `07_shaft_gear`, `07_motor_gear_PETG_*` (4) | as named | gears: PETG, 100 % infill, 0.12–0.16 mm layers |

Disc face about **4.6 mm** above the back plate. Firmware: `-DMECH_PILL_SJW`
(4 notches, 5 rpm, rock after 4 empty notches).

### `nature_made_iron/` (one module)

| File | On the bed | Notes |
| --- | --- | --- |
| `02_disc_iron_nm70_back_face_down.stl` | as saved | 8 notches 8.95 wide × 3.39 deep |
| `03_backplate_iron_6383K213_BEAM_MOUNT_front_face_down.stl` | as saved | beam-break pads and dowel sockets on the duct; opaque filament |
| `07_dowel_cap_x4_closed_end_down.stl` | as saved (4 caps: 2 + 2 spare) | push onto the dowels |
| `04_stub_iron_insert_columns_flange_down.stl` | as saved | |
| `05_canister_iron_FLIP_open_top_down.stl` | **turn over** | |
| shared parts | as above | |

Disc face about **3.8 mm** above the back plate. Firmware: default build (8 notches, 25 rpm).

### `sambucol/` (one module, same as the Wednesday module plus the beam break)

| File | On the bed | Notes |
| --- | --- | --- |
| `02_disc_sambucol_s70_back_face_down.stl` | as saved | unchanged (8 notches 10.85 × 2.83) |
| `03_backplate_sambucol_6383K213_BEAM_MOUNT_front_face_down.stl` | as saved | the 1 Dec plate (flat bearing shoulder) plus the beam-break pads and dowel sockets; opaque filament |
| `04_stub_sambucol_insert_columns_flange_down.stl`, `05_canister_sambucol_FLIP_open_top_down.stl` | as before | unchanged |
| `07_dowel_cap_x4_closed_end_down.stl` | as saved (4 caps: 2 + 2 spare) | push onto the dowels |
| shared parts and the PETG gear set | as above | |

Beam 2.2 mm above the duct's lower surface, 24 mm behind the plate. Checked: no clash, clear
line of sight, same overhang as the printed plate. Disc face about **3.2 mm** above the back plate. Firmware:
`-DMECH_PILL_SAMBUCOL_OPEN`.

### `funnel_chute_v4/` (once per dispenser, replaces the V7 funnel)

| File | On the bed | Notes |
| --- | --- | --- |
| `08_chute_37deg.stl` | as saved (floor tilted 37°) | no supports; trimmed at the lip |
| `08_pill_cup_tall_front_floor_down.stl` | floor down | sits in the weighing tray; taller front, deeper, chamfered front bottom edge |
| `08_bracket_right.stl`, `08_bracket_left.stl` | as saved (on their side) | M3 insert each |
| `08_bracket_front.stl` | as saved (outer face down) | M3 insert |

Installation, unchanged from `cad/variants/v2_v7_module/README.md`:
1. Take out the V7 funnel.
2. Brackets onto the three funnel posts with M3 × 16.
3. Lower the chute in 40 mm behind its place, slide it forward, then screw it to the brackets
   from inside: M3 × 16 countersunk at the sides, M3 × 12 at the front.

All parts pass the print check (watertight, no supports, walls ≥ 1.2 mm). STEP files for
every part are in each folder's `step/`.

## Fitting the beam break (Sambucol and iron, per module)

1. Heat-set inserts: 4 stub bosses and 2 motor posts as before, **plus 4 in the stand tabs**
   (new: they replace the nut pockets). Press each into a tab's **outer** face (the face
   against the stand's cheek), flush; the lead-in takes the displaced plastic. Hole Ø4 through
   a 6 mm tab, for the M3 × 6 (OD 5) inserts you already use. The sensors need none.
2. Assemble the module as before (bearings, disc, shaft gear, stub, motor). Stand to the tabs:
   **4 × M3 × 10** through the cheeks into the inserts (not M3 × 12: it would pass through).
3. Cut two dowels to 13.5 mm. Push one into each pad socket (the small hole below the lens
   pocket).
4. Slide a housing over each dowel, lens toward the duct, so the lens ring drops into its round
   pocket and the housing sits flat on the pad. Leads point down. Emitter on one side, receiver
   on the other.
5. Press a cap onto each dowel end until it holds the housing against the pad.
6. Test: the receiver's output changes when a pill (or a pencil tip) is pushed down the duct
   against its lower surface.
