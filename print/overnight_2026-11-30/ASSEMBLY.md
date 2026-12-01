# Assembly, 30 Nov overnight set: one Sambucol module (module 1)

Everything you need is on this page. It replaces the steps in the 29 Nov README and the 30 Nov
reprint notes. Picture of the parts: `print/parts_sheet.png` and `print/module_exploded.png`.

## Which printed part comes from where

| # | Part | Use the file from | Notes |
| --- | --- | --- | --- |
| 02 | Disc (Sambucol, 8 notches) | **30 Nov** `1_module1_reprint/02_disc_sambucol_s70_BOMshaft.stl` | D-bore for the BOM shaft. The 29 Nov disc does not fit it |
| 03 | Back plate (opaque) | **1 Dec** `print/reprint_2026-12-01/03_backplate_sambucol_s70_for_<bearing>.stl` | pick the file for the bearing you fit: `for_6383K213` (the 12 bought) or `for_6384K342` (in module 1 now). Flange recess Ø21.2, depth set so the disc sits 0.4 mm off the plate with no washer |
| 04 | Stub | **1 Dec** `print/reprint_2026-12-01/04_stub_sambucol_s70_insert_columns.stl` | two columns with heat-set inserts for the canister screws (your kit has no M3 × 30) |
| 05 | Canister | **1 Dec** `print/reprint_2026-12-01/05_canister_sambucol_s70_screw_ears_FLIP_open_top_down.stl` | two screw ears: held by 2 × M3 × 10 into inserts in the new stub, no glue (the 30 Nov crush-rib canister does not hold) |
| 06 | Stand | **29 Nov** `2_module_x1/06_stand.stl` (or one from `2_modules2-6_x5`) | unchanged |
| 07 | Shaft gear | **29 Nov** `2_module_x1/07_shaft_gear.stl` (or one from `2_modules2-6_x5`) | unchanged |
| 07 | Motor mount, strap | **1 Dec** `print/reprint_2026-12-01/07_motor_mount_narrow_ears.stl`, `07_strap.stl` | the 30 Nov mount's strap ears block the post screws' heads |
| 07 | Motor gear | **1 Dec** `print/reprint_2026-12-01/` (fit set) | the tightest that pushes on by hand |
| 08 | Chute, pill cup, 3 brackets | **29 Nov** `3_chute_set/` | only to test in the V7 housing |

Check each printed back plate, disc and stub belong to the same kit (`sambucol_s70`): the disc
depth sets where the back plate and stub sit, so never mix kits.

## Hardware for one module

