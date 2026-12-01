# Sambucol tablet (Ø10 × 4.2 mm): pocket-style comparison

Vertical-canister V7 module (`v2_v7_vertical`). Hardest case: exactly 4 tablets loaded,
3 doses, seeds 1030–1069 (40 trials, friction 0.2–0.6, random sizes within tolerance).
Script: `lone_stress.py` (fill = 4), same test as the campaign otherwise.

| Disc | Pockets | Dispenses ok | Failures |
| --- | --- | --- | --- |
| `sambucol` (closed pocket + liner rib) | 4 × 90° | 116 / 120 | 4 misses (seeds 1033, 1035, 1052, 1060), all on dose 3 with 2 tablets left |
| `sambucol_open` (open notch, iron style) | 8 × 45° | 119 / 120 | 1 double (seed 1050, dose 1) |
| `sambucol_s55` (open notch, 2.23 mm deep = 55 % of thickness) | 8 × 45° | **120 / 120** | none |
| `sambucol_s70` (open notch, 2.83 mm deep = 70 % of thickness) | 8 × 45° | **120 / 120** | none |

Also: the closed-pocket 200-trial campaign missed at seed 1051 (4 tablets, friction 0.58)
before it was stopped.

- **Misses (closed):** the last tablets stand on edge against the liner at the bottom of the
  pool (tilt ~90°, r 25.8 mm) and stay there through 16 pockets and the rock.
- **Double (open):** two tablets standing on edge side by side (r 23.8 and 28.1) ride up in one
  10.85 mm notch and leave together.

Decision for the prototype: `sambucol_open`. A double is detected (beam count + scale); a miss
reports "refill" with tablets inside. Neither passes cleanly; the next design step is a pocket
that holds one tablet either flat or on edge but never two.

## Shallow open notches (rev 34's idea for long pills, applied to the thin tablet)

Same 40 seeds, same fill of 4. Both shallow notches had no failures: a tablet standing on edge
in a shallow notch is top-heavy and topples out, so two standing side by side are no longer
carried together, while a flat tablet is still held.

Printability (`cad/check_printability.py`):
- `sambucol_s70`: disc, back plate, hopper, stub and canister all pass.
- `sambucol_s55`: module parts and stub pass; the canister mesh is not watertight (the cap-slab
  union pinches, as it did for the capsule kit at the default overlap). Not fixed.

Recommendation: `sambucol_s70`. 40 trials of the hard case is a screen, not the 200-trial
campaign: run `python -m sim.campaign v2_v7_vertical --pills sambucol_s70 --trials 200` before
building six.

## sambucol_s70: full campaign

Final: **199 / 200 trials, 599 / 600 doses ok**, 1 miss (seed 1067: 3 tablets, friction 0.50 / 0.28,
dose 3). The last, lone tablet stood on edge against the bore wall, partly sunk in a notch
(r 28 mm). Each index carried it up to about 3 o'clock, where it fell back and landed on edge
again; the rock did not break the cycle, so it never reached the exit at 12 o'clock.

Next design step (not done): a stepped notch, deep in a band next to the wall (so a lone
tablet on edge is carried to the exit like the iron kit's) and shallow inboard (so a second
tablet beside it is not); or a stronger rock. The band height and mass of the real tablet are
still assumed (ASSUMPTIONS.md P2), and the bench test will show how often real tablets stand
on edge.

## sambucol_step70: stepped notch (rejected)

Full 3.75 mm depth in a rim band one tablet-thickness wide next to the wall, face stepped down
0.92 mm inboard (70 % deep there). 3 tablets loaded, seeds 1060–1079: 58 / 60 ok, 1 double
(seed 1063) and the empty that follows it. 4 tablets loaded, seeds 1030–1069: a miss at seed
1031 (run stopped there). Worse than sambucol_s70 (599 / 600 in the full campaign), which
stays the print set. (sambucol_step55 failed check_printability: 0.69 mm walls.)

## 200-trial campaign, rock every 4 empty pockets (`results/v2_v7_vertical_rock4/`)

`python -m sim.campaign v2_v7_vertical --pills sambucol_s70 --trials 200 --tag rock4`, with the
BOM bearing/shaft geometry frozen for the whole run: **199 / 200 trials, 599 / 600 dispenses**,
1 double (seed 1101), no misses, jams or lost tablets. Seed 1101 doubles with rock-after-8 as
well, so the double is not caused by the earlier rock. A double is caught by the beam count and
the scale (firmware DOUBLE). (One pool worker was killed for memory at 190 trials; the run was
resumed on the same geometry.)

## Fuller canister: 50 tablets loaded (9 trials, seeds 4000–4008)

Same module and geometry, 50 tablets poured in (a taller spawn column; scratchpad
`hifill.py`): **8 / 9 trials clean, 25 / 26 dispenses ok, 1 jam** (seed 4000, dose 2): a
tablet in a pocket pinched against the bore wall at the bottom of the pool (273°, 2 mm off
the disc face) under the weight of the full pile. The simulator counts any stall as a jam; the
firmware's reverse-and-retry is not credited. No jam was seen at 3–20 tablets (200 trials).

Capacity: in a 150-tablet pour all 150 settled below the rim (top at 123 mm of the 147.5 mm
rim, still settling); the space to the rim is 185 cm³ including the bore, about 230 tablets.

For the functionality test: load about 20 tablets (the range the 200-trial campaign covers).

## Stacked doubles (team photo, 1 Dec): high-friction screen and candidate fixes

The team saw tablets stacked on seated ones (module run without the front washer: the disc sat
on the back plate, so seated tablets stood ~0.4 mm higher than designed). The campaign's
friction range (μ 0.2–0.6) rarely stacks (1 in 600); a screen at **μ 0.5–0.8** (pill–part and
pill–pill, scratchpad `hi_mu.py`; everything else as the campaign) reproduces it. Fill 4, 3 doses:

| Disc / change | μ 0.5–0.8 | μ 0.2–0.6 (campaign range) |
| --- | --- | --- |
| **Current `sambucol_s70`** (notch 10.85 × 2.83) | 37/40 trials, 117/120: 3 doubles | **40/40, 120/120** |
| Snug notch 10.55 (`sambucol_s70n`, own back plate) | 39/40, 119/120: 1 miss, 0 doubles | 2 exit-hole jams + 1 miss in ~15 trials (stopped) |
| Snug notch 10.55 on the current back plate (`sambucol_s70nb`) | not run | 38/40, 118/120: 1 jam, 1 double |
| Deeper notch 3.75 (`sambucol_open`) | 3 doubles in ~25 trials (stopped) | (1 double in 120, earlier) |
| Rigid wiper 2.4 mm over the pocket track (`sambucol_s70w`) | 2 jams in 3 trials (stopped) | not run |

The snug notch trades doubles at high friction for jams/misses at normal friction; a deeper
notch or a rigid wiper do not help. **For the functionality test: current disc, with the 0.6 mm
front washer fitted** (it restores the designed 0.45 mm disc-to-plate gap and lowers seated
tablets), about 20 tablets loaded. The snug disc is worth a physical A/B check (6 cm³ print)
because the real tablets' friction is not known.
