# Printed pins for the beam-break sensors (7 Dec)

These pins hold the two Adafruit 2167 sensors on funnel v6's pads. Each pin replaces a wood dowel
(Ø2.3 × 13.5) and its push-on cap.

![Pins](beam_pins.png)

| File | What | Print |
| --- | --- | --- |
| `07_beam_pins_3sizes_x4_head_down.stl` | 12 pins: shank Ø2.15, 2.25 and 2.35, 4 of each | PLA or PETG, 0.12–0.16 mm layers, 100 % infill. Standing, head down, as saved. No supports. |

## How it fits

```
  head Ø5 × 1.5     sensor (8 thick, Ø2.4 hole)     funnel pad: socket Ø2.4 × 2.5
  ┌──┐┌────────────────────────────┐┌─────────
  │  ││==========================================  shank, 10.3 under the head
  └──┘└────────────────────────────┘└─────────
```

- **The shank** goes through the sensor's hole into the blind socket in the pad.
- **The head** clamps the sensor to the pad, as the cap did. The shank is 10.3 mm and the sensor
  plus socket is 10.55, so the head seats before the tip bottoms out.
- **Notches on the head:** 1, 2 or 3, for Ø2.15, 2.25 or 2.35.
- **Clearance:** the head is smaller than the cap it replaces (Ø5 × 1.5 against Ø6 × 4), so
  it fits wherever the cap did.

## Choosing the size

1. Try the 3-notch pin (Ø2.35) through a sensor's hole. It should slide through.
2. Push it into the pad's socket. It should need a firm push and then stay put.
3. If it won't go through the sensor, or won't go into the socket, try the 2-notch pin, then
   the 1-notch pin.

Small printed pins come out about 0.05–0.1 mm under size, so the 3-notch or 2-notch pin is the
likely fit.

## Fitting

1. Lens ring of the sensor into the pad's Ø8.6 pocket, leads up the slope (as with the dowels).
2. Push the pin through the sensor's hole into the socket until the head seats.
3. Emitter on the left pad, receiver on the right.

## Rebuild

```bash
python print/beam_pins_2026-12-07/make_set.py
```
