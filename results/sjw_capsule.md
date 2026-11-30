# St John's Wort capsule (21.75 × Ø7.75 mm): canister variations

Vertical-canister V7 module (`v2_v7_vertical`) unless noted. Same capsule disc in every row
(4 flat notches at 90°, 4.21 mm deep, 6 mm hub with a 60° cone; rev 40 in
`cad/variants/v2_inclined_disc/DESIGN.md`). Scripts are in the session scratchpad:
`lone_stress.py` (fixed fill, 3 doses, seeds 1030+) and `hifill.py` (full canister: 30
capsules spawned in a taller column, seeds 2000+). Same simulator, outcomes and strictness as
the campaigns: a stall is a jam, with no credit for the firmware's reverse-and-retry.

## Results

| Canister | 4 loaded (40 trials) | 30 loaded (12 trials) |
| --- | --- | --- |
| `sjw`: vertical canister, 20 mm stub | 39 / 40 (1 jam, seed 1045) | **8 / 12** (2 doubles, 2 jams) |
| `sjw` on the **leaning V2 hopper** (`v2_v7_module`) | **40 / 40** | (spawn limits; see below) |
| — at **12 loaded** (the campaign's maximum for capsules; 24 seeds) | vertical: **7 failing trials of ~14** valid (3 doubles, 5 jams; stopped); leaning hopper: **19 / 20** (1 double) | |
| `sjw_skim`: skimmer over the bore's upper half | 3 jams in ~25 (stopped) | jammed in both of the first 2 (stopped) |

Seeds where 12 capsules could not be placed at the start (a spawn limit, not an outcome) are
left out.

## What fails, and why (from replays)

- **Double (seed 2002, 30 loaded):** a second capsule lay on top of one seated in a pocket,
  in the ~13 mm between the disc face and the cap, and rode with it to the exit.
- **Jams (seeds 1045, 2001 with skimmer):** a capsule standing on end (42–66° from the face),
  caught end-first in a pocket and pinched against the bore wall at 19–27° as the disc lifts it.
- **Crowding is the difference between the housings.** After a 12-capsule pour the vertical
  canister has ~7 capsules within 15 mm of the disc (heaped within 30 mm); the leaning hopper
  strings them out along its 70 mm bore (to 62 mm) and has ~3 there. More capsules at the disc
  means more stacking and more pinching. Standing on end is not the discriminator: the leaning
  hopper has more standing capsules (67 %) and passes.

## Variations tried

- **`sjw_skim` (skimmer down to 5.5 mm over the pocket track): rejected.** Meant for the
  stacked double, but it narrows the space where standing capsules are lifted, and they pinch
  against it: more jams, at 4 and at 30 loaded.
- **`sjw_long` (35 mm stub before the throat turns upright): no effect on crowding** (37 vs 36
  capsules near the disc over 6 pours), and it puts the canister 119 mm from the enclosure
  axis, outside the V7 body (113 mm). Not simulated further.

## Also found and fixed

- The capsule canister's cap reached through the disc's hub cone (145 mm³ of overlap with the
  turning disc). The simulator does not collide the rotor with fixed parts, so the runs did not
  show it. Caps of kits with a hub now clear it by 1 mm; tablet kits are unchanged.
- The capsule back plate failed the print check (wall 1.10 mm, 4.8 mm² overhang); fixed
  (1.28 mm, 0.5 mm²).
- The canister's crush ribs moved for the capsule's wider relief groove (30/40/140/150°).

## Mouth-edge variants (1 Dec): `sjw_m18`, `sjw_m12`, `sjw_m0`, `sjw_m6`

The canister's D-mouth edge (MOUTH_Y_KIT, default +12, the whole lower half open) lowered so
capsules enter only over the pool. Pour test (12 capsules, 4 seeds, capsules within 15 mm of
the disc): vertical baseline ~7 per pour, leaning hopper ~3.3.

| Mouth edge | Near the disc per pour | 12 loaded (24 seeds) |
| --- | --- | --- |
| −18, −12 | **0**: every capsule arches 20–37 mm up in the throat; nothing feeds | not run |
| 0 | 3.5, none standing | **14 / 17** valid trials (3 failing: 1038 double + jam, 1043 jam, 1051 jam; 7 seeds could not place 12) |
| +6 | 5, 20 % standing | 2 failing of 3 (stopped) |

Lowering the mouth cuts the crowd but does not make the vertical canister reliable for
capsules. Building them also found the throat's solid over the disc's hub cone once the mouth
is below the bore's centre; the throat now gets the cap's cone clearance.

## Shorter leaning hopper (exploration, `V2_HOPPER_DEPTH`)

The leaning hopper (70 mm) is the capsule setup that works (40/40 at 4, 19/20 at 12) but
reaches 148 mm from the enclosure axis. A 55 mm hopper (`sjw_h55`) reaches 136 mm, but 12
capsules overflow it: a capsule was lost in the pour in each of the first 4 trials (plus one
double). Stopped; 12 capsules need the 70 mm hopper.

## Status (1 Dec)

**Use the leaning 70 mm hopper kit (`print/sjw_test_2026-12-01/`) for capsules.** Every
vertical-canister variant tried (skimmer, longer stub, four mouth edges) is less reliable at 12
capsules; the best, mouth edge 0, is 14/17. Next idea (from the team's early V2): axial
"arrow" pockets that take a capsule end-first, the pose the vertical canister delivers. (45 mm failed to build: the hopper end coincides with the
bore's anti-arch break at 45 mm.)
