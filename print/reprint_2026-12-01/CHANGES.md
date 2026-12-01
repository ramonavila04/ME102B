# CAD changes since the 30 Nov prints (Sambucol module)

Branch: [`feature/v7-canister`](https://github.com/ramonavila04/ME102B/tree/feature/v7-canister)

**To bring a part into Onshape:** import its `.step` from
[`print/reprint_2026-12-01/step/`](https://github.com/ramonavila04/ME102B/tree/feature/v7-canister/print/reprint_2026-12-01/step).
Every STEP is an exact solid (B-rep), so Onshape's direct-edit tools work on it: Move face,
Delete face, Hole, Fillet, Chamfer.

**Pictures of each change** are in
[`print/reprint_2026-12-01/changes/`](https://github.com/ramonavila04/ME102B/tree/feature/v7-canister/print/reprint_2026-12-01/changes).
Grey is the new part, red is material removed since the 30 Nov print, green is material added.

**Pass/fail:** every file below passes `cad/variants/v2_v7_x2d/verify_module.py`, the one-pass
print, dimension and interference check.

| # | Part | Print file (STL) | Editable (STEP) | Change picture | What changed, and why | Source code |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | **Back plate** | `03_backplate_sambucol_s70_for_6383K213.stl` or `…_for_6384K342.stl` | `step/03_backplate_sambucol_s70_for_<bearing>.step` | `changes/back_plate.png` | **(a)** The 4 stand tabs: the Ø2.5 thread-forming pilots are now Ø3.4 through-holes with an M3 hex-nut pocket (5.8 AF × 2.7 deep) on each tab's inner face, because M3 screws would not thread by hand. **(b)** The 6 heat-set holes (4 stub bosses, 2 motor posts): 0.6 mm × 45° lead-in at the mouth, so displaced plastic collects there and the insert ends flush. The holes stay Ø4.0, for inserts only. **(c)** Outer corners filleted 1 mm. **(d)** Front bearing's flange recess Ø21.2 (was 20.7: too tight for the 20.65 flange of 6384K342, which stuck ~2 mm high, disc face 5.2 mm), depth per bearing so the proud inner race holds the disc 0.4 mm off the plate with no washer: 2.46 for 6383K213, 2.70 for 6384K342. One file per bearing. The flange sits on a **flat, square shoulder** (was a 50° cone, down which the flange sank 0.42 mm so the disc touched the plate); it prints as a 1.8 mm ledge. Exit hole unchanged. | [`backplate_with_pilots`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_x2d/build.py#L117), [`nut_pocket`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_module/build.py#L436), [`_insert_lead_in` / `INSERT_LEAD_IN`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_module/build.py#L332) |
| 2 | **Motor mount** | `07_motor_mount_narrow_ears.stl` | `step/07_motor_mount_narrow_ears.step` | `changes/motor_mount.png` | **(a)** The strap ears are narrower (`EAR` 7 → 5.6 mm). They now stop at x 14.0, clear of the heads of the two M3 screws that fix the mount to the posts (x ±17). The old ears blocked them. **(b)** The strap holes are Ø3.4 clearance (M3 × 16 + nut) instead of Ø2.5 pilots, moved 0.5 mm back (`STRAP_Z` −7.5). **(c)** Outer vertical corners filleted 0.5 mm; the motor channel's corners stay sharp. | [`make_motor_mount`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_module/build.py#L370), [`EAR`, `STRAP_Z`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_module/build.py#L83) |
| 3 | **Strap** | `07_strap.stl` | `step/07_strap.step` | `changes/strap.png` | Shorter, to match the narrower ears: hole spacing 22.4 mm (was 23.8). Corners filleted 1 mm. | [`make_strap`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_module/build.py#L454) |
| 4 | **Canister** | `05_canister_sambucol_s70_screw_ears_FLIP_open_top_down.stl` | `step/05_canister_sambucol_s70_screw_ears.step` | `changes/canister.png` | Two screw ears on the rim (green), at 200° and 340° (r 34.5) on the stub's two insert columns: fully inside the V7 body trim, so each hole is enclosed (≥ 1.2 mm wall). 2 × M3 × 10 go through the ears into heat-set inserts in the new stub's columns (row 7). The crush ribs (30/50/130/150°) are unchanged. | [`canister_ears`, `EAR_ANGLES`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_vertical/concept.py#L233) |
| 5 | ~~Front washer~~ (dropped) | n/a | n/a | n/a | No longer needed: the new back plate's flange recess, sized per bearing from McMaster's drawings, lets the inner race hold the disc exactly 0.4 mm off the plate. | [`BRG_RECESS`, `spacer_needed`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_inclined_disc/build.py#L77) |
| 6 | **Motor gear** (fit set) | `motor_gear_bore_0NN_Kdot.stl` | `step/motor_gear_bore_0NN_Kdot.step` | n/a | Bores +0.35 / 0.45 / 0.55 / 0.65 mm on the 3 mm D-shaft, marked with 1–4 dots, plus a 0.5 mm lead-in at both ends. Use the tightest one that pushes on by hand. | [`make_motor_gear`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_module/build.py#L205) |
| 7 | **Stub** (reprint) | `04_stub_sambucol_s70_insert_columns.stl` | `step/04_stub_sambucol_s70.step` | n/a | **Needed for the canister lock with short screws** (the kit stops at M3 × 16): a column (Ø7.5) on the flange at 200° and 340° (r 34.5), merged with the stub wall, with an M3 heat-set insert hole (Ø4.0 × 7 deep, 0.6 mm lead-in) in its top; the canister ears screw into them with **M3 × 10**. The stub bolts down at the two flange holes nearest the relief groove; the other two stay empty. Flange corners filleted 1 mm. | [`stub`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_v7_vertical/concept.py#L75) |

| 8 | **Disc** (optional A/B) | `02_disc_sambucol_s70n_snug_10.55.stl` | `step/02_disc_sambucol_s70n_snug_10.55.step` | n/a | Notches 10.55 mm wide (was 10.85), same 2.83 mm depth, so it fits the current back plate and stub. **Optional A/B test only.** Same depth, fits the current back plate and stub. High friction (μ 0.5–0.8): 0 doubles where the current disc had 3 in 120. Normal friction, on the current back plate: 118/120 (1 jam, 1 double) where the current disc is 120/120. A trade-off: for the functionality test use the **current disc + 0.6 mm washer**; try this one on the bench if stacking persists with the washer fitted. Full table in `results/sambucol_stress.md`. | [`FDM_KIT`](https://github.com/ramonavila04/ME102B/blob/feature/v7-canister/cad/variants/v2_inclined_disc/build.py#L398) |

**Unchanged:** shaft gear, stand.

**Rejected against stacking:** a deeper notch (3.75 mm: 3 doubles in ~25 trials) and a rigid
wiper over the pockets (jams).

## Removed or no longer used

- **Rear spacer** (07): leave it out. The bearing's proud inner race does its job.
- **2 mm front spacer** (07) and the 0.6 mm washer: neither is needed with the 1 Dec back plate.
- **Crush-rib-only canister** (30 Nov): replaced by the screw-ear canister (row 4).

## Editing the parametric source instead

Every dimension above is a named number in the Python CAD scripts; the links point at the
lines. After editing, rebuild the affected parts, then re-check.

Shared parts (motor mount, strap, gears) are rebuilt when the module build runs for
all kits:

```bash
python cad/variants/v2_v7_module/build.py
```

Back plate (the X2D version with nut pockets) and the stand, deck and lower body:

```bash
python cad/variants/v2_v7_x2d/build.py sambucol_s70
```

Stub and canister:

```bash
python cad/variants/v2_v7_vertical/concept.py sambucol_s70
```

Then re-check everything:

```bash
python cad/variants/v2_v7_x2d/verify_module.py
```
