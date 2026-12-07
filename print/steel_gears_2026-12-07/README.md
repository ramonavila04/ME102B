# Steel gears: both module gears at three tolerances (7 Dec)

> **For the Jacobs FabLight, cut `../steel_gears_fablight_2026-12-07/` instead.** It is 0.125" steel with D bores on both gears and slip fits, and needs no drilling or tapping. This 6 mm set is past the FabLight's 0.188" limit; it is for a waterjet.

This set has 18 gears to cut from 6 mm steel:

- 9 motor gears, D bore for the gearmotor shaft;
- 9 shaft gears, round bore for the 1/4" drive shaft;
- 3 of each at each of three tolerances.

Each module needs one of each, and the dispenser has three modules. So any one tolerance is a
full set.

![Sheet map](gear_map.png)

## Files

All the DXFs are in **mm** (`$INSUNITS` = 4). Every entity is on layer `CUT`, and there is no
text.

| File | What |
| --- | --- |
| `dxf/steel_gears_all18.dxf` | All 18 gears, 184 × 88 mm, 32 mm apart (7.9 mm webs). One row per tolerance, as in the map. |
| `dxf/sheet_tight.dxf`, `sheet_nominal.dxf`, `sheet_loose.dxf` | One tolerance per file: 3 motor gears and 3 shaft gears. |
| `dxf/single/{motor,shaft}_gear_{tight,nominal,loose}.dxf` | One gear per file, centred on the origin. |
| `svg/steel_gears_all18.svg`, `svg/sheet_*.svg`, `svg/single/*.svg` | The same sheets and gears as SVG, for laser or waterjet software that takes SVG. |
| `step/{motor,shaft}_gear_{...}.step` | The same gears as 6 mm plates, for Onshape. |

**Geometry:**

- The tooth outline is one closed polyline. The tip and root arcs are true arcs (bulges), and
  the flanks are about 0.1 mm segments.
- The round bore is a `CIRCLE`.
- The D bore is one closed arc + flat.

**SVGs:**

- **Size:** `width`/`height` are in mm, and 1 unit = 1 mm. Each sheet has a 1 mm margin, so the
  all-18 sheet is 186.1 × 89.6 mm. If your software asks for a DPI on import, check that a gear
  comes in at Ø24.
- **Outlines only:** no fill, 0.1 mm black stroke, no text.
- **Arcs:** the tip and root arcs, and the D bore's arc, are true SVG arcs. The round bore is a
  `<circle>`.

## The three tolerances

Each tolerance moves every cut edge by the same amount: the teeth, the outside and the bore.

| | Edge | Outside Ø | Motor gear D bore (shaft Ø3.00 / 2.50 flat) | Shaft gear bore (shaft Ø6.35) | Teeth |
| --- | --- | --- | --- | --- | --- |
| **tight** | −0.05 (adds material) | 24.10 | Ø2.95 / 2.45 flat | Ø6.30 | 0.05 fatter on each flank |
| **nominal** | 0 (as designed) | 24.00 | Ø3.05 / 2.55 flat | Ø6.40 | module 1.5, 14 teeth, 20°, 0.10 backlash thinning |
| **loose** | +0.05 (removes material) | 23.90 | Ø3.15 / 2.65 flat | Ø6.50 | 0.05 thinner on each flank |

**Which one comes out right:**

- If the cut is true to the drawing, the nominal gears fit.
- If the cut comes out up to 0.05 mm oversize on each edge (bores too big, teeth too thin), the
  tight gears come out at the nominal size.
- If it comes out 0.05 mm undersize on each edge, the loose gears come out at the nominal size.
- A tight bore that is too small can be reamed or filed to fit. A loose bore can't be made
  smaller.

**Meshing:** any motor gear runs with any shaft gear at the module's 21.15 mm centre distance.
This was checked by turning each pair through a full tooth pitch.

| Motor gear × shaft gear | Backlash (on the pitch circle) | Tip to root |
| --- | --- | --- |
| tight × tight | 0.10 mm | 0.43 mm |
| nominal × nominal | 0.31 mm | 0.53 mm |
| loose × loose | 0.53 mm | 0.63 mm |
| mixed | between these | |

