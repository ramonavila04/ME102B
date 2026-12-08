# Funnel v6 "paddle": a round funnel with a tube spout and the beam break (7 Dec)

Replaces chute v5 (the 37° slide). A round bowl under the deck narrows into a rounded tube, like
a ping-pong paddle and its handle. The tube carries the same Adafruit 2167 beam break as v5 and
ends on the same lip. It hangs from two ears on a new cradle across the two side posts of the
electronics floor (or of the original V7 lower body).

**No pill cup (7 Dec).** The pills drop from the lip straight into the scale's tray, and the user
takes them from the tray. Single pills all stay in the tray, but in 4-pill doses some go over its
front edge (see [Without the pill cup](#without-the-pill-cup-7-dec)). **Print the fenced tray**
(`scale_tray_fence`, print set `print/scale_tray_fence_2026-12-07/`) in place of the V7 tray: with
it no pill was lost in any dose.

![Funnel v6](funnel_v6.png)

```bash
python cad/variants/v2_v7_module/funnel_v6.py
```

## In the dispenser

The whole dispenser with this funnel, the electronics floor and six St John's Wort modules
(from `cad/variants/v2_v7_x2d/assembly/dispenser_sjw_nh_funnel_v6.step`):

![Outside](assembly_outside.png)
![Shell off](assembly_shell_off.png)
![Under the deck](assembly_under_deck.png)
![One module, exploded](module_exploded.png)

## Why this shape

- **The look:** a round bowl and a straight handle, instead of the flat 37° slide.
- **It holds no pills:**
  - Every wall line runs straight from the rim down to the throat. The back line is the old
    chute's 37° floor; every other line is steeper.
  - The original V7 funnel's bowl falls only about 23°, which held 24 of 60 St John's Wort.
- **It catches every module:** in `sim.v7_drop`, the pills from all six modules cross the rim
  height within 16 mm of its centre. The rim is Ø96 inside.

## Shape

| Part | Size |
| --- | --- |
| Rim | Ø96 inside, round, 1.5 mm under the deck (z −6.5). Its back point lies on the 37° floor line. |
| Bowl | ruled from the rim down to the throat, 70 mm up the slope from the lip |
| Tube | 26 × 12.5 inside, 2.4 mm walls. Corner radii: 2 at the floor, 5 at the roof. |
| Tube roof | closed from 32 mm up the slope to the throat; an open U below that, where the front panel leaves no room |
| Lip | the v5 lip: square end at y −116, over the back of the scale tray's pocket. It is 14 mm above the tray floor and 9.6 mm above the ledge in the tray's back wall. |
| Overall | 104 × 153 × 114 mm; 51 cm³ (about 63 g PLA) |

- **The roof is 12.5 mm over the floor**, as the v5 hood. Iron tablets skip, so the roof keeps
  them low before the beam. 12.5 mm clears every pill's diagonal; 9.5 mm wedged Sambucol on edge.
- **Below the roof**, the open U's wall tops follow one straight line just under the front panel.

## Beam break

![Mount and beam](mount_and_beam.png)

- **Position:** 36 mm up the slope from the lip (under the roof, 4 mm past its lower end), 3 mm
  above the floor. 3 mm is below the thinnest pill sliding flat (Sambucol, 4.2 mm).
- **Pads:** the v5 pads, on the tube's side walls. Each has:
  - a Ø8.6 × 1.3 pocket for the lens ring;
  - a Ø3.6 hole through the wall for the LED;
  - a Ø2.4 × 2.5 blind socket, 10 mm up the slope from the lens, for the pin.
- **Pin:** a printed headed pin from `print/beam_pins_2026-12-07/`. The shank goes through the
  sensor's own Ø2.4 hole into the socket, and the head clamps the sensor to the pad. The wood
  dowel (Ø2.3 × 13.5) with a push-on cap does the same job.

![How the beam break mounts](beam_mount.png)

**Fitting the sensors** (the same steps as v5, `../chute_v5_beam/README.md`):

1. Lay the sensor on its pad, lens ring into the Ø8.6 pocket, leads pointing up the slope.
   The emitter goes on the left pad and the receiver on the right.
2. Push a pin through the sensor's hole into the pad's socket until the head seats.
3. The LED now looks across the tube through the Ø3.6 hole. The beam is 3 mm above the floor,
   36 mm up from the lip.

## Simulated drops

`sim.v7_drop` with this funnel, scored with the firmware's beam rules (`sim.v7_funnel_beam`).
These 110 drops per pill were run with the v5 pill cup in the tray. The beam is above the lip, so
taking the cup out does not change the counts; the next section has the runs without it.

| Pill | Ends in the cup | Counted, firmware as is | v5 chute, as is |
| --- | --- | --- | --- |
| Nature Made Iron | 110 / 110 | 105 / 110 (77 / 80 + 28 / 30) | 55 / 60 |
| Sambucol | 110 / 110 | 110 / 110 | 59 / 60 |
| St John's Wort | 110 / 110 | 110 / 110 | 56 / 60 |

- 80 drops per pill for the beam position sweep, then 30 more per pill on the final part.
- **The misses** are iron tablets that skip over the beam. Across the sweep (32–44 mm up the
  slope, 2.5–3.5 mm high) iron misses ran from 1 to 8 of 80, and 1 to 3 near this position.
  No low beam sees every skipping tablet; check the count against the scale's weight, as on v5.
- **The recommended firmware change** (150 ms hold-off, 1 s maximum block, see the v5 README)
  gives the same counts here. On v5 it fixed St John's Wort capsules counted twice; in this tube
  none were counted twice even without it.
- **Timing:** a pill reaches the beam 0.30–0.83 s after the pocket releases it (median 0.45 s).
  The firmware waits 2 s (`NUDGE_WAIT_MS`).

### Without the pill cup (7 Dec)

30 new drops per pill, with the cup removed (`sim.v7_funnel_beam` now leaves it out for this
funnel). A drop passes only if the pill comes to rest **touching nothing but the weighing
station**, so no pill leans on the funnel and takes weight off the load cell.

| Pill | At rest on the tray alone | Where it stops (median) | At rest after release (median, max) | Counted, as is |
| --- | --- | --- | --- | --- |
| Nature Made Iron | 30 / 30 | x −39..43, y −144..−119 (2, −135) | 1.8 s, 2.5 s | 29 / 30 |
| Sambucol | 30 / 30 | x −34..42, y −144..−127 (−1, −138) | 1.2 s, 2.0 s | 30 / 30 |
| St John's Wort | 30 / 30 | x −15..21, y −143..−126 (1, −138) | 1.0 s, 1.4 s | 30 / 30 |

- **No pill bounced out** of the tray, and none stopped under the lip.
- **Reaching the pills:** the tray's pocket runs from y −143 (front) to −114. The front panel
  covers it from y −132 back, but its bottom is 47 mm above the tray floor.
  - Most pills stop in the front 11 mm, in front of the panel.
  - Under the panel: iron 11 of 30, Sambucol 4, St John's Wort 4. Iron tablets slide furthest;
    3 stopped 18–24 mm in from the front edge.
- **Settling:** the medians are about the same as with the cup (iron 1.8 s either way). The
  slowest pill stopped 2.5 s after release, so wait about 3 s after the last pill before reading
  the weight.
- **The iron miss** is a tablet skipping over the beam, the same miss as in the table above.

**4-pill doses** (`sim.v7_drop --dose 4`, 40 doses per pill; four pills, one after another, each
from a random module). A dose passes when all four pills come to rest touching only the weighing
station and each other. Results in `results/v7_drop_funnel_v6_nocup_dose4/`.

| Pill | Doses that pass | Failures |
| --- | --- | --- |
| St John's Wort | 33 / 40 | 3 pills left the tray over the front; 2 at rest on the tray rim against the enclosure; 2 at rest on another capsule, touching the funnel lip |
| Nature Made Iron | 38 / 40 | 2 pills left the tray over the front |

- **Why they leave:** a pill that lands on an earlier one skims across it at about 0.9 m/s
  instead of stopping on the floor. It runs up the tray's front ramp (floor z −135 up to the rim
  at −120, y −148 to −160) and leaves at about 0.35 m/s, up to 10 mm above the rim. The
  enclosure's front wall stops at the rim height and the pickup bay is open above it.
- **The cup** stopped this: its front wall went up to z −95.
- **Touching the funnel:** two capsules stacked under the lip reach z −117.3; the lip's lowest
  edge is at −120.9.

### The fenced tray (7 Dec)

![Scale tray with fence](scale_tray_fence.png)

`cad/variants/v2_v7_module/funnel_v6_tray.py`. It is the V7 tray (from the V7 STEP), with:

- **A fence:** the rim's 2.8 mm wall carried 12 mm higher (z −108) around the front and sides,
  in front of y −116.
- **A back ramp:** under the lip, 32° from the floor at y −125 up to z −127 at the back wall.

Same 4-pill doses, same seeds:

| Pill | V7 tray, no cup | Fenced tray | With the old cup |
| --- | --- | --- | --- |
| St John's Wort | 33 / 40 | 38 / 40 | 37 / 40 |
| Nature Made Iron | 38 / 40 | 40 / 40 | — |
| Sambucol | — | 40 / 40 | — |

- **No pill left the tray** and none came to rest on its rim.
- **The fence alone** (no ramp) also gave St John's Wort 38 / 40.
- **The 2 failures that remain:** a St John's Wort capsule comes to rest propped on another
  capsule, with one end touching the funnel lip. The old cup had the same failure (3 / 40). In
  these 2 doses, part of that capsule's weight goes to the funnel instead of the load cell.
  - The lip is only 14 mm above the tray floor, less than two capsules stacked.
  - Raising the lip would move the exit behind the tray's back wall, where a slow pill could
    drop behind the tray.
- **Results:** `results/v7_drop_funnel_v6_fence12_dose4/`,
  `results/v7_drop_funnel_v6_fence_ramp_dose4/`, `results/v7_drop_funnel_v6_cup_dose4/`.

### Three modules dispensing a dose (8 Dec)

`python -m sim.v7_chain` (3-D replay in `viewer/`). This is the build as it stands: three
vertical-canister modules on the back-three deck (modules 1, 2 and 6), one pill type each, and
funnel v6 on the fenced tray.

- **Two sims joined at the end of the duct:**
  - Each module runs its own campaign sim (`v2_v7_vertical`): 10 pills in the canister, then two
    dispense commands as the firmware runs them, with the disc indexing until the exit test
    sees a pill.
  - The engine saves each pill's position, orientation and velocity as it leaves the duct.
  - The pill then carries on from that state in the funnel sim. That sim has only these three
    modules' exit regions.
- **The dose:** module 1, then module 2, then module 6, two pills each. Each module starts once
  the pills before it are at rest.

| Module | Pill | Index steps per command | Out of the duct after the command |
| --- | --- | --- | --- |
| 1 | St John's Wort | 2, 1 | 6.2 s, 2.5 s (the capsule kit indexes at 5 rpm) |
| 2 | Nature Made Iron | 3, 1 | 2.5 s, 0.5 s |
| 6 | Sambucol | 6, 1 (it rocks after 4 empty pockets) | 7.0 s, 0.4 s |

- **Result:** all six pills reach the tray 0.3–0.6 s after leaving the duct. They come to rest on
  the tray touching only it and each other. The dose takes 27 s.
- **The hand-over is continuous:** each pill's step per frame carries straight on across it.
- **One run, not a campaign:** this shows the parts working together. The pass rates are the
  module campaigns' and the 40-dose table above.
- **Not modelled:**
  - the funnel can't push back on a module;
  - in the funnel sim, the discs stay fixed at their index position. The pill is already past
    them, at the end of the duct, when it is handed over.
- `--layout 120` runs modules 1, 3 and 5, 120° apart. Results are in
  `results/v7_chain_<layout>.json`.

## Mount: ears and a cradle

![On the electronics floor](on_the_floor.png)

- **Ears:** two ears level with the rim, at the side posts' line (y 16), 92 mm apart. Each has a
  countersunk M3 hole (Ø3.4, head Ø6.6). The ear tops are flush with the rim, so nothing comes
  closer to the deck.
- **Cradle:** one flat part, 10 mm thick, in the posts' plane:
  - a bar on both side post tops, with one M3 × 16 from above into each post's insert (as the old
    brackets and the yoke);
  - two uprights up to the ears, each with an M3 × 6 heat-set insert in its top (Ø4.2 × 7 hole);
  - 45° gussets on the outside, between each upright and the bar.
