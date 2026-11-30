# Assembly, 30 Nov overnight set: one Sambucol module (module 1)

Everything you need is on this page. It replaces the steps in the 29 Nov README and the 30 Nov
reprint notes. Picture of the parts: `print/parts_sheet.png` and `print/module_exploded.png`.

## Which printed part comes from where

| # | Part | Use the file from | Notes |
| --- | --- | --- | --- |
| 02 | Disc (Sambucol, 8 notches) | **30 Nov** `1_module1_reprint/02_disc_sambucol_s70_BOMshaft.stl` | D-bore for the BOM shaft. The 29 Nov disc does not fit it |
| 03 | Back plate (opaque) | **30 Nov** `1_module1_reprint/03_backplate_sambucol_s70_OPAQUE.stl` | pockets for the BOM flanged bearings |
| 04 | Stub | **29 Nov** `2_module_x1/04_stub_sambucol_s70.stl` | unchanged; no new stub needed for the crush ribs |
| 05 | Canister | **30 Nov** `1_module1_reprint/05_canister_sambucol_s70_crushribs_FLIP_open_top_down.stl` | four crush ribs, no glue |
| 06 | Stand | **29 Nov** `2_module_x1/06_stand.stl` (or one from `2_modules2-6_x5`) | unchanged |
| 07 | Shaft gear | **29 Nov** `2_module_x1/07_shaft_gear.stl` (or one from `2_modules2-6_x5`) | unchanged |
| 07 | Motor gear, spacer, rear spacer, motor mount, strap | **30 Nov** `1_module1_reprint/` | bores from your fit coupon; strap takes M3 × 8 |
| 08 | Chute, pill cup, 3 brackets | **29 Nov** `3_chute_set/` | only to test in the V7 housing |

Check each printed back plate, disc and stub belong to the same kit (`sambucol_s70`): the disc
depth sets where the back plate and stub sit, so never mix kits.

## Hardware for one module

| Item | Qty |
| --- | --- |
| 1/4" D-profile shaft, McMaster 8632T139 (BOM, 11/17), cut to about 41 mm (longer is fine) | 1 |
| Flanged bearing, McMaster 6383K213 (BOM): 1/4" bore, 11/16" OD, flange Ø20.4 × 1.1 | 2 |
| Pololu gearmotor with encoder (#5229) | 1 |
| M3 × 6 heat-set inserts (OD 5): 4 in the back plate's stub bosses, 2 in the motor posts | 6 |
| M3 × 12 socket screws: stub to back plate (4), motor mount to posts (2) | 6 |
| M3 × 12 thread-forming screws (or M3 × 12 socket screws driven straight into the pilots): stand to back plate | 4 |
| M3 × 8 screws, strap to motor mount | 2 |
| M3 × 6 set screw + M3 nut, shaft gear | 1 each |
| IR break-beam pair, 3 mm (Adafruit 2167) | 1 |
| Deck mounting: new X2D deck: 2 × M3 × 10 + 2 × M3 × 4 inserts; current V7 deck: 2 × M3 × 6 inserts in the stand + the V7's 2 × M3 × 12 | |
| Shaft collar, McMaster 9414T6 (BOM), optional, behind the shaft gear | 1 |

No glue anywhere.

## Steps

1. **Inserts.** Heat-set 4 × M3 × 6 inserts into the bosses on the back of 03 (the stub
   holes; flush with the boss ends) and 1 into the end of each motor post (2).
2. **Front bearing.** Press it into the front of 03 (the disc side), flange first, until the
   flange sits in its conical seat. Push on the outer race or flange only.
3. **Rear bearing.** Press it into the back end of the bearing tube until its flange sits on
   the tube end.
4. **Shaft and disc.** Cut the shaft to about 41 mm. Press 02 disc onto it, the shaft's flat
   in the disc's D-bore, shaft end flush with the top of the disc's centre boss. Slide 07
   spacer on behind the disc. Pass the shaft through both bearings from the front.
5. **Shaft gear.** 07 rear spacer onto the shaft behind the rear bearing, then 07 shaft gear,
   gear face toward the bearing. Hold the disc against the front bearing, push the gear
   against the rear spacer and tighten its M3 × 6 set screw (nut in the hub) onto the
   shaft's flat. The disc should turn freely with no end play you can feel. Optional: the
   collar behind the gear.
6. **Stub.** 04 onto the front of 03 with 4 × M3 × 12 into the inserts, its relief groove over
   the exit hole (12 o'clock).
7. **Motor.** Slide 07 motor gear onto the motor's D-shaft, flush with the shaft end. The
   flat drives it; at the coupon's "35" fit it can slide along the shaft, so if it creeps
   off the end during the test, a drop of CA (when you have some) or a wrap of tape on the
   shaft holds it. Motor into 07 motor mount, gearbox face against the front wall; 07
   strap over it with 2 × M3 × 8; mount onto the two posts with 2 × M3 × 12. Turn the disc by
   hand: the gears mesh across their full width and turn smoothly.
8. **Beam break.** IR emitter and receiver into the two holes across the duct of 03.
9. **Stand.** 03, with everything on it, between the cheeks of 06; 4 screws through the
   cheeks into the four tabs. Drive each straight; stop when snug.
10. **Deck.** New X2D deck: 2 × M3 × 10 from above through the stand's ears into M3 × 4
    inserts in the deck top. Current V7 deck: 2 × M3 × 6 inserts into the stand's two bosses
    from underneath, then the V7's 2 × M3 × 12 from under the deck. For the bench test, the
    stand can just sit on the table.
11. **Canister.** 05's cap slab goes into the upper half of the stub's bore with its key in
    the relief groove (fits one way only, rim upright). Push it down firmly: the four crush
    ribs grip the bore. It pulls off for cleaning. Don't lift the module by the canister.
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
