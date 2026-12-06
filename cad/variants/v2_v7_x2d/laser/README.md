# Acrylic decks for three modules (7 Dec)

![Holes](deck_back3_acrylic.png)

```bash
python cad/variants/v2_v7_x2d/deck_back3_acrylic.py
```

A laser-cut, 5 mm acrylic version of `parts/deck_x2d_back3`. It has the same outline and screw
positions, but the opening is redrawn for acrylic.

| File | What |
| --- | --- |
| `deck_back3_acrylic.dxf` | Cut file in mm at 1:1, top view, origin at the deck centre, +y toward the back. The opening is one closed polyline; every hole is a circle. |
| `deck_back3_acrylic.step` | The same plate, 5 mm thick, for Onshape. |
| `deck_120_acrylic.dxf` / `.step` / `.png` | The same plate with the three modules **120° apart**: module 1 at the back (90°), modules 3 and 5 at the front corners (210°, 330°). Build it with `DECK_KEEP=0,2,4`. |
| `insert_test_coupon.dxf` | A 40 × 12 strip with the insert hole drawn at Ø3.7, 3.8, 3.9, 4.0 and 4.1. The notch count under each hole is 1–5, smallest first. |

## Opening in Illustrator

- **Use the `.svg` files.** They open at true size, as 0.01 mm red hairlines with no fill. Make
  them again with `python laser/dxf_to_svg.py`.
- **Illustrator reads these DXFs as inches,** which makes them 25.4 times too big. If you open a
  DXF anyway, select everything and scale it by 3.937 %.
- **Check:** the deck's outer circle measures 226 mm, and the coupon measures 40 × 12 mm.

## The opening

- It is a Ø120 circle (the V7 opening's core), with a r 10 lobe and a straight 20 mm neck at
  each of the three module positions. Each module's duct drops its pill through its lobe.
- Where there is no module, the edge is just the circle, with no notches.
- Every corner is rounded. The smallest radius anywhere on the opening is 5 mm, so there are no
  sharp notches for a crack to start from.
- The lobes are unchanged. The rounded necks take out 75 mm² more than the V7 opening did.
- Every hole is 10.3 mm or more from the opening and 11.3 mm or more from the rim.

## Holes

| Hole | Where | Drawn | What it does |
| --- | --- | --- | --- |
| **A** | 6, at r 100, every 60° | Ø3.4 | M3 screws from above into the shell top ring's inserts. They hold the deck on the enclosure. |
| **B** | 2 per module: (±39, 82), (−90.5, 7.2), (−51.5, 74.8), (51.5, 74.8), (90.5, 7.2) | Ø3.9 | A heat-set insert, pressed in from the top. Each module stand ear takes one M3 × 10 into it from above. |
| **C** | 2 per module: (−24, 72), (22, 72), (−74.4, 15.2), (−51.4, 55.1), (50.4, 56.8), (73.4, 16.9) | Ø3.4 | Optional. An M3 from below into the stand's own inserts. B alone holds the module. |

## Heat-set inserts in acrylic

- **Size:** Ø4.0 is the insert's hole. The laser kerf (about 0.1–0.15 mm on acrylic) opens a
  drawn hole by that much, so B is drawn at Ø3.9.
  - Cut the coupon from the same sheet first.
  - Use the size where the insert goes in with light pressure and does not crack or spin.
  - Change `INSERT_D` and rebuild.
- **Length:** use **M3 × 4** inserts here (as the printed deck), not M3 × 6.
  - The shell's top ring is directly under all six B holes.
  - A 6 mm insert in 5 mm acrylic sticks out 1 mm below and the deck would rock on the ring.
  - If you only have M3 × 6 inserts, cut the deck from 6 mm acrylic. The insert is then flush
    on both faces, and the A screws need to be 1 mm longer.
- **Pressing:** set the iron low (about 180–200 °C) and push slowly. Acrylic softens over a
  narrow range and cracks if forced cold.

## 120° version (`deck_120_acrylic`)

- **Positions:** 90°, 210° and 330°. These are three of the V7's six module positions, so the
  ducts, chute and shell are unchanged. The full six-module assembly has modules in these spots
  and no clashes.
- **Holes:** the same rules as above. B is Ø3.9 for an insert; the shell ring is under these B
  holes too, so use M3 × 4 inserts.
- **Holes by module:**
  - module 1: B (±39, 82), C (−24, 72) and (22, 72);
  - module 3: B (−90.5, −7.2) and (−51.5, −74.8), C (−73.4, −16.9) and (−50.4, −56.8);
  - module 5: B (51.5, −74.8) and (90.5, −7.2), C (51.4, −55.1) and (74.4, −15.2).
- **Front access:** the two front modules sit closer to the screen panel. Their ear screws are
  still driven straight down from above.