- **Screws:** one M3 × 10 countersunk through each ear into its insert.
- **Versions:**
  - `cradle_post96` fits the electronics floor (`cad/variants/v7_floor_elec`, posts at x ±96).
  - `cradle_post72` fits the original V7 lower body (posts at x ±72).
- **Why it does not sway** (the problem with the separate brackets):
  - Each ear is clamped flat on its upright, so neither joint can pivot.
  - The cradle is one plate, stiff in its own plane, so the funnel cannot lean sideways.
  - The funnel (63 g) hangs 56 mm in front of the ears, a 0.035 N·m load on two clamped joints.
- **Not used:** the front post, the front bracket, the yoke and chute v5.

## Clearances

Checked against every part of the V7 scene, on the electronics floor and on the V7 lower body.
There is no overlap.

| Part | Closest neighbour |
| --- | --- |
| Funnel | deck 1.5 mm, front panel 2.9 mm, shell 4.0 mm, scale tray 9.6 mm (the ledge under the lip) |
| Cradle | rests on the post tops; deck 8.8 mm, V2 modules 11.0 mm |
| Sensors and caps | 7.6 mm or more from anything but the funnel |

## Printing

![Print orientation](print_orientation.png)

- **Funnel:** floor down (rotate −37° about x).
  - Use **tree supports from the build plate only**. They hold the bowl's outside; none touch the
    inside.
  - The only overhang over the part itself is the tube roof, which bridges 26 mm.
  - Opaque PLA, so the beam is not lit through the walls.
