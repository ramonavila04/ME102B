# Laser-cut deck for the three back modules (7 Dec)

![Holes](deck_back3_laser.png)

```bash
python cad/variants/v2_v7_x2d/deck_back3_laser.py
```

A flat version of `parts/deck_x2d_back3` (the printed deck). The DXFs are in mm at 1:1, top view,
with the origin at the deck centre and +y toward the back. Cut either:
- `deck_back3_laser_tap.dxf`: the ear holes are Ø2.5, to tap M3. Use this one if you can tap
  (acrylic, or Delrin).
- `deck_back3_laser_clear.dxf`: every hole is Ø3.4. Ear screws then need a nut under the deck.

Stock: 5 mm, the printed deck's thickness. With 1/4" (6.35) stock the modules sit 1.35 mm
higher, which is fine. Use M3 × 12 for the ear screws if you use nuts.

## What every cut does

| Cut | How many, where | Size | What it does |
| --- | --- | --- | --- |
| Outer circle | Ø226 | | The deck outline. It sits on the shell's top ring. |
| Central opening | about 145 × 145, with three r 10 lobes at r 72 (back, back-left, back-right) | | Each module's duct drops its pill through its lobe into the chute below. The three front lobes are filled because there are no front modules. Do not make this opening smaller: the lobes line up with the duct exits. |
| **A** shell screws | 6, at r 100, every 60°: (±100, 0), (±50, ±86.6) | Ø3.4 | M3 screws from above, down into the heat-set inserts in the shell's top ring (Ø4.6 holes at the same 6 points). They hold the deck on the enclosure. The printed deck counterbores these Ø7.8 so the heads sit flush; on a cut plate the heads stand proud, which is fine because nothing sits over them. |
| **B** module ear screws | 2 per module, 6 in all: module 1 (±39, 82), module 2 (−90.5, 7.2) and (−51.5, 74.8), module 6 (51.5, 74.8) and (90.5, 7.2) | Ø2.5 tap M3 (or Ø3.4) | Each module's stand has two ears. One M3 × 10 goes down through each ear into this hole. These are the only screws that hold a module, and you drive them from above. On the printed deck they are Ø4 heat-set insert pockets. |
| **C** V7 stand holes | 2 per module, 6 in all: module 1 (−24, 72) and (22, 72), module 2 (−74.4, 15.2) and (−51.4, 55.1), module 6 (50.4, 56.8) and (73.4, 16.9) | Ø3.4 | **Optional.** These are the original V7 deck's insert holes. The stand also has inserts at these points, so an M3 × 10 from **below** adds a second hold. B alone is enough; you can leave C out of the cut. |

The front three positions get no holes. The printed deck still has their unused V7 holes (Ø4 at
(−22, −72), (24, −72), (−73.4, −16.9), (−50.4, −56.8), (51.4, −55.1), (74.4, −15.2)).
