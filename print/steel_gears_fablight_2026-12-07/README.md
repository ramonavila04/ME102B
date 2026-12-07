# Steel gears for the Jacobs FabLight: one cut, slip fit (7 Dec)

This is the set to cut. The 6 mm set in `../steel_gears_2026-12-07/` is too thick for the
FabLight.

The Jacobs FabCreator table lists cold-rolled steel (CRS) up to 0.188". A hole should be about
as wide as the plate is thick, and the motor bore is only Ø3. So these gears are 0.125" CRS.

They slip onto their shafts straight off the machine, with nothing to drill, tap or ream:

- **Drive:** both gears have a **D bore** and drive through their shaft's flat, so there's no
  set screw in the steel.
- **Location:** two printed parts hold the gears in place, and no bought shaft collar is needed.

![Sheet map](gear_map.png)

## Files

| File | What |
| --- | --- |
| `steel_gears_fablight.dxf` | **The cut file.** 18 gears, 184 × 88 mm, mm units, all on layer `CUT`, no text. |
| `steel_gears_fablight.svg` | The same sheet as SVG: mm, outlines only, 1 mm margin. |
| `printed/shaft_collar.stl` / `.step` | Collar behind the shaft gear, Ø18 × 9.8. 3 needed, one per module. |
| `printed/motor_spacer.stl` / `.step` | Spacer behind the motor gear, Ø8 × 3.8. 3 needed. |
| `step/{motor,shaft}_gear_fitNN.step` | The gears as 0.125" plates, for Onshape. |

## The 18 gears

Each row has 3 motor gears and 3 shaft gears. Only the bores change between rows; the teeth are
the module's (module 1.5, 14 teeth, 20°).

| Row (top to bottom) | Bore clearance | Motor gear D bore (shaft Ø3.00 / 2.50 flat) | Shaft gear D bore (1/4" D shaft: Ø6.35 / 5.92 flat) |
| --- | --- | --- | --- |
| 1 | +0.05 | Ø3.05 / 2.55 | Ø6.40 / 5.97 |
| 2 | +0.10 | Ø3.10 / 2.60 | Ø6.45 / 6.02 |
| 3 | +0.15 | Ø3.15 / 2.65 | Ø6.50 / 6.07 |

**Why three rows in one cut:**
- If the bores come out true, row 1 is a close slide and row 3 a free slide.
- If they come out up to 0.05 mm small on the diameter, rows 2–3 still slide.
- If they come out up to 0.05 mm large, row 1 still slides.

Use the tightest row that slides on by hand for all three modules.

**Teeth:** the mesh has 0.31 mm of backlash at the module's 21.15 mm centre distance. A cut off
by ±0.05 mm on every edge of both gears leaves 0.10–0.53 mm, which still runs. So the teeth
don't need rows.

**The shaft gear's flat:** the 5.92 across-flat is from McMaster's listing for 8632T139. The team
measured 5.9, which the +0.05 row still clears.

## Cutting on the FabLight

- **Material:** 0.125" cold-rolled steel, the FabCreator table's CRS 0.125" line.
- **Kerf compensation on:** at the value the Design Specialist uses for 0.125" CRS (the
  manual's default is 0.005"). The DXF is the finished size. FabCreator puts the kerf outside the
  tooth outline and inside the bores.
- **Tabs:**
  - Put them on tooth tips (0.85 mm wide), and file them flush after.
  - Never put one on a tooth flank or in a root; the nub would bind the mesh.
  - Never put one in a bore; the nub would stop the slip fit.
- **Bores:** the Ø3 motor bore is about 1 × the plate thickness, the smallest hole the laser rule
  of thumb allows.
  - If FabCreator offers a small-hole or reduced-speed setting, use it for the inner contours.
  - Put the lead-in toward the bore's centre, not on the flat.
- **Telling rows apart:** paint-mark each row (1 dot, 2 dots, 3 dots) before taking the gears
  off the sheet. The bores differ by only 0.05 mm.
- **Deburr:** knock the dross off the bottom edges, especially in the bores and tooth roots.

## Assembly (per module)

The shafts slope 40° down toward the gears, so the gears rest rearward on the printed parts.

1. **Shaft gear:**
   - Slide it onto the 1/4" D shaft, bore flat to shaft flat, until it sits on the rear
     bearing's inner race.
   - Slide the **shaft collar** on behind it, sleeve end first.
   - Push the collar forward and tighten its **M3 × 6 screw and M3 nut** onto the shaft's flat.
     It is the same screw and nut as the printed gear's hub, at the same place.
   - The collar clamps the gear to the race and holds the shaft axially, as the hub did.
2. **Motor gear:**
   - Slide the **motor spacer** onto the motor shaft until it rests on the mount wall.
   - Then slide on the motor gear, flat to flat.
   - The gear's front face ends flush with the shaft end, in the same plane as the shaft gear.
   - The rear bearing's flange, 1.6 mm in front, stops it coming off.
3. Turn the disc by hand. Both gears should run freely in mesh.

**Printing the collar and spacer:** PETG or PLA, 0.2 mm layers, 100 % infill.

- **Collar:** print it sleeve end down, so the nut slot opens at the top and the screw hole's
  teardrop points up.
- **Spacer:** either way up.

## Checks (`make_fablight.py`)

- **DXF:**
  - Read back; every outline and D bore is closed and has its drawn area.
  - Each bore's diameter and across-flat is within 0.001 mm of the table.
  - Gears are at least 8.0 mm apart.
- **SVG:** rendered with cairo; the steel area matches the drawing (0.000 %).
- **Mesh:** checked through a full tooth pitch at 21.15 mm, as drawn and with the cut ±0.05 mm per
  edge.
- **Axial stack:**
  - Spacer 3.825 = 1.0 gap + 6.0 − 3.175, so the motor gear's back face lines up with the shaft
    gear's.
  - The collar (Ø14 sleeve, Ø18 hub) and spacer (Ø8) clear each other and both gears' teeth
    across the 21.15 mm centre distance.
  - The spacer rests on the wall face either side of the Ø3.6 screw-head slot.

## Rebuild

```bash
python print/steel_gears_fablight_2026-12-07/make_fablight.py
```
