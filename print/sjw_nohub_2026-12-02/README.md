# St John's Wort capsule (21.75 × Ø7.75): no-hub disc (2 Dec)

**Two ways to build it, with the same disc and back plate:**
- **Vertical canister** (`vertical_canister/`: stub + canister, fits the V7 body).
  **Recommended.** 30 capsules: 12 / 12 trials; campaign 567 / 570 with no doubles and no jams.
- **Leaning hopper** (hopper + cover below). Campaign 599 / 600; it sticks out past the V7
  body.

This replaces `print/sjw_test_2026-12-01/`. Two things changed:
- **The disc has no hub.** The old disc's Ø40 × 6 mm hub with its 60° cone held a second
  capsule on top of a seated one, and the pair left together (doubles).
- **The back plate has the flat bearing shoulder for 6383K213**, like the 1 Dec Sambucol set.
  No washer and no spacers.

The hopper and cover are unchanged.

| File | Replaces on the module | On the bed |
| --- | --- | --- |
| `01_disc_sjw_NO_HUB_back_face_down.stl` | 02 disc | as saved (4 notches 8.55 × 4.21 at 90°; flat face, 8 mm shaft boss) |
| `02_backplate_sjw_6383K213_OPAQUE_front_face_down.stl` | 03 back plate | as saved; **opaque** filament |
| `03_hopper_sjw_flange_down.stl` | 04 stub + 05 canister | as saved |
| `04_cover_FLIP_outer_face_down.stl` | (none) | **turn over**: flat outer face on the bed |

PLA, 0.20 mm layers, 3 walls, 15 % infill, no supports. `step/` has the disc, back plate and
hopper as STEP files for Onshape.

**Print check** (watertight, overhang, walls):
- Disc: no overhang, walls ≥ 1.73 mm.
- Hopper: no overhang, walls ≥ 1.86 mm.
- Back plate: walls ≥ 1.24 mm; 183 mm² of overhang, which is the bearing shoulder and the
  nut-pocket bridges, the same as the Sambucol back plate that already printed.

## Assembly

Same as the Sambucol module (`print/overnight_2026-11-30/ASSEMBLY.md`, steps 1–9), with
these differences:
- The hopper goes on in place of the stub and canister, with 4 × M3 × 12 into the back plate's
  4 inserts, its relief groove over the exit hole (12 o'clock).
- **Check at step 4:** the disc face is **about 4.6 mm** above the back plate's face, and the
  disc turns freely.
- The shaft end must not stick out past the disc's centre boss.
- The cover sits in the hopper's mouth, solid half on the **high** side. Pour capsules into the
  open lower half.

The module leans outward (the hopper reaches past the V7 body), so bench-test it on the table.

## Firmware

```bash
PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SJW pio run -e motion
```

4 notches at 90°, 5 rpm, rock after **4** empty notches (changed 2 Dec: it breaks up capsules interlocked in the pool). Weigh one capsule: the threshold assumes
0.50 g.

## Simulated (leaning hopper, same seeds for both discs)

| Disc | 200-trial campaign (3–12 capsules) | 4 capsules (24 trials) | 12 capsules (24 trials) |
| --- | --- | --- | --- |
| 1 Dec disc (hub with cone) | **7 doubles** in the first 150 doses | 40 / 40 trials | 19 / 20 (1 double) |
| **this disc (no hub)** | **599 / 600**: no doubles, no jams, 1 miss (last capsules left) | 72 / 72 doses | 72 / 72 doses |

High friction (μ 0.5–0.8): 60 / 60 doses for both. Full results:
`results/overnight_2026-12-02.md`.
