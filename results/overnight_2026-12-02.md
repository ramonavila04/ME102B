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

SJW_PENDING
