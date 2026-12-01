# Overnight 1 → 2 Dec: bearing seat, iron tablet, St John's Wort

These are MuJoCo results with the same outcomes as every campaign: ok, double, miss (16
indexes with no tablet), jam, and lost. A stall counts as a jam, with no credit for the
firmware's retry.

## 1. Front bearing seat: flat, square shoulder (done)

- **Before:** the flange recess's floor was a 50° cone. The flange slid 0.42 mm down it and the
  disc touched the back plate.
- **Now:** the recess is a flat-bottomed Ø21.2 counterbore with a square shoulder, 2.46 mm deep
  for 6383K213. It is in every back plate built since.
- **Measured on the CAD:**
  - shoulder flat at 2.46 mm;
  - inner race 0.40 mm proud of the plate face;
  - disc running gap 0.40 mm, no washer.
- **Code:** `cad/variants/v2_v7_module/build.py`, the front-seat cut.

## 2. Nature Made Iron, 8.1 × 5.0 mm: use the 70 % notch disc

V7 module, vertical canister, 8 open notches 8.95 mm wide. Only the notch depth changes.

| Disc | Campaign: 200 trials, 3–20 tablets, μ 0.2–0.6 | High friction: μ 0.5–0.8, 4 tablets, 40 trials |
| --- | --- | --- |
| 91 % deep (4.55 mm) | 196 / 200 trials: **2 doubles**, 1 miss, 1 jam | 117 / 118 (1 jam) |
| 80 % (3.88) | not run | 117 / 120 (3 misses) |
| **70 % (3.39)** | **598 / 600 doses: 0 doubles, 0 jams**; 1 miss, 1 lost* | 3 misses in ~31 trials |
| 70 % + 20° undercut | 388 / 390 in 130 trials (stopped): **1 double**, 1 lost* | 118 / 120 |
| 70 % + rock every 4 empty | not run | no better than 70 % (1 miss in 10) |

\* "Lost" is a simulator artifact. In the replays (seeds 1140 and 1062), a tablet at rest in the
pool was thrown out at 1.3–1.7 m/s in one frame. The disc rim moves at 0.08 m/s, so no
mechanism moves it that fast.

- **Why the deep notch doubles:** a tablet stands on edge in the 4.55 mm pocket and a second
  one rides with it.
- **Why the undercut doubles (seed 1116):** a tablet tilted 48° hung under the undercut wall
  over the exit and fell 0.5 s late, together with the next tablet. The plain 70 % disc
  passes that same trial.
- **High-friction misses:** all of them are the last 1–2 tablets left (a lone tablet that won't
  slide into a pocket). The firmware reports EMPTY, so it never over-doses.
- **Print set:** `print/iron_nm_2026-12-02/` (disc, back plate, stub, canister, plus the shared
  parts and STEP files).
  - `verify_module.py iron_nm70` passes.
  - Disc face 3.79 mm above the plate.
  - Default firmware build, no flag.

## 3. St John's Wort capsule (21.75 × Ø7.75) on the leaning hopper

Leaning 70 mm hopper (`v2_v7_module`), capsule disc with 4 notches 8.55 × 4.21 at 90°, 5 rpm.
The hub is the only thing that changes.

| Disc | Campaign: 200 trials, 3–12 capsules, μ 0.2–0.6 | Replays of the 6 double trials | 4 capsules (24 trials) | 12 capsules (24 trials) | High friction (μ 0.5–0.8, 4 capsules, 20 trials) |
| --- | --- | --- | --- | --- | --- |
| Ø40 × 6 hub with 60° cone (1 Dec kit) | **7 doubles** in 150 doses (50 trials; stopped) | doubles | 40 / 40 trials (earlier) | 19 / 20 (1 double, earlier) | 60 / 60 |
| hub, flat top (no cone) | not run | **3 of 6 still double** | | | |
| **no hub** (`sjw_nh`) | **599 / 600: 0 doubles, 0 jams**, 1 miss | **6 / 6 clean** (18 / 18) | **72 / 72** | **72 / 72** | **60 / 60** |

- **How the hub caused doubles:** a second capsule lay across one seated in a pocket, propped
  on the hub cone, and dropped into the emptied pocket 0.1 s after the first fell. A flat-topped
  hub still props it. With no hub the face is flat, and the rider slides off.
- **Revision 38's risk:** with no hub, two capsules could lock together on the open face. It
  didn't happen in the 4-capsule test, which is where revision 38 saw it.
- **The one miss (seed 1070):** the last 2 capsules of a 4-capsule fill, so the firmware reports
  EMPTY.
- **Old vs new back plate** (same double, seed 1024): not the cause.
- **Print set:** `print/sjw_nohub_2026-12-02/` (disc, 6383K213 back plate, hopper, cover, plus
  STEP files).

### No hub in the vertical canister (fits inside the V7 body)

The vertical canister's capsule double had the same cause, a capsule riding on a seated one.
So the no-hub disc was also tried in it.

| Vertical canister | 12 capsules (24 trials) | 30 capsules, full canister (12 trials) | 200-trial campaign, 3–12 capsules |
| --- | --- | --- | --- |
| hub with cone (1 Dec) | **7 failing of ~14** valid (3 doubles, 5 jams) | 8 / 12 (2 doubles, 2 jams) | not run |
| **no hub** | **51 / 51 doses** (17 valid) | **36 / 36 doses (12 / 12)** | rock every 8: **565 / 570, 0 doubles, 0 jams** (190 valid trials). Rock every 4: **567 / 570, 0 doubles, 0 jams** (187 valid) |

Trials that could not place all 12 capsules at the start are a spawn limit of the simulator,
not an outcome, and are left out. With no hub, seed 2002, which doubled with the hub, passes.

- **Module check:** the vertical no-hub module passes `verify_module.py sjw_nh`:
  - disc face 4.61 mm above the plate;
  - full 6 mm gear mesh;
  - no overlaps, including between the disc and the canister's cap;
  - no screw clashes.
- **Print files:** `print/sjw_nohub_2026-12-02/vertical_canister/` (stub and canister; disc and
  back plate as in the leaning set).

- **Misses with a rock every 8 empty pockets (5):**
  - 3 are the last capsules of a 4-capsule fill (seeds 1070, 1114, 1187), the benign "report
    EMPTY" case.
  - 2 are a real lock (seeds 1038 at 7 capsules and 1135 at 11). The capsules interlock in the
    pool at the disc, and none seats for 16 indexes, even after the rock at index 8.
- **Fix:** rock after **4** empty pockets (as Sambucol already does). Both lock seeds pass in
  replay, and the campaign keeps only the 3 last-capsule misses: **567 / 570**.
- **Now in the firmware:** `MECH_PILL_SJW` rocks after 4 (`include/mechanism.h`, generated from
  `sim/variants/v2_inclined_disc.py`). Native firmware tests: 43 / 43 pass, both the default
  and the SJW build.
- **Not re-run:** the leaning-hopper campaign (599 / 600) used a rock every 8. Its one miss was
  last-capsule, so the change does not affect it.

## Recommendations

1. **Sambucol (Wednesday):** the current s70 disc on the 6383K213 back plate with the flat
   bearing shoulder, no washer, about 20 tablets
   (`print/module_6383K213_2026-12-01/`).
2. **Iron:** the 70 % notch disc set (`print/iron_nm_2026-12-02/`) on the default firmware.
3. **St John's Wort:** the no-hub disc (`print/sjw_nohub_2026-12-02/`) in the **vertical
   canister** (`vertical_canister/`), which fits the V7 body. The leaning hopper is the
   fallback. Firmware: `-DMECH_PILL_SJW` (now rocks after 4).
