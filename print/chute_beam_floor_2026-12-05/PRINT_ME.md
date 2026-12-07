# Beam-break chute and electronics floor (5 Dec)

The chute replaces the V7 funnel and carries the one beam break. The new rear lower body has
room for two breadboards and the wiring. Details:
- `cad/variants/v2_v7_module/chute_v5_beam/README.md`
- `cad/variants/v7_floor_elec/README.md`

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `08_chute_v5_beam_floor_down.stl` (**7 Dec: reprint**, the left rib now sits under its screw) | PLA, **opaque** | **rotate −37° about x** so the floor lies on the bed (the file is saved in the dispenser's frame); the roof bridges ≤ 32 mm | 1 |
| `08_pill_cup_floor_down.stl` | PLA | as saved | 1 |
| `08_bracket_front.stl` | PLA | flat | 1 |
| `08_yoke_post96_PLUSY_face_down.stl` (6 Dec: replaces the left and right brackets) | PLA | lying on its +y face (back face); no overhang | 1 |
| `08_yoke_post72_for_V7_lower_body_PLUSY_face_down.stl` | PLA | same | only for the original V7 lower body (posts at x ±72) |
| `09_lower_body_rear_ELEC_floor_down.stl` | PLA | as saved; 226 × 203 × 100.5 | 1 |
| `09_lower_body_front_floor_down.stl` | PLA | as saved (unchanged V7 lobe) | 1 |
| `07_dowel_cap_x4_closed_end_down.stl` | PLA | as saved (use 2) | 1 |

PLA: 0.20 mm layers, 3 walls, 15 % infill, no supports.

## Hardware

- **Beam break:** 1 Adafruit 2167 pair, 2 wood dowels Ø2.3 × 13.5 mm, 2 caps.
- **Chute to yoke and front bracket:** 3 × M3 countersunk screws from inside the trough, into
  M3 × 6 heat-set inserts (2 in the yoke's cheeks, 1 in the front bracket).
- **Yoke and front bracket to posts:** 3 × M3 from above into the posts' inserts, as on the V7 funnel.
- **Boards:** 2 full-size 830-point breadboards (adhesive back). The floor assumes 165.1 × 54.6 mm.
- **Wiring:** zip ties up to 3.6 mm wide, and a panel-mount 12 V barrel jack for a Ø11 hole.

## Notes

- The yoke replaces the left and right brackets; it stops the chute swaying. Use `yoke_post96`
  with this floor, or `yoke_post72` on an original V7 lower body.
- The original V7 funnel does not fit the new floor's posts.
