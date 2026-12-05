# Beam-break chute and electronics floor (5 Dec)

The chute replaces the V7 funnel and carries the one beam break. The new rear lower body has
room for two breadboards and the wiring. Details:
- `cad/variants/v2_v7_module/chute_v5_beam/README.md`
- `cad/variants/v7_floor_elec/README.md`

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `08_chute_v5_beam_floor_down.stl` | PLA, **opaque** | as saved (floor down); the roof bridges ≤ 32 mm | 1 |
| `08_pill_cup_floor_down.stl` | PLA | as saved | 1 |
| `08_bracket_front.stl` | PLA | flat | 1 |
| `08_bracket_left_post96.stl`, `08_bracket_right_post96.stl` | PLA | flat | 1 each |
| `09_lower_body_rear_ELEC_floor_down.stl` | PLA | as saved; 226 × 203 × 100.5 | 1 |
| `09_lower_body_front_floor_down.stl` | PLA | as saved (unchanged V7 lobe) | 1 |
| `07_dowel_cap_x4_closed_end_down.stl` | PLA | as saved (use 2) | 1 |

PLA: 0.20 mm layers, 3 walls, 15 % infill, no supports.

## Hardware

- **Beam break:** 1 Adafruit 2167 pair, 2 wood dowels Ø2.3 × 13.5 mm, 2 caps.
- **Chute to brackets:** 3 × M3 countersunk screws from inside the trough, into M3 × 6 heat-set
  inserts in the brackets.
- **Brackets to posts:** 3 × M3 from above into the posts' inserts, as on the V7 funnel.
- **Boards:** 2 full-size 830-point breadboards (adhesive back). The floor assumes 165.1 × 54.6 mm.
- **Wiring:** zip ties up to 3.6 mm wide, and a panel-mount 12 V barrel jack for a Ø11 hole.

## Notes

- The side brackets are the `_post96` versions because this floor moves the side posts out to
  x ±96. On an original V7 lower body, use `chute_v5_beam/bracket_left.stl` and `bracket_right.stl`.
- The original V7 funnel does not fit the new floor's posts.
