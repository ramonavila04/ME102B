# Overnight print set, 30 Nov: everything that can print before the morning test

All parts fit the X2D (256 × 256 × 260) and print without supports, except the lower-body
halves in folder 3 (same supports as the original V7 lower body). PLA, 0.4 nozzle, 0.20 mm
layers, 3 walls, 15 % infill, unless noted. Gears: 100 % infill, 0.12–0.16 mm layers.

| Plate | Folder | What | Qty | Solid plastic |
| --- | --- | --- | --- | --- |
| A, first | `1_module1_reprint` | Module 1 parts that changed since the 29 Nov set: **disc for the BOM D-shaft** (bore 6.55 / 6.12 across the flat), back plate for the BOM flanged bearings, motor gear (+0.35), spacers (+0.30), motor mount and strap for **M3 × 8**, **canister with crush ribs** (presses onto the stub, no glue) | 1 each | 68 cm³ |
| B | `2_modules2-6_x5` | Pill-independent parts for modules 2–6: stand, shaft gear, motor gear, motor mount, strap, spacers. Set the copy count to 5 in the slicer | 5 each | 179 cm³ |
| C, long, optional | `3_housing_optional` | X2D housing: new deck (modules screw down from above), lower body rear + front lobe | 1 each | 347 cm³ |

With plate A and the parts already printed (stub 04, canister 05, stand 06, chute set 08),
module 1 is complete for the morning bench test. The pill-specific parts of modules 2–6
(disc, back plate, stub, canister) wait until module 1 has been bench-tested.

Morning order: assemble module 1 with **`ASSEMBLY.md`** in this folder (it replaces the steps in
`print/overnight_2026-11-29/README.md` and `print/reprint_2026-11-30/README.md`), bench-test it with 2–3 tablets loaded, then a full
canister.
