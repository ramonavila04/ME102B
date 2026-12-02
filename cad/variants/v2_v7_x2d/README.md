# Geared V2 modules with vertical canisters on the V7, built on a Bambu X2D

The dispensing module is the vertical-canister V2 module (`../v2_v7_vertical`, on
`../v2_v7_module`), now with a kit for the team's test tablet: **Sambucol Black Elderberry,
Ø10 × 4.2 mm** (`sambucol_open`, open notch). This folder (`python cad/variants/v2_v7_x2d/build.py sambucol_open`)
adds the parts that make it quicker to assemble and printable on an X2D
(256 × 256 × 260 mm).

## What changed for assembly (DFA)

| Before | Now | Effect |
| --- | --- | --- |
| Base + 2 cheeks, cheeks glued into slots; 4 M3 × 12 + 4 loose nuts into the back plate tabs | **One-piece stand** (base and cheeks printed together); **4 M3 × 10 screws** into M3 × 6 heat-set inserts in the tabs (6 mm thick; the 2 Dec plates; earlier plates had nut pockets) | −2 parts, −4 nuts, no glue |
| Module screwed to the deck from **underneath** (lift the deck, with all six modules, to change one) | Two ears per stand take **M3 × 10 from above** into M3 × 4 inserts in the new deck. The stand keeps the V7 inserts underneath, so it also mounts on your current deck | A module comes off from above |
| V7 enclosure: one 226 × 277 × 160 mm body, does not fit the X2D | **Lower body split** at y = −90 (behind the weighing station): round body + front lobe, joined by two dovetails, no fasteners; the lobe drops in from above | Every part fits the bed |

Checks (all scripted, results below were run on this geometry):

| Check | Result |
| --- | --- |
| Fits 256 × 256 × 260 | stand 88 × 53 × 60; deck 226 × 226 × 5; body 226 × 203 × 100; lobe 138 × 80 × 40; back plate 68 × 80 × 41; every module part and the chute/cup/brackets already fit |
| `check_printability.py parts/manifest.json` | stand, deck, back plate: pass (no supports). The two lower-body pieces show the **same** overhang as the team's original V7 lower body cut at the same place (67.6 and 34.7 mm²); the joint adds none: print them as the original was printed |
| Stand vs its own module, both neighbours, V7 shell, screen panel, weighing station | no overlap; 3.0 mm between neighbouring stands |
| Tool access | a straight driver reaches both ear screws from above past the canister, disc and both neighbours; all four cheek screws from the side (bench assembly, before the module goes on the deck) |
| Lower body | the lobe lowers straight in from 40 mm without touching; no overlap with the weighing station, screen panel, shell, deck, chute, cup or brackets (one 52 mm³ overlap with the funnel posts is in the original V7 model too) |
| Shaft | BOM shaft, McMaster 8632T139 (1/4" D-profile, 11/17 order): its flat runs the whole length, so the disc's D-bore and the gear's set screw seat anywhere. Cut it to about 41 mm; longer (47.5, 57 mm checked) clears everything, the extra sitting behind the gear hub |

## Are printed gears the right choice? (first principles)

The pair is 14 teeth each, module 1.5, 6 mm wide, 1:1, 21.15 mm apart. It only moves the motor
beside the shaft so six modules fit the V7 deck; speed and torque are unchanged.

| Load case | Motor torque | Tooth force (T / 10.5 mm) | Lewis bending stress σ = F / (b·m·Y), Y = 0.277 | vs printed PLA, ~30–50 MPa |
| --- | --- | --- | --- | --- |
| Normal dispensing (simulated peak over 3 trials) | 0.074 N·m | 7 N | **2.8 MPa** | margin > 10 |
| Gearbox's recommended maximum (the sim's torque cap) | 1.0 N·m | 95 N | 38 MPa | about 1: this is where the firmware's stall detection must stop the motor (it does within 0.3 s and reverses) |

