# Motor mount with M1.6 face screws (7 Dec)

The motor is now screwed to the mount, so it cannot slide back along the mount. Two M1.6 screws go
from the gear side through the mount's front wall into the two tapped holes in the gearbox face
(Pololu drawing: `docs/pololu_micro_metal_gearmotor_dimensions_2024-04-03.pdf`).

![Mount](motor_mount_m16.png)

| File | Material | On the bed | Qty |
| --- | --- | --- | --- |
| `07_motor_mount_M16_front_wall_down.stl` | PLA | as saved (front wall down); no supports | 1 per module |

PLA: 0.20 mm layers, 3 walls, 15 % infill. It replaces `07_motor_mount_FLIP_front_wall_down.stl`
in the St John's Wort and iron module sets. The strap, gears and everything else are unchanged.

## What changed

- **Front wall:** 1.5 → 3.0 mm. The motor sits 1.5 mm further back, so its shaft now ends flush
  with the motor gear's front face. The gear still has its full 6 mm on the shaft.
- **Screw holes:** 2 × Ø1.9 at ±4.5 mm from the shaft, along the gearbox's 12 mm side.
- **Head pocket:** one Ø3.6 slot, 1.6 deep, on the gear side over both screws. A pan or cheese head
  (up to Ø3.2 × 1.3) sits 0.3 below the face; the motor gear runs 1.0 mm in front of it.
- **Boss hole:** Ø6.4 → Ø4.8 for the gearbox's Ø4 boss, so each screw hole keeps 1.15 mm of wall.
- **Checked:**
  - No overlap with any part or screw in the module (`verify_module.py sjw_nh`).
  - The real 1000:1 motor (36 mm long, the model had 32.5) clears the deck, stand and every
    other part.
  - Overhang 21 mm²: the roof of the head pocket, bridging 3.6 mm.

## Hardware

- 2 × M1.6 × 3, pan or cheese head (head up to Ø3.2 × 1.3).
- The wall under the head is 1.4 mm, so an M1.6 × 3 goes 1.6 mm into the gearbox. The drawing
  does not give the depth of those holes. Before assembly, thread one into the bare motor by
  hand: it should seat on its head, and the output shaft should still turn freely.

## Assembly order

1. Lay the motor in the mount, gearbox face against the front wall.
2. Fit the 2 × M1.6 × 3 from the gear side, heads in the slot.
3. Fit the strap.
4. **Then** push the motor gear onto the shaft, front face flush with the shaft end. The gear
   covers the screw heads, so it goes on last.
5. Screw the mount to the posts (2 × M3 × 12).

## STEP files (`step/`)

| File | What |
| --- | --- |
| `07_motor_mount_M16.step` | the new mount (front wall at z 0, body toward −z) |
| `gearmotor_pololu_1000to1_from_drawing.step` | the motor, from the drawing: gearbox face at z 0, shaft along +z, connector side +y, with the two M1.6 tapped holes |
| `gearmotor_in_mount.step` | motor, mount, strap, motor gear and the M1.6 screws, as placed in the module |