- **Cradle:** on its +y face (rotate −90° about x). No overhang and no supports.

## Files

| File | What |
| --- | --- |
| `funnel.step`, `.stl` | the funnel |
| `cradle_post96.step`, `cradle_post72.step`, `.stl` | the cradle for each post spacing |
| `funnel_v6_set.step` | funnel, cradle (±96), sensors, dowels and caps in place (no pill cup) |
| `ir_*_adafruit2167`, `dowel_*`, `dowel_cap_*` | stand-ins for the checks |
| `scale_tray_fence.step`, `.stl` | the fenced scale tray, to print instead of the V7 tray (`../funnel_v6_tray.py`) |
| `weighed_tray_fence.stl`, `weighed_tray_ramp.stl` | the tray's additions alone; `sim.v7_drop` adds them to the weighed station |
| `manifest.json` | print rotations |

The print set is `print/funnel_v6_2026-12-07/`. The whole dispenser with this funnel, the
electronics floor and six St John's Wort modules is
`cad/variants/v2_v7_x2d/assembly/dispenser_sjw_nh_funnel_v6.step`
(`V7_SET=funnel_v6 python cad/variants/v2_v7_x2d/assembly.py sjw_nh`).

## Rebuild and re-check

```bash
python cad/variants/v2_v7_module/funnel_v6.py
```

```bash
WORKERS=4 python -m sim.v7_funnel_beam record /tmp/ftraj iron_nm70,sambucol_s70,sjw_nh 30
```

This runs without the cup, because this folder has none. `V7_CUP=1` with the v5 cup's STL
copied here reproduces the first table.

```bash
python -m sim.v7_funnel_beam score /tmp/ftraj 36 3
```
