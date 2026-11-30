# St John's Wort capsule test: leaning-hopper kit (4 prints)

The vertical canister does not work for these capsules (about half the simulated trials fail
with 12 loaded: `results/sjw_capsule.md`). This kit is the one that does: the leaning V2
hopper with the capsule disc. Simulated with the same disc and back plate: **40 / 40** trials
with 4 capsules loaded, **19 / 20** with 12 (1 double).

It is a **kit swap on the Sambucol module**: the motor, gears, bearings, shaft, spacers, stand
and beam break all stay. Only the four pill-specific parts change.

## Print (PLA, 0.20 mm layers, 3 walls, 15 % infill, no supports)

| File | Replaces on the module | On the bed |
| --- | --- | --- |
| `01_disc_sjw_back_face_down.stl` | 02 disc | as saved (4 notches, 90°, hub with a cone) |
| `02_backplate_sjw_front_face_down.stl` | 03 back plate | as saved; **opaque colour** (the beam looks through the duct) |
| `03_hopper_sjw_flange_down.stl` | 04 stub + 05 canister | as saved |
| `04_cover_FLIP_outer_face_down.stl` | (none) | **turn over**: flat outer face on the bed |

About 100 cm³ in total. All four pass the print check (no overhang, walls ≥ 1.3 mm).

## Swap

1. Take the canister off, unscrew the stub (4 × M3 × 12) and take the back plate out of the
   stand (4 screws).
2. On the new back plate: inserts (4 stub bosses, 2 motor posts), both bearings, then the
   **capsule disc** on the shaft, spacers, shaft gear, motor mount, as in steps 1–8 of
   `print/overnight_2026-11-30/ASSEMBLY.md`. Move the shaft from the Sambucol disc (re-cut
   one if it was pressed in hard).
3. **Hopper** onto the front of the back plate with the same 4 × M3 × 12; its relief groove
   over the exit hole (12 o'clock).
4. Back plate into the stand (4 screws).
5. **Cover** into the hopper's mouth, the solid half on the **high** side, its lip inside the
   bore. Its weight holds it on the rim (no glue); a strip of tape keeps it from turning.
   Pour capsules into the open lower half.

The module leans outward (the hopper sticks out past the V7 body), so bench-test it on the
table rather than in the housing.

## Firmware

```bash
PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SJW pio run -e motion
```

4 notches at 90°, 5 rpm (slow on purpose: a capsule lying ready is over a passing notch only
briefly), rock after 8 empty notches. The scale threshold assumes a 0.50 g capsule (80 % =
0.40 g): **weigh one** and adjust. With the partner's Arduino sketch: 4 pockets, slow speed.

## Test

1. Turn the disc by hand: the hub cone clears the cover, no rubbing.
2. 3–4 capsules loaded, single dispenses several times.
3. Then 10–12 capsules. Watch for two capsules leaving together (one riding on another) and
   for a capsule standing on end against the wall: those are the failure modes the simulation
   shows.
