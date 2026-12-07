# Motor shaft fit set, PETG (7 Dec)

Two quick prints for the gearmotor's Ø3 D-shaft (2.5 across the flat):

1. A bore coupon, to choose the motor gear's bore.
2. Retaining rings, to hold the gear along the shaft.

![Fit set](fit_set.png)

| File | What | Print |
| --- | --- | --- |
| `07_shaft_bore_coupon_PETG_018_to_042.stl` | 94 × 12 × 6 bar with 9 D-holes, +0.18 to +0.42 in 0.03 steps | PETG, **same settings as the gear**: 100 % infill, 0.12–0.16 mm layers, flat as saved |
| `07_shaft_rings_PETG_6x4.stl` | 24 rings, Ø6: 6 kinds × 4 | PETG, 0.12–0.16 mm layers, 100 % infill, flat as saved; a brim keeps them down |

## 1. Bore coupon

- **Holes:** each hole is cut exactly like the motor gear's bore, with the same 0.5 mm lead-in at
  both ends.
- **Thickness:** 6 mm, the gear's width.
- **Clearance:** added to both the diameter and the across-flat size. Hole "30" is Ø3.30 and
  2.80 across the flat. All the flats face the back edge.
- **Labels:** each hole's clearance in hundredths is on the front face, under it.

**Test:** push the motor shaft into each hole by hand. Pick the tightest hole that goes all the way
on by hand with no rotational play. Tell me its number and I'll make the motor gear with that bore
(it is `MOTOR_BORE_CLEAR` in `cad/variants/v2_v7_module/build.py`).

The gear is a bigger solid part, so its hole may close up slightly more than the coupon's. If the
gear comes out tight, go one hole looser.

## 2. Retaining rings

D-bore rings that push onto the motor shaft next to the gear.

- **Bores:** +0.15, +0.20 and +0.25. They are tighter than the gear on purpose, so they grip.
- **Notches on the rim:** 1, 2 or 3, for +0.15, +0.20 or +0.25.

| Ring | Where it goes |
| --- | --- |
| **1.2 thick** | On the shaft **in front of** the gear (the side away from the motor). It needs 1.2 mm of bare shaft. On the current mount, with the gear 1 mm off the mount face, 1.5 mm of shaft sticks out, so it fits. |
| **0.8 thick** | On the shaft **between** the gear and the mount (the 1.0 mm gap). Push it on before the gear. It stops the gear sliding back against the mount face. |

**Test:** push each size onto the shaft. Keep the tightest one that goes on without splitting and
does not slide when you push the gear by hand.

**New M1.6 mount** (`print/motor_mount_m16_2026-12-07`): the motor sits 1.5 mm further back, so
the shaft ends flush with the gear's front face. Only the 0.8 ring fits, behind the gear. If the
1.2 ring in front works well, the gear can get a recess in its front face for it.

## Rebuild

```bash
python print/motor_shaft_fit_petg_2026-12-07/make_set.py
```
