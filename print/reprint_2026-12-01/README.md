# Reprint, 1 Dec

**Back plate: pick the file for your bearing** (both from McMaster's drawings):

| Bearing | File | Flange | Recess (Ø × depth) |
| --- | --- | --- | --- |
| 6383K213 (the 12 bought for the six modules) | `03_backplate_sambucol_s70_for_6383K213.stl` | 20.50 × 1.27 | 21.2 × 2.46 |
| 6384K342 (in module 1 now) | `03_backplate_sambucol_s70_for_6384K342.stl` | 20.65 × 1.52 | 21.2 × 2.70 |

With either, the bearing's proud inner race holds the disc exactly 0.4 mm off the plate (disc
face 3.2 mm above it): **no front washer, no rear spacer**. The 30 Nov plate's recess was right
in depth for 6384K342 but 20.7 across, too tight for its 20.65 flange as printed; the flange
stuck ~2 mm high and the disc face read 5.2 mm. **Module 1 without a reprint:** open that
recess to about 21.2 mm (file, or a 13/16" bit turned by hand) so the flange sits flat on the
bottom.

**Canister** `05_canister_sambucol_s70_screw_ears_FLIP_open_top_down.stl` **+ stub**
`04_stub_sambucol_s70_insert_columns.stl` (reprint both): the crush-rib canister did not hold
(0.15 mm of rib is within print tolerance). Two ears on the canister's rim sit on two columns on
the new stub (low on the stub, away from the relief groove; each hole fully enclosed); each column takes an M3
heat-set insert from the top, and 2 × M3 × 10 go through the ears into them (the kit has no
screw longer than M3 × 16). Print the stub flange down and the canister open top down, no
supports.

**Back plate** `03_backplate_sambucol_s70_for_<bearing>.stl` (opaque): the four stand
tabs had Ø2.5 pilots for thread-forming screws, which ordinary M3 screws will not go into by
hand. Now Ø3.4 clearance holes with an **M3 nut pocket** on each tab's inner face. Same
bearing pockets, posts and stub holes as the 30 Nov plate.

**Motor mount + strap** `07_motor_mount_narrow_ears.stl`, `07_strap.stl` (print both): the
mount's strap ears reached x 15.4 and blocked the heads of the two screws that hold the mount
to the back-plate posts (they sit at x ±17). The ears now stop at x 14.0, with Ø3.4 holes for
an M3 screw and nut; the strap is shorter to match. Checked: post-screw heads and the driver
clear the mount; strap screws (M3 × 16 + nut) clear everything.

**Heat-set holes** (back plate: 4 stub bosses, 2 motor posts): Ø4.0 for M3 heat-set inserts,
now with a 0.6 mm × 45° lead-in at the mouth so the plastic the insert pushes up collects there
and the insert finishes flush (no filing). These holes are for inserts only: a bare M3 screw
does not bite in Ø4. Plain M3 screws + nuts go in the Ø3.4 stand-tab holes.

**Edges:** outer vertical corners rounded (mount 0.5 mm, strap 1 mm, back plate and stub flange
corners 1 mm). Pill-path edges (bore, exit hole, notches) unchanged, as simulated. No bed-edge
chamfers: use the slicer's elephant-foot compensation (Bambu Studio: Quality → Elephant foot
compensation, 0.15 mm) for the first-layer lip.


## Motor gear fit set

Two gears at +0.35 were too tight on the motor's 3 mm D-shaft, although the coupon's "35"
hole fitted: solid gears at fine layers shrink their holes more than the 15 % coupon, and the
squashed first layer narrows the entry. These four have a 0.5 mm lead-in chamfer at both
ends of the bore and step up the clearance. Tell the dots apart on the top face:

| File | Dots | Bore (on Ø3 / 2.5 across the flat) |
| --- | --- | --- |
| `motor_gear_bore_035_1dot.stl` | 1 | +0.35 (as before, now with the lead-in) |
| `motor_gear_bore_045_2dot.stl` | 2 | +0.45 |
| `motor_gear_bore_055_3dot.stl` | 3 | +0.55 |
| `motor_gear_bore_065_4dot.stl` | 4 | +0.65 |

Print all four on one plate, flat (as saved), same settings as before (100 % infill,
0.12–0.16 mm layers). Use the tightest one that pushes on by hand. The D-flat drives it; tell
Claude which one fitted and the default gear is set to it.

Rescuing the gears you already have: twist a 1/8" (3.2 mm) or 3.3 mm drill bit through the
bore by hand (no drill), then shave the flat face lightly with a hobby knife.
