# Overnight print set (29 Nov): one Sambucol test module on a Bambu X2D

PLA, 0.4 mm nozzle, 0.20 mm layers, 3 walls, 15 % infill unless noted. No supports on any
plate in folders 1–3. All parts are saved in their print orientation except the canister.

| Plate | Folder | What | Notes |
| --- | --- | --- | --- |
| A (first, short) | `1_first` | fit coupon | Check the bearing pockets, insert holes and bores against your bearings, inserts, shaft and motor before plate B. |
| B | `2_module_x1` | disc, back plate, stub, canister, stand, gears, motor mount, strap, spacers | **Back plate in an opaque colour** (the beam looks through its duct). **Canister: flip it so the open top is on the bed.** Gears (`07_shaft_gear`, `07_motor_gear`): 100 % infill and 0.12–0.16 mm layers (per-object settings); print a second pair as spares. |
| C | `3_chute_set` | chute, pill cup, 3 brackets | Only to test in the V7 housing (replaces the funnel). |
| D–F (optional) | `4_housing_optional` | new deck (modules screw down from above), lower body in two halves | Only to rebuild the housing on the X2D. The two lower-body halves need supports where the original V7 lower body did. |

Firmware for this disc (8 pockets, 45°): `PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SAMBUCOL_OPEN pio run -e motion`.
Hardware and assembly: `cad/variants/v2_v7_x2d/README.md`.

Disc: `sambucol_s70`, an open notch 70 % of the tablet's thickness deep (2.83 mm): a flat
tablet sits in it, but a tablet standing on edge is top-heavy and falls out, so two can't ride
up together. In the 40-trial hard case (4 tablets) it gave 120/120 good doses, against
119/120 for the 3.75 mm notch and 116/120 for the closed pocket (`results/sambucol_stress.md`).
Files 02–05 are a matched set (the disc depth moves the back plate and stub); never mix them
with another kit's. The 200-trial campaign runs overnight.

## Assembly (one module, using the numbered parts)

Before you start: press-fit checks on **01 fit coupon** (bearing pocket, insert hole, 1/4" bore,
motor D-bore). If a fit is wrong, fix the slicer's hole compensation before going on.

1. **Inserts.** 03 back plate: 4 × M3 × 6 heat-set inserts into the bosses on its back (stub
   holes, flush with the boss ends) and 1 into the end of each motor post (2).
2. **Bearings.** One R4-ZZ into the pocket in the front of 03, the other into the rear end of
   its bearing tube. Push on the outer race only.
3. **Disc and shaft.** Cut the BOM 1/4" D-shaft (McMaster 8632T139) to about 41 mm. Press 02
   disc onto it, flat into the D-bore (shaft end flush with the top
   of the disc's centre boss). Slide 07 spacer on behind the disc and pass the shaft through
   both bearings from the front.
4. **Shaft gear.** 07 rear spacer onto the shaft behind the rear bearing, then 07 shaft gear
   (gear face toward the bearing). Hold the disc down, push the gear against the spacer and
   tighten its M3 × 6 set screw (nut in the hub) onto the shaft's flat. The disc turns freely with no end play you can feel.
5. **Stub.** 04 stub onto the front of 03 with 4 × M3 × 12 into the inserts; its relief
   groove goes over the exit hole (12 o'clock).
6. **Motor.** 07 motor gear onto the gearmotor's D-shaft, flush with the shaft end, one drop of
   CA on the flat. Motor into 07 motor mount (gearbox face against the front wall), 07 strap
   over it with 2 × M3 × 8, then the mount onto the two posts with 2 × M3 × 12. Turn the disc
   by hand: the gears mesh across their full width and the disc turns smoothly.
7. **Beam break.** IR emitter and receiver into the two holes across the duct of 03.
8. **Stand.** 03 (with everything on it) between the cheeks of 06 stand; 4 × M3 × 12
   thread-forming screws through the cheeks into the four tabs. Drive each straight; stop
   when snug.
9. **Onto the deck.** New deck (09): 2 × M3 × 10 from above through the stand's ears into
   M3 × 4 inserts pressed into the deck top. Your current V7 deck: 2 × M3 × 6 inserts into the
   stand's two bosses from underneath, then the V7's 2 × M3 × 12 from under the deck.
10. **Canister.** Fit 05: its cap slab drops into the upper half of the stub's bore with the
    key in the relief groove (it fits one way only, rim upright). **No glue needed.** Push it down firmly: four crush ribs on the cap slab (at 30°, 50°, 130°, 150°, clear of the exit-relief groove) grip the stub's bore (it comes off again with a firm pull). Even without them, about
    64 % of its weight pushes it into the stub along the bore axis, the slab stops it sliding
    sideways, the key stops it turning, and its centre of mass sits well inside the seat
    (7.7 mm from the axis, seat radius 32.8 mm; with 30 tablets in it, closer still). It
    lifts off for cleaning. Don't pick the module up by the canister; tape round the joint
    if you want it held for carrying.
11. **Chute set (08), if testing in the housing:** remove the V7 funnel; brackets onto the three
    funnel posts with M3 × 16 (inserts in the brackets); lower the chute 40 mm behind its place,
    slide it forward, screw it to the brackets (M3 × 16 countersunk at the sides, M3 × 12 at
    the front); pill cup on the weighing tray (tare with the empty cup).

Bench test first: with the module off the dispenser, run single indexes with 2–3 tablets
loaded several times (the hardest case), then a full canister.