- At the loads it sees the gear is lightly stressed. At a hard jam it is about as strong as the
  gearbox itself (Pololu's recommended limit), so the cheap printed gear, not the motor, is the
  part that would give: easy to replace.
- Wear: a dose moves 1–16 × 90°; even 6 modules × several doses a day is well under 10⁵ tooth
  contacts a year.
- Backlash: simulated at a worst-case 3° with the meshing modelled: 200 / 200 trials for
  iron and small tablets (`results/v2_v7_module_gear/`).
- Print the gears flat at 0.12–0.16 mm layers with 100 % infill; print a spare pair.
  Laser-cut gears are possible (Delrin, not acrylic), but the shaft gear needs a set-screw hub
  that a flat plate cannot give.

## Print list

### A. Tomorrow's prototype: one module, bench or on your current V7 deck

| Part | File | Qty | On the bed | Notes |
| --- | --- | --- | --- | --- |
| Fit coupon (first) | `cad/variants/v2_v7_module/fit_test/fit_coupon.stl` | 1 | flat | sets bearing, insert and bore fits |
| Disc | `cad/variants/v2_v7_module/sambucol_s70/disc.stl` | 1 | back face down (as saved) | 8 open notches, 2.83 mm deep |
| Back plate | `cad/variants/v2_v7_x2d/parts/backplate_sambucol_s70.stl` | 1 | as saved (front face down) | opaque colour: the beam looks through the duct |
| Stub | `cad/variants/v2_v7_vertical/sambucol_s70/stub.stl` | 1 | flange down (as saved) | |
| Canister | `cad/variants/v2_v7_vertical/sambucol_s70/canister.stl` | 1 | **turn over: open top on the bed** | saved upright |
| Stand | `cad/variants/v2_v7_x2d/parts/stand.stl` | 1 | base down (as saved) | replaces base + 2 cheeks |
| Shaft gear, motor gear | `cad/variants/v2_v7_module/common/shaft_gear.stl`, `motor_gear.stl` | 1 each (+1 spare) | gear face down | 100 % infill, fine layers |
| Motor mount, strap | `cad/variants/v2_v7_module/common/motor_mount.stl`, `strap.stl` | 1 each | as listed in `../v2_v7_module/README.md` | |
| Spacers | `cad/variants/v2_v7_module/common/spacer.stl`, `rear_spacer.stl` | 1 each | flat | |

About 127 cm³ of solid per module (most of it the canister, back plate and stand).

To test in the V7 housing as well: `cad/variants/v2_v7_module/chute/` chute, pill cup and the
three brackets (replace the funnel).

### B. The full dispenser on the X2D

Six of set A (with the gears) plus, once: `parts/deck_x2d.stl` (top up, as the V7 deck),
`parts/lower_body_rear.stl` and `parts/lower_body_front.stl` (floor down; supports where the
original V7 lower body needed them), the chute set above, and the unchanged V7 shell, screen
panel and weighing station from the team's Onshape model.

### Hardware per module

| Item | Qty |
| --- | --- |
| 1/4" D-profile shaft, McMaster 8632T139 (BOM, 11/17), cut to about 41 mm | 1 |
| R4-ZZ bearing | 2 |
| Pololu gearmotor (your existing #5229) | 1 |
| M3 × 10 screws (stand to back-plate tabs) + 4 M3 × 6 heat-set inserts in the tabs | 4 |
| M3 × 10 socket screws, ears to deck (from above) | 2 |
| M3 × 4 heat-set inserts in the deck (OD 5) | 2 (12 per dispenser) |
| M3 × 6 heat-set inserts: back plate (4 stub bosses, 2 motor posts); stand (2, only for the old deck) | 6 (+2) |
| M3 × 12 socket screws: stub to back plate (4), motor mount to posts (2) | 6 |
| M3 × 6 set screw + M3 nut, shaft gear | 1 each |
| M3 × 8 self-tapping screws, strap | 2 |
| IR break-beam pair, 3 mm | 1 |

## Which Sambucol disc

Two pocket styles were tried for the Ø10 × 4.2 mm tablet, 40 trials each of the hardest case
(4 tablets loaded, 3 doses; `results/sambucol_stress.md`):

- **Closed pocket + liner rib** (`sambucol`, 4 pockets): tablets stand on edge against the
  liner at the bottom of the pool and are never picked up: **misses** (a false "refill").
- **Open notch, 70 % deep** (`sambucol_s70`): **use this one.** 120 / 120; a tablet on edge topples out of the shallow notch (the caplet fix, rev 34). The 55 % version also scored 120 / 120.
- **Open notch, 3.75 mm deep** (`sambucol_open`): 1 double in
  120 dispenses: two tablets standing on edge side by side in one notch (2 × 4.2 mm fits the
  10.85 mm notch). A double is caught by the beam count and the scale (firmware DOUBLE).

Neither is a clean 200 / 200 yet: the open notch is the prototype to print and test.

## Firmware for the Sambucol disc

The open-notch disc has **8 pockets: one index is 45°**. Build with the kit's constants:

```bash
PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SAMBUCOL_OPEN pio run -e motion
```

(`include/mechanism.h`, block `MECH_PILL_SAMBUCOL_OPEN`: 45° at 25 rpm, rock after 8 empty
pockets, scale threshold 0.32 g = 80 % of an assumed 0.40 g tablet: weigh yours). With the
partner's Arduino sketch (`prototype/2026-11-26/firmware/Motor_Feather_V2`), set 8 pockets.

## Assembly of one module

1. Inserts: 4 in the stub bosses and 2 in the motor posts of the back plate (flush); for the
   new deck, the 12 M3 × 4 inserts from its top face.
2. Bearings into the back plate; disc pressed on the D-shaft (flat in the disc's D-bore; shaft end flush with
   the disc boss); front spacer; shaft through both bearings; rear spacer; shaft gear with its
   set screw on the flat at 37.4 mm. The disc turns freely with no end play.
3. Stub onto the back plate (4 × M3 × 12, relief groove over the exit hole).
4. Motor gear on the motor shaft (flush, one drop of CA); motor in the mount; strap
   (2 × M3 × 8); mount onto the posts (2 × M3 × 12). Turn the disc by hand: full-width mesh.
5. Back plate into the stand between the cheeks; 4 × M3 × 10 through the cheeks into the tabs'
   heat-set inserts (pressed in from the tabs' outer faces beforehand, flush). Snug.
6. Stand onto the deck: 2 × M3 × 10 from above through the ears (new deck), or the V7's
   2 × M3 × 12 from below (old deck).
7. Canister: cap slab into the stub's upper bore with its key in the relief groove (fits one
   way). No glue needed: four crush ribs on the slab (0.15 mm into the bore) hold it by friction; gravity also seats it (64 % of its weight acts along the bore into the
   stub). It pulls off for cleaning; your current stub needs no change.

## Open

- Sambucol: neither pocket style passes cleanly (above); the open notch is the one to test.
- Nothing in this folder has been printed. Print the fit coupon and one module first.
- `ASSUMPTIONS.md` P2 and X1–X4 list what is assumed (tablet band and mass, shaft flats,
  thread-forming screws, the dovetail fit).
