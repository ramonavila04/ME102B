# Scale tray with a fence, for funnel v6 with no pill cup (7 Dec)

This replaces the V7 weighing station's tray, the part the pills land in and the user takes them
from. It is the V7 tray, taken from `cad/onshape/V7_Pill_Dispenser_Heat_Inserts.step`, with two
additions. Its mount, screw holes and outline are unchanged.

![Scale tray with fence](scale_tray_fence.png)

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `08_scale_tray_fence_floor_down.stl` | PLA | as saved: floor down, standing on the load-cell boss. **Supports from the build plate only**, under the flat underside 8 mm above the boss. Nothing inside the pocket needs support. | 1 |

- **Settings:** PLA, 0.20 mm layers, 3 walls, 15 % infill.
- **Size:** 111 × 58 × 37 mm, 26.5 cm³ (the V7 tray is 17.1 cm³).
- **STEP for Onshape:** `step/08_scale_tray_fence.step`, in the enclosure frame (where it sits
  in the dispenser).

## What is new

- **Fence:** the rim's own 2.8 mm wall, carried 12 mm higher (z −120 → −108) around the front
  and both sides, with 1 mm fillets on top. It stops at y −116, clear of the funnel and of the
  enclosure at the back.
- **Back ramp:** the back of the pocket, under the funnel lip, rises at 32° from the floor
  (y −125) to z −127 at the back wall (y −112), wall to wall. No pill can rest under the lip;
  pills slide forward, toward the user.

## Why

With no cup, the pills fall straight into the tray. In 4-pill doses, a pill that lands on an
earlier one skims across it at about 0.9 m/s and runs up the tray's front ramp. It then goes
over the rim, which is level with the top of the enclosure's front wall. The fence stops it, and
the pocket stays open from above.

`sim.v7_drop --dose 4`: four pills per dose, one after another, from random modules. A dose
passes when every pill comes to rest touching only the tray and the other pills.

| Pill | V7 tray, no cup | This tray | Funnel v6 with the old cup |
| --- | --- | --- | --- |
| St John's Wort | 33 / 40 (3 pills lost) | 38 / 40, no pill lost | 37 / 40 |
| Nature Made Iron | 38 / 40 (2 pills lost) | 40 / 40 | — |
| Sambucol | — | 10 / 10 so far (run in progress) | — |

- **The 2 St John's Wort failures:** a capsule comes to rest propped on another, with one end
  touching the funnel lip. No pill is lost, but part of that capsule's weight goes to the
  funnel. The old cup had the same failure (3 of 40).
- **Fit:**
  - Below the rim the tray is the V7 one, so it fits as before (0.9 mm from the enclosure at the
    rim, as the V7 tray).
  - Above the rim, nothing is within reach of the fence: the funnel is 34 mm away, and the front
    panel is not within 20 mm.

## Fitting

1. Undo the two M3 screws that hold the tray to the load cell. They come up from under the load
   cell, into M3 nuts in the hex pockets in the tray floor. Lift the V7 tray off.
2. Put the nuts in this tray's hex pockets, set it on the load cell and fit the same screws.
3. Tare the scale with the tray empty. This tray is heavier.
4. No pill cup.

## Rebuild

```bash
python cad/variants/v2_v7_module/funnel_v6_tray.py
```