## Cutting

- **No offset in the DXF:** each outline is the finished part. Let the machine apply its normal
  kerf compensation, and don't add one on top. The three tolerances are already drawn in.
- **Telling them apart:** the bores differ by only 0.1 mm, so you can't sort them by eye
  afterwards.
  - Cut one `sheet_*.dxf` at a time and bag or paint-mark each batch before the next.
  - Or, with the all-18 file, mark each row before taking the parts off the slats.
- **Thickness:** 6 mm. 1/4" (6.35) stock also works; it only makes the gears 0.35 mm wider.
- **Small bore:** the Ø3 D bore is small for 6 mm steel on a waterjet, and it may come out
  tapered.
  - Check it on the motor shaft. File the flat if it's tight.
  - If the shop says the jet can't hold a hole that small, ask whether they can cut it at
    reduced speed or with taper compensation.
- **Shaft gear set screw:** the printed shaft gear had a hub with a captured nut, and a plate has
  none. Drill Ø2.5 and tap **M3** radially at mid-thickness, between two teeth, toward the
  centre. There is 5.4 mm of material from the tooth root to the bore.
- **Deburr** the tooth edges, especially the exit side.

## FabLight (Jacobs Hall) cross-check (7 Dec)

From the FabLight's software manual (FabCreator) and other FabLight 4500 shops' guides. The
Jacobs bCourses module has the shop's own approved-materials list.

**The tolerances suit the FabLight.**

- **Kerf:** FabCreator applies kerf compensation if you enter a value; the manual recommends
  0.005" (0.127 mm). Its island detection puts the kerf outside the outermost contour and
  inside the contours within it. These DXFs are drawn at the finished size, with the bores
  inside the tooth outline, so turn kerf compensation on and add no other offset.
- **Machine accuracy:** about ±0.002"/ft, under 0.01 mm across a 24 mm gear. The real size
  error is how well the kerf value matches the actual kerf at your thickness. The ±0.05 mm
  rows bracket that.
- **If kerf compensation is left off:** every edge is cut half a kerf too far in, about
  0.05 mm for a 0.1 mm kerf. The tight row then comes out closest to the design.

**The 6 mm thickness doesn't suit the FabLight:**

- FabLight 4500 sources give mild steel limits of 3/16" (4.8 mm), or 1/4" cold-rolled only.
- Berkeley's STAR team reports 1/8" stainless as the thickest they've cut on the Jacobs
  machine.
- A common laser rule is that holes should be at least about the material thickness (0.8–1.0 T
  for mild steel):

| Stock | D bore Ø3.05 | Round bore Ø6.40 | Tooth space at the root, 1.76 |
| --- | --- | --- | --- |
| 1/4" (6.35) | 0.48 T, too small | 1.0 T, borderline | 0.28 T |
| 3/16" (4.76) | 0.64 T, too small | 1.3 T | 0.37 T |
| 1/8" (3.18) | 0.96 T, OK | 2.0 T | 0.55 T |

The DXF and SVG are flat outlines, so they are the same at any thickness.

**On the FabLight:**

- Use the DXF; FabCreator imports DXF.
- Use cold-rolled steel.
- Put the FabCreator tabs on tooth tips (0.85 mm land) and file them flush. Never put a tab
  on a flank or in a root.

## Checks (run by `make_gears.py`)

- **Outline:**
  - At 0 offset, the outline matches the module's gear (`gear_plates.py`).
  - At ±0.05, it matches that gear offset with round corners, within 0.021 mm. The differences
    are only at the corners.
- **DXFs:**
  - Each file is read back, and every gear and bore is checked: closed, with the same area as
    drawn (so the arcs bulge the right way).
  - No two gears touch: the web between them is at least 7.9 mm.
- **SVGs:** each one is rendered with cairo, with outlines filled and bores cleared. The steel
  area matches the drawn shapes within 0.002 %. An arc drawn the wrong way shows up as about 0.5 %.
- **STEP files:** valid solids, with volumes within 0.1 % of the DXF shapes.
- **Mesh:** all 9 motor × shaft pairs, as in the table above.

## Rebuild

```bash
python print/steel_gears_2026-12-07/make_gears.py
```
