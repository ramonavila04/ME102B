# V7 funnel with one beam break at the spout (explored 2 Dec)

One Adafruit 2167 pair across the mouth of the original V7 funnel's spout, where it feeds the
weighing tray. One sensor counts the pills from all six modules. This is what the prototype
firmware's common chute counter expects (`prototype/2026-12-01/firmware/Display_HUZZAH32/Beam.h`):
one disc move, then one beam passage.

![Mount](funnel_beam.png)

```bash
python cad/variants/v7_funnel_beam/build.py
```

The build starts from the "Funnel" part of `cad/onshape/V7_Pill_Dispenser_Heat_Inserts.step` and
writes `funnel_beam.step` and `.stl`. It also writes `pads_only.stl` and `holes_only.step`, so the
same pads can be added to the funnel in Onshape, plus stand-ins for the sensors, dowels and caps.

## Where and how

- **Spout, measured on the STEP:** an open U trough. The floor is flat across ±13 mm and falls
  about 19° toward the tip. The walls curve up to beads 10.2 mm above the floor and are 2.3–2.6 mm
  thick. Two rails run underneath.
- **Beam position:** across the spout, 3 mm above its floor, 22 mm behind the tip (y −97). This is
  the furthest forward spot with room for the sensors. Forward of y −104 the enclosure's window
  frame comes within 23 mm of the centre line. From y −102 back there are 37 mm or more.
- **Mount:** the same as the back-plate mount.
  - Each housing lies flat on a pad grown out of the spout wall, with its long side up the spout,
    so the hole end and the leads point toward the back.
  - The lens ring sits in a Ø8.6 × 1.3 pocket, and the LED looks through a Ø3.6 hole in the wall.
  - A wood dowel goes through the housing's Ø2.4 hole into a 2.5 mm socket in the pad. A push-on
    cap holds the housing.
- **Inside of the spout:** unchanged except for the two Ø3.6 beam holes. A profile of the inner
  wall, sampled to 0.005 mm, is cut out of the pads.
- **Clearances:**
  - Nothing overlaps any V7 part.
  - The nearest approach is sensor to enclosure, 2.1 mm.
  - The weighing tray is 12.6 mm or more away, so nothing touches what is weighed.
- **Printing:** the original funnel has about 17,400 mm² of overhang either way up, so it was
  printed with supports. The pads print the same way.

## Simulated drops (60 per pill, original V7 funnel, beam scored with the firmware's rules)

The firmware's rules: a passage is the beam blocked for 1–350 ms, then clear for at least 5 ms.

| Pill | Never reached the spout (held in the bowl) | Of those reaching it: counted, beam 3.0 / 3.5 mm | Missed |
| --- | --- | --- | --- |
| Nature Made Iron | 0 | 54 / 56 of 60 | 6 / 4 |
| Sambucol | 10 | 48 / 48 of 50 | 2 / 2 |
| St John's Wort | 24 | 31 / 31 of 36 | 3, plus 2 that sat in the beam longer than 350 ms |

- **The misses** are pills still falling in from the bowl when they pass the beam, 5–23 mm above
  the spout floor (the walls are 10 mm). Every pill sliding along the spout is counted.
- **Timing:** a pill reaches the beam 0.4–1.1 s after the pocket releases it. The firmware waits
  2 s (`NUDGE_WAIT_MS`), which covers this. Blocks last 3–110 ms for tablets and up to 313 ms
  for slow capsules, close to `MAX_BLOCK_US` (350 ms). Raise that to about 1 s for capsules.
- **The bowl holding pills is the bigger problem for a single counter.** Its floor falls about
  23° (the spout's about 19°), so a pill with friction above about 0.4 stops. The firmware sees no
  passage, moves the disc again, and gets two pills when the held one later slides. The firmware
  flags a late drop ("LATE OR EXTRA DROP"), but the pill is already in the tray.

Not built yet: a cover over the spout from the bowl's edge to the beam, so pills land in the spout
before they reach it.

**Superseded (5 Dec):** the redesign is the chute with a beam at its lip,
`cad/variants/v2_v7_module/chute_v5_beam/`. It holds no pills, and the beam is low over a 37° floor.
