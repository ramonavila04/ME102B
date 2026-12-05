# V7 electronics floor (5 Dec)

A new rear lower body for the V7 enclosure (X2D split, see `cad/variants/v2_v7_x2d`). Its floor
fits two full-size breadboards plus the wiring for:
- three motors;
- the beam break;
- the screen, pot and buttons;
- two ESP32 Feathers.

The front lobe (`lower_body_front`) is unchanged.

![Plan](floor_plan.png)

```bash
python cad/variants/v7_floor_elec/build.py
```

## Files (`parts/`)

| File | Print | Notes |
| --- | --- | --- |
| `lower_body_rear_elec.stl` / `.step` | floor down, no supports | replaces `v2_v7_x2d/parts/lower_body_rear`; 226 × 203 × 100.5, fits the X2D |
| `bracket_right_post96.stl`, `bracket_left_post96.stl` | flat, as the chute's brackets | the chute's side brackets for the moved posts |
| `standin_*.stl` | not printed | breadboards and Feathers, for checks |

## What changed against the V7 lower body

- **Breadboards:**
  - I assumed full-size 830-point boards (165.1 × 54.6 mm, 63 rows, as in the prototype drawing).
  - Both lie long side left to right:
    - **A** (display Feather, TFT, pot, buttons, RTC, HX711) at the front, y −60.8 to −5.2;
    - **B** (motor Feather and the motor drivers) at the back, y 8.7 to 64.3.
  - Low corner stops (5 mm high) locate each board, with a 0.5 mm gap around it. Use the board's
    adhesive back to hold it down.
  - Clearances: 4.75 mm or more from any post, and 4.9 mm from the wall.
- **Harness space:**
  - A 13.9 mm lane between the boards.
  - About 35 × 120 mm behind board B for the 12 V parts (fuse, ground block, buck converter).
  - 7–12 mm between each board end and the wall for the motor and beam-break leads.
  - Under the chute there are 40 mm or more above the boards' tops everywhere.
- **12 zip-tie anchors:**
  - 4 along the lane, 4 beside the board ends, 2 toward the front panel and scale, 2 in the 12 V area.
  - Each is a block with a 4.6 × 2.2 mm tunnel for ties up to 3.6 mm wide.
- **Rear wall openings:**
  - Two 12 × 8 mm slots for the two Feathers' USB cables.
  - A Ø11 hole for a panel-mount 12 V barrel jack.
  - All have 45° roofs.
- **Side funnel posts moved from x ±72 to x ±96** (same y 16, height, top insert and fillet).
  - On the V7 floor they stand where the boards go, so only one board fits between them.
  - The chute's side brackets have a longer arm: print `bracket_*_post96`.
  - The front post and front bracket are unchanged.
  - The original V7 funnel does not fit the moved posts. This floor goes with the chute
    (`cad/variants/v2_v7_module/chute_v5_beam`).

## Checks

| Check | Result |
| --- | --- |
| Overlap with the front lobe, the shell's columns, the deck, the chute and its brackets, beam-break sensors, pill cup, weighing station and front panel | none. Every contact is a designed seat (post tops under brackets, the dovetail joint, the shell on its bosses). |
| Side brackets vs. the deck ring and columns | 2 mm or more |
| Watertight solid | yes |
| Overhang, floor down | 497 mm² (the V7 body had 68). The extra area is the anchors' 4.6 mm tie tunnels, which bridge. |
