# Funnel v6 "paddle" with the beam break (7 Dec)

A round funnel with a tube spout. It replaces chute v5, the yoke and the front bracket, and fits
the same floor. Details: `cad/variants/v2_v7_module/funnel_v6/README.md`.

**No pill cup.** The pills drop straight into the scale's tray, where the user takes them out.
**Also print the fenced scale tray** (`print/scale_tray_fence_2026-12-07/`) in place of the V7
tray. Without its fence, pills can go over the tray's front edge when several land in a row.

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `08_funnel_v6_floor_down.stl` | PLA, **opaque** | as saved (floor down). **Tree supports, build plate only.** The tube roof bridges 26 mm. | 1 |
| `08_cradle_post96_PLUSY_face_down.stl` | PLA | as saved (on its +y face); no supports | 1 |
| `08_cradle_post72_for_V7_lower_body_PLUSY_face_down.stl` | PLA | same | only for the original V7 lower body (posts at x ±72), instead of the one above |
| `07_dowel_cap_x4_closed_end_down.stl` | PLA | as saved (use 2) | 1 (skip if you have caps) |

PLA: 0.20 mm layers, 3 walls, 15 % infill.

STEP files for Onshape are in `step/`. `funnel_v6_set.step` has everything in place.

## Hardware

| Item | Qty | Where |
| --- | --- | --- |
| M3 × 6 heat-set insert | 2 | one in the top of each cradle upright |
| M3 × 16 screw | 2 | through the cradle bar into the two side posts' inserts (as the old brackets) |
| M3 × 10 countersunk screw | 2 | down through the funnel's ears into the cradle's inserts |
| Adafruit 2167 IR beam break pair | 1 | on the tube's pads |
| Wood dowel Ø2.3 × 13.5 | 2 | one per sensor |
| Dowel cap | 2 | from `07_dowel_cap_x4_closed_end_down.stl` |

## Assembly

1. Press an M3 × 6 insert into the top of each cradle upright.
2. Screw the cradle onto the two side posts (2 × M3 × 16). The gussets face outward.
3. Fit the sensors on the funnel's pads: lens ring into the pocket, leads up the slope, dowel
   through the sensor into the socket, cap on the dowel. Emitter on the left, receiver on the right.
4. Lower the funnel between the uprights until its ears sit on them. Fix it with
   2 × M3 × 10 countersunk.
5. Fit the deck. Do not put a cup in the tray. If you have the v5 cup, leave it out.

## Notes

- The front post is not used.
- Chute v5, the yoke, the front bracket, the left and right brackets and the pill cup are not
  needed.
- Re-tare the scale with the tray empty. The cup's weight is no longer on it.