| Item | Qty |
| --- | --- |
| 1/4" D-profile shaft, McMaster 8632T139 (BOM, 11/17): your 2" (50.8 mm) shafts as they are, no cutting (checked: clears everything; ~9 mm sits behind the shaft gear) | 1 |
| Flanged bearing, McMaster 6383K213 (BOM): 1/4" bore, 11/16" OD, flange Ø20.4 × 1.1 | 2 |
| Pololu gearmotor with encoder (#5229) | 1 |
| M3 × 6 heat-set inserts (OD 5): 4 in the back plate's stub bosses, 2 in the motor posts | 6 |
| M3 × 12 socket screws: stub to back plate (2), motor mount to posts (2) | 4 |
| **M3 × 10** screws (M3 × 12 also fits): canister ears into the 2 inserts in the stub's columns | 2 |
| M3 heat-set inserts in the stub's 2 columns (from the top) | 2 |
| M3 × 10 or M3 × 12 screws + 4 M3 nuts: stand to back plate (nuts in the tab pockets). M3 × 16 grazes the motor posts: if that is all you have, add two nuts under the head as spacers | 4 + 4 nuts |
| M3 × 16 screws + 2 M3 nuts, strap to motor mount | 2 + 2 nuts |
| M3 × 6 set screw + M3 nut, shaft gear | 1 each |
| IR break-beam pair, 3 mm (Adafruit 2167) | 1 |
| Deck mounting: new X2D deck: 2 × M3 × 10 + 2 × M3 × 4 inserts; current V7 deck: 2 × M3 × 6 inserts in the stand + the V7's 2 × M3 × 12 | |
| Shaft collar, McMaster 9414T6 (BOM), optional, behind the shaft gear | 1 |

No glue anywhere.

## Steps

1. **Inserts.** Heat-set 4 × M3 × 6 inserts into the bosses on the back of 03 (the stub
   holes; flush with the boss ends) and 1 into the end of each motor post (2).
   Also drop an M3 nut into the hex pocket on the inner face of each of the four tabs
   (a strip of tape over each holds it until step 9).
2. **Front bearing.** From the front of 03 (the disc side), push the bearing's **body** into
   the bore so its **flange ends up on top**, sitting down in the shallow round recess (it
   finishes about 1.6 mm below the plate's front face). Push on the flange or outer race only.
   **Check:** the flange is below the plate surface, not on top of it, and the inner race's top
   is about flush with the plate face (design: 0.15 mm below). If the flange will not drop into
   the recess, open the recess to about 21.2 mm. A flange resting on the surface lifts the disc
   about 2.6 mm and makes the pockets too deep (tablets stack).
3. **Rear bearing.** Press it into the back end of the bearing tube until its flange sits on
   the tube end.
4. **Shaft and disc.** Use the 2" shaft uncut. Press 02 disc onto it, the shaft's flat
   in the disc's D-bore. The shaft end must **not stick out past the top of the disc's centre
   boss** (flush or a little below is fine). Pass the shaft through both bearings from the
   front. **No front washer or spacer** with the 1 Dec back plate: the disc sits straight on
   the front bearing's proud inner race, which holds it 0.4 mm off the plate.
   **Check:** the disc's flat face is **about 3.2 mm** above the back plate's front face
   (3.1–3.4 is fine) and it turns freely. If it reads about 5 mm, the bearing's flange is not
   down in its recess (step 2).
5. **Shaft gear.** **No rear spacer**: slide 07 shaft gear on behind the rear bearing, gear
   face toward the bearing, and push it against the bearing's proud inner race (that keeps
   it about 1.4 mm off the flange). Hold the disc against the front bearing and tighten the
   gear's M3 × 6 set screw (nut in the hub) onto the shaft's flat. The disc turns freely, with
   no end play you can feel and a visible gap (about 0.4 mm) between the disc and the back
   plate. Optional: the collar behind the gear.
6. **Stub.** 04 onto the front of 03, its relief groove over the exit hole (12 o'clock). Put
   M3 × 12 screws in the **two flange holes nearest the relief groove**. The other two flange holes
   stay empty; the canister screws into the stub's two columns instead.
7. **Motor.** Slide 07 motor gear onto the motor's D-shaft and **line it up with the shaft
   gear, about 1.5 mm short of the shaft end** (not flush: Pololu's shaft is 10 mm long, the
   gear plane is 2.5–8.5 mm from the gearbox face). Tape on the shaft holds it if it creeps.
   Motor into 07 motor mount, gearbox face against the front wall, **encoder connector side
   up, toward the shaft** (the encoder board stands 3 mm proud on that side; facing down it
   hits the stand's base). **First** screw the mount onto the two posts with 2 × M3 × 12 (into
   the inserts); their heads sit beside the strap ears. **Then** the strap over the open side:
   2 × M3 × 16 through the strap and the ears, an M3 nut on each (turn the nut so a flat faces
   the motor sleeve). Snug: the strap's rib presses the motor into the channel. Turn the disc
   by hand: the two gears line up face to face and mesh across their full width.
8. **Beam break.** IR emitter and receiver into the two holes across the duct of 03.
9. **Stand.** 03, with everything on it (nuts in the tab pockets from step 1), between the cheeks of 06; 4 ×
   M3 × 10 (or × 12) through the cheeks and tabs into the nuts. Snug.
10. **Deck.** New X2D deck: 2 × M3 × 10 from above through the stand's ears into M3 × 4
    inserts in the deck top. Current V7 deck: 2 × M3 × 6 inserts into the stand's two bosses
    from underneath, then the V7's 2 × M3 × 12 from under the deck. For the bench test, the
    stand can just sit on the table.
11. **Canister.** First press an M3 heat-set insert into the top of each of the stub's two
    columns (low on the stub, on the far side from the relief groove), flush. Then fit the canister:
    its cap slab goes into the upper half of the stub's bore with the key in the relief groove
    (fits one way only, rim upright); the two ears land on the two columns. 2 × M3 × 10 through
    the ears into the inserts. Snug, not tight (PLA ears). To clean: two screws out, canister off.
12. **Chute set (08), only in the housing:** take out the V7 funnel; brackets onto the three
    funnel posts with M3 × 16 (inserts in the brackets); lower the chute in 40 mm behind its
    place, slide it forward and screw it to the brackets (M3 × 16 countersunk at the sides,
    M3 × 12 at the front); pill cup on the weighing tray, then tare with the cup empty.

## Firmware and first test

Build the motion firmware for the Sambucol disc (8 notches, 45°, rocks after 4 empty notches):

```bash
PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SAMBUCOL_OPEN pio run -e motion
```

With the partner's Arduino sketch (`prototype/2026-11-26/firmware/Motor_Feather_V2`), set 8
pockets. The scale threshold assumes a 0.40 g tablet: weigh one and adjust.

Bench test, module off the dispenser:
1. Turn the disc by hand one full turn: no rubbing, gears mesh.
2. Load 2–3 tablets (the hardest case) and run single dispenses several times: one tablet per
   dose, beam counts it.
3. Then a full canister.

Simulated for this exact set (`results/sambucol_stress.md`): 599 / 600 dispenses over 200
trials, 1 double (caught by the beam count and the scale).
