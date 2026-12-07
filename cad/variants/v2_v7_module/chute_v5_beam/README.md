# Chute v5: the V7 funnel replacement with one beam break (5 Dec)

> **7 Dec: superseded by funnel v6** (`../funnel_v6/README.md`): a round funnel with a tube spout,
> the same beam break and lip, on a cradle across the same posts.

The 2 Dec jam-free chute (v4: 37° floor, three brackets on the V7 funnel posts, tall pill cup)
plus one Adafruit 2167 pair across it, 24 mm up the slope from the lip. One sensor counts the
pills from all six modules, as the prototype firmware's common chute counter expects.

![Mount](beam_mount.png)

```bash
CHUTE_BEAM=1 python cad/variants/v2_v7_module/chute.py
```

## Why not the original V7 funnel

Measured on the funnel spout (`cad/variants/v7_funnel_beam`), the original funnel has two problems:
- **It holds pills.** Its bowl falls about 23°, so pills with friction above about 0.4 stop on it.
  24 of 60 St John's Wort and 10 of 60 Sambucol never reached the spout. With one counter, a
  held pill means no passage is seen, the disc moves again, and two pills drop.
- **The spout beam misses pills** still falling in from the bowl.

The chute's 37° floor holds nothing (200 / 200 for iron and St John's Wort on 2 Dec).

## The beam mount

- **Beam:** across the chute, 3.0 mm above the floor (`BEAM_H`), below the thinnest pill sliding
  flat (Sambucol, 4.2 mm).
- **Sensors:** each housing lies on a pad outside a side wall. The lens ring sits in a Ø8.6 × 1.3
  pocket, and the LED looks through a Ø3.6 hole.
  - It is held by a wood dowel (Ø2.3 × 13.5) in a 2.5 mm socket and a push-on cap. Use the same
    caps as the back-plate mount: `07_dowel_cap_x4_closed_end_down.stl`.
  - The leads point up the slope.
- **Roof (hood):**
  - Iron tablets reach the beam skipping (2 of 3 off the floor), so a roof over the chute keeps
    them low.
  - The roof is 12.5 mm over the floor with a 45° lead-in. The front panel leaves no room for it
    directly over the beam, so the roof covers the run just up the slope from it.
  - **12.5 mm is deliberate.** A 9.5 mm roof (2 Dec idea) wedged Sambucol tablets tilted on edge
    (diagonal 10.85 mm): 21 of 60 stuck in simulation. 12.5 clears every pill's diagonal, and
    none stuck.
- **Clearances:**
  - No overlap with any V7 part.
  - Sensors are 1.25 mm or more from the enclosure.
  - The chute is 1.07 mm from the front panel. A 10 mm wide trim on the outside of the roof's
    ramp clears a front-panel part.
  - The weighing station is 9.6 mm away.
- **Printing:** floor down. The overhang is 229 mm², all of it the roof bridging between the walls
  (≤ 32 mm). There are no supports.

## Simulated drops (60 per pill, sim.v7_drop with this chute, beam scored with the firmware's rules)

| Pill | Counted, firmware as is | Counted with a 150 ms hold-off and 1 s max block | Not counted, why |
| --- | --- | --- | --- |
| Nature Made Iron | 55 / 60 | 55 / 60 | 5 skipped over the beam |
| Sambucol | 59 / 60 | 59 / 60 | 1 bounced over the beam and out of the cup |
| St John's Wort | 56 / 60 | 59 / 60 | firmware as is: 2 counted twice (a tumbling capsule blocks twice), 1 glitch; 1 capsule caught on top of the roof |

- **Timing:** a pill reaches the beam 0.32–0.61 s after the pocket releases it. The firmware waits
  2 s (`NUDGE_WAIT_MS`).
- **Block lengths:** 3–35 ms for tablets, up to 118 ms for capsules.
- **Firmware changes I recommend** (`prototype/2026-12-01/firmware/Display_HUZZAH32/Beam.h`):
  1. Ignore new blocks for 150 ms after a passage: one move drops one pill.
  2. Raise `MAX_BLOCK_US` to 1 s.
- **Remaining misses.** About 1 tablet in 12 can still skip over a beam this low; no low,
  horizontal beam can see a pill passing above it. The scale weighs the cup after every dose,
  so check the count against the weight. A miss then shows up as a pill too many by weight
  instead of an extra drop the firmware cannot see.

## Fix, 7 Dec: the left side rib

- **The bug:** the left side rib was built 14 mm too far down the slope. Its countersunk screw
  hole came out through the bare wall 7 mm above the rib, so a bracket or yoke on that side
  pulled on the thin wall across an 8 mm air gap instead of clamping the rib. The right rib and
  the front rib were correct.
- **The cause:** the rib's sketch plane flips direction on the left side.
- **Now:** both side ribs are centred on their screws (checked: rib material on both sides of each hole). No
  overlap with the yoke, the brackets, the deck, the shell, the V7 lower body or the electronics
  floor.
- **Reprint the chute:** `08_chute_v5_beam_floor_down.stl`. Nothing else changes. Do not add a
  spacer to an old print; reprint it.

## Mounting the sensors

![Pad](beam_pad.png)

1. Push the sensor's lens ring into the Ø8.6 pocket in the pad, with its leads pointing up the
   slope. The emitter goes on the left pad, the receiver on the right.
2. Push a Ø2.3 wood dowel, 13.5 mm long, through the sensor's mounting hole into the 2.5 mm
   socket in the pad.
3. Press a cap (`07_dowel_cap_x4_closed_end_down.stl`) onto the dowel.
4. The ring in its pocket stops the sensor turning. The two lenses face each other 3 mm above
   the floor.

## Brackets: use the yoke (6 Dec)

![Yoke](yoke.png)

- **Why:** the separate left and right brackets each held the chute with one screw per joint,
  and both side screws sit on one line. Every joint could pivot, so the chute rocked and swung
  sideways (the printed one leaned right).
- **The yoke** (`chute_yoke.py`) replaces both side brackets with **one flat part** across both
  side posts:
  - a cross bar screwed to both post tops (M3 from above into each post insert, as before);
  - a saddle the chute floor rests on;
  - two cheeks clamping the chute's side ribs, each with the existing countersunk M3 from inside
    the trough into an M3 × 6 heat-set insert in the cheek. There is 0.2 mm clearance per side,
    so the chute drops in from above.
  - The chute and the front bracket are unchanged.
- **Versions:** `yoke_post72` fits the V7 lower body's posts (x ±72). `yoke_post96` fits the
  electronics floor (`cad/variants/v7_floor_elec`, posts at x ±96).
- **Checks:** no overlap with the chute, deck (3.0 mm), shell, lower body, the six V2 modules
  (7.5 mm) or the original V7 modules (6.4 mm).
- **Printing:** print it lying on its +y face (the face toward the back of the dispenser). There
  is no overhang, and the saddle's 37° slope faces up.
- `bracket_left` and `bracket_right` are kept only for reference.
