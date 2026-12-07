# Gear plates for the waterjet or FabLight (6 Dec)

![Profiles](gear_plates.png)

These are flat 6 mm versions of the two module gears. The teeth match the printed gears:
- module 1.5, 14 teeth, 20° pressure angle;
- 0.10 mm backlash thinning;
- Ø24.0 outside, 21 mm pitch circle, 1:1.

The DXFs are in **mm** (`$INSUNITS` = 4). Each is one closed tooth outline plus the bore, made of
short line segments (about 0.1 mm long on the flanks).

| File | Bore | Shaft |
| --- | --- | --- |
| `motor_gear_plate.dxf` | D: Ø3.05, 2.55 across the flat | gearmotor Ø3 × 2.5 D-shaft |
| `shaft_gear_plate.dxf` | Ø6.40 | 1/4" (6.35) drive shaft |
| `shaft_gear_plate_pilot.dxf` | Ø5.0 pilot | drill / ream to 1/4" after cutting |

The bores are metal fits (+0.05 mm). They are not the printed +0.35 / +0.20 allowances, which
made up for PETG shrinking its holes.

## Cutting notes

- **Thickness:** the gears are 6 mm wide. The two gears mesh over their full 6 mm. Stock up to
  6.35 mm (1/4") also works: it only makes the gears 0.35 mm wider.
- **Small bores:**
  - A waterjet cuts a slightly tapered, oversize hole this small. For the shaft gear, cut the
    pilot version and drill / ream to 1/4".
  - For the motor gear, cut the D bore as drawn. Check it on the motor shaft, and file the flat
    if it's tight.
  - A laser holds small holes better.
- **Shaft gear set screw:** the printed shaft gear had a hub with a captured nut. A plate has no
  hub, so drill and tap **M3** radially at mid-thickness (Ø2.5 drill). Go in between two teeth,
  toward the centre. There is 5.4 mm of material from the tooth root to the bore. The screw
  then bears on the shaft wherever the gear sits.
- **Deburr** the tooth edges, especially the exit side on the waterjet.

Rebuild: `python cad/variants/v2_v7_module/gear_plates.py`

**Steel set at three tolerances (7 Dec):** `print/steel_gears_2026-12-07/` has 9 motor gears and
9 shaft gears, as DXFs for the waterjet. They are cut at three edge offsets (−0.05 / 0 / +0.05),
3 of each.
