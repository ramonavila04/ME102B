#!/usr/bin/env python3
"""Steel gears for the Jacobs FabLight, one cut, slip fit on both shafts (7 Dec).

    python print/steel_gears_fablight_2026-12-07/make_fablight.py

Why a new set: the Jacobs FabCreator table goes up to 0.188" cold-rolled steel (6 mm is out), and a
hole should be about as wide as the plate is thick, so the Ø3 motor bore wants 0.125" stock. The
gears must slip onto their shafts straight off the machine, with no drilling, tapping or reaming,
and there may be no shaft collars.

- Stock: 0.125" (3.175 mm) cold-rolled steel (CRS), 18 gears in one DXF / one SVG.
- Teeth: the module's gear as designed (module 1.5, 14 teeth, 20°, 0.10 backlash thinning).
- Bores: a D on both gears, so each drives through its shaft's flat with no set screw:
    motor gear  Pololu Ø3.00, 2.50 across the flat
    shaft gear  McMaster 8632T139 1/4" D-profile: Ø6.35, 5.92 across the flat
  at three slip-fit clearances (on the diameter and across the flat): +0.05, +0.10, +0.15.
  Rows: 3 motor + 3 shaft gears at each clearance.
- Printed parts (printed/), because the steel gears are 3.175 thick, not 6:
    shaft_collar: behind the shaft gear, clamps it to the rear bearing's inner race and holds the
      shaft axially (as the printed gear's hub did): M3 screw on the shaft's flat, captured M3 nut.
    motor_spacer: on the motor shaft between the mount wall and the motor gear, so the two gears
      line up. The shafts slope 40° down toward the gears, so the slip-fit motor gear rests on it;
      the rear bearing's flange is 1.6 mm in front of it.
"""
from __future__ import annotations

import importlib.util
import math
from pathlib import Path

import ezdxf
from shapely.geometry import Point, Polygon

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
_s = importlib.util.spec_from_file_location("mg", ROOT / "print" / "steel_gears_2026-12-07" / "make_gears.py")
mg = importlib.util.module_from_spec(_s)
_s.loader.exec_module(mg)
m, b = mg.m, mg.b

THICK = 0.125 * 25.4                          # 3.175: 0.125" CRS, the FabCreator table's 8 Ga line
FITS = [0.05, 0.10, 0.15]                     # bore clearance, on the diameter and across the flat
PER_FIT = 3
PITCH = 32.0
SHAFTS = {"motor": (b.SHAFT_D, b.SHAFT_FLAT),         # 3.00, 2.50
          "shaft": (b.DRIVE_D, b.DRIVE_FLAT)}         # 6.35, 5.92

# printed parts, in the module's gear frame: z = 0 at the shaft gear's front face (on the rear
# bearing's inner race), −z toward the motor
COLLAR_SLEEVE_R = 7.0                         # front sleeve, where the 6 mm gear's back half was
COLLAR_HUB_R, COLLAR_HUB_L = m.HUB_R, m.HUB_L    # 9.0 × 7.0: the printed gear's hub, unchanged
SPACER_R = 4.0                                # rests on the mount wall's face either side of its Ø3.6 screw-head slot
SPACER_BORE = b.SHAFT_D + 0.5                 # free on the motor shaft (printed)
SPACER_LEN = m.MOTOR_GAP + m.GEAR_W - THICK   # 3.825: mount wall face to the steel gear's back face
OUT = HERE


def bore(kind, c):
    d, flat = SHAFTS[kind]
    r = (d + c) / 2
    return ("d", r, flat + c - r)


def gear_rows():
    """[(kind, clearance, cx, cy)]: one row per clearance, top to bottom; motor gears then shaft gears."""
    return [(kind, c, col * PITCH, -row * PITCH) for row, c in enumerate(FITS)
            for col, kind in enumerate(["motor"] * PER_FIT + ["shaft"] * PER_FIT)]


def write_dxf(path, cells):
    doc = mg.new_doc()
    msp = doc.modelspace()
    cut = {"layer": "CUT"}
    for kind, c, cx, cy in cells:
        msp.add_lwpolyline([(x + cx, y + cy, bu) for x, y, bu in mg.tooth_vertices(0.0)], format="xyb", close=True, dxfattribs=cut)
        msp.add_lwpolyline([(x + cx, y + cy, bu) for x, y, bu in mg.d_vertices(bore(kind, c))], format="xyb", close=True, dxfattribs=cut)
    doc.saveas(path)


def check_dxf(path, cells):
    """Read back: each gear's outline and D bore closed, with the drawn area; webs between gears."""
    from ezdxf import path as dpath
    msp = ezdxf.readfile(path).modelspace()

    def ring(e):
        pts = [(q.x, q.y) for q in dpath.make_path(e).flattening(0.0005)]
        return pts[:-1] if math.dist(pts[0], pts[-1]) < 1e-9 else pts

    shapes = [Polygon(ring(e)) for e in msp.query("LWPOLYLINE")]
    assert all(e.closed for e in msp.query("LWPOLYLINE")) and all(p.is_valid for p in shapes)
    outer = [p for p in shapes if p.area > 200]
    inner = [p for p in shapes if p.area <= 200]
    assert len(outer) == len(cells) == len(inner)
    t_area = mg.teeth(0.0).area
    for kind, c, cx, cy in cells:
        o = [p for p in outer if p.centroid.distance(Point(cx, cy)) < 0.5]
        h = [p for p in inner if p.distance(Point(cx, cy)) < 4.0 and p.contains(Point(cx - 1.0, cy))]
        assert len(o) == 1 and abs(o[0].area / t_area - 1) < 1e-4
        bd = bore(kind, c)
        assert len(h) == 1 and abs(h[0].area / mg.bore_area(bd) - 1) < 1e-3, (kind, c)
        # the bore as cut: diameter and across the flat
        bb = h[0].bounds
        assert abs((bb[2] - bb[0]) - (SHAFTS[kind][1] + c)) < 1e-3 and abs((bb[3] - bb[1]) - (SHAFTS[kind][0] + c)) < 1e-3
    return min(outer[i].distance(outer[j]) for i in range(len(outer)) for j in range(i + 1, len(outer)))


def write_svg(path, cells):
    boxes = [mg.teeth(0.0).bounds] * len(cells)
    x0 = min(bb[0] + cx for bb, (_, _, cx, _) in zip(boxes, cells)) - mg.SVG_MARGIN
    x1 = max(bb[2] + cx for bb, (_, _, cx, _) in zip(boxes, cells)) + mg.SVG_MARGIN
    y0 = min(bb[1] + cy for bb, (_, _, _, cy) in zip(boxes, cells)) - mg.SVG_MARGIN
    y1 = max(bb[3] + cy for bb, (_, _, _, cy) in zip(boxes, cells)) + mg.SVG_MARGIN
    W, H = x1 - x0, y1 - y0
    outl, bores = [], []
    for kind, c, cx, cy in cells:
        X, Y = (lambda x, cx=cx: x + cx - x0), (lambda y, cy=cy: y1 - (y + cy))
        outl.append(f'<path d="{mg.svg_d(mg.tooth_vertices(0.0), X, Y)}"/>')
        bores.append(f'<path d="{mg.svg_d(mg.d_vertices(bore(kind, c)), X, Y)}"/>')
    style = f'fill="none" stroke="#000000" stroke-width="{mg.SVG_STROKE}"'
    Path(path).write_text(
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.3f}mm" height="{H:.3f}mm" viewBox="0 0 {W:.3f} {H:.3f}">\n'
        f'<g id="outlines" {style}>\n' + "\n".join(outl) + "\n</g>\n"
        f'<g id="bores" {style}>\n' + "\n".join(bores) + "\n</g>\n</svg>\n")
    return W, H


def check_svg(path, cells, px_mm=30):
    """Render with cairo (outlines black, bores white) and compare the steel area with the drawing."""
    import io

    import cairosvg
    import numpy as np
    from PIL import Image
    style = f'fill="none" stroke="#000000" stroke-width="{mg.SVG_STROKE}"'
    t = Path(path).read_text()
    assert t.count(style) == 2
    t = t.replace(f'<g id="outlines" {style}>', '<g id="outlines" fill="#000000" stroke="none">')
    t = t.replace(f'<g id="bores" {style}>', '<g id="bores" fill="#ffffff" stroke="none">')
    W = float(t.split('viewBox="0 0 ')[1].split()[0])
    img = np.asarray(Image.open(io.BytesIO(cairosvg.svg2png(bytestring=t.encode(), output_width=round(W * px_mm)))).convert("RGBA"), float) / 255
    got = (img[..., 3] * (1 - img[..., :3].mean(axis=2))).sum() / px_mm ** 2
    want = sum(mg.teeth(0.0).area - mg.bore_area(bore(kind, c)) for kind, c, _, _ in cells)
    assert abs(got / want - 1) < 2e-3, (got, want)
    return got / want - 1


def write_gear_step(path, kind, c):
    """The gear as a 0.125" plate (same edges as the DXF), for Onshape."""
    import cadquery as cq
    V = lambda p: cq.Vector(p[0], p[1], 0)
    v = mg.tooth_vertices(0.0)
    F, n = mg.FLANK_PTS, 2 * mg.FLANK_PTS + 4
    edges = []
    for k in range(m.GEAR_Z):
        t, nxt = v[k * n:(k + 1) * n], v[((k + 1) * n) % len(v)]
        edges += [cq.Edge.makeLine(V(t[0]), V(t[1])),
                  cq.Edge.makeSpline([V(q) for q in t[1:F + 2]]),
                  cq.Edge.makeThreePointArc(V(t[F + 1]), V(mg.arc_mid(t[F + 1], t[F + 2])), V(t[F + 2])),
                  cq.Edge.makeSpline([V(q) for q in t[F + 2:2 * F + 3]]),
                  cq.Edge.makeLine(V(t[2 * F + 2]), V(t[2 * F + 3])),
                  cq.Edge.makeThreePointArc(V(t[2 * F + 3]), V(mg.arc_mid(t[2 * F + 3], nxt)), V(nxt))]
    _, r, xf = bore(kind, c)
    yf = math.sqrt(r * r - xf * xf)
    inner = cq.Wire.assembleEdges([cq.Edge.makeThreePointArc(V((xf, yf)), V((-r, 0)), V((xf, -yf))),
                                   cq.Edge.makeLine(V((xf, -yf)), V((xf, yf)))])
    solid = cq.Solid.extrudeLinear(cq.Face.makeFromWires(cq.Wire.assembleEdges(edges), [inner]), cq.Vector(0, 0, THICK))
    want = (mg.teeth(0.0).area - mg.bore_area(bore(kind, c))) * THICK
    assert solid.isValid() and abs(solid.Volume() / want - 1) < 1e-3
    cq.exporters.export(cq.Workplane(obj=solid), str(path))


def shaft_collar():
    """Printed collar behind the steel shaft gear: front face at z = −THICK (on the gear), back to the
    printed gear's hub end (z = −GEAR_W − HUB_L). Front sleeve Ø14, then the hub Ø18 × 7 with the
    printed gear's M3 set screw and nut slot at the same place, so the shaft's rear end sits where it did."""
    import cadquery as cq
    z_front, z_hub = -THICK, -m.GEAR_W
    z_back = -m.GEAR_W - COLLAR_HUB_L
    c = cq.Workplane("XY").workplane(offset=z_hub).circle(COLLAR_SLEEVE_R).extrude(z_front - z_hub)
    c = c.union(cq.Workplane("XY").workplane(offset=z_back).circle(COLLAR_HUB_R).extrude(z_hub - z_back))
    c = c.cut(cq.Workplane("XY").workplane(offset=z_back - 1).circle(b.DRIVE_D / 2 + b.SHAFT_SNUG / 2).extrude(z_front - z_back + 2))
    zc, r = z_back + COLLAR_HUB_L / 2, 1.65
    c = c.cut(cq.Workplane("XY").workplane(offset=z_back - 1).center(5.9, 0).rect(2.7, 5.8)
              .extrude(COLLAR_HUB_L / 2 + 1 + 2.9))                     # nut slot from the hub end
    c = c.cut(cq.Workplane("YZ").center(0, zc).circle(r).extrude(COLLAR_HUB_R + 1))      # M3 screw along +x
    c = c.cut(cq.Workplane("YZ").polyline([(-r * 0.7071, zc - r * 0.7071), (0, zc - r * 1.5),
                                           (r * 0.7071, zc - r * 0.7071)]).close().extrude(COLLAR_HUB_R + 1))
    # 0.4 chamfer on the bore at the front, so the collar seats flat on the gear
    c = c.faces(">Z").edges("not %LINE").edges(cq.selectors.RadiusNthSelector(0)).chamfer(0.4)
    return c


def motor_spacer():
    import cadquery as cq
    s = cq.Workplane("XY").circle(SPACER_R).circle(SPACER_BORE / 2).extrude(SPACER_LEN)
    return s.faces(">Z or <Z").edges().chamfer(0.3)


def check_fit():
    """Axial stack and clearances of the printed parts against the module's layout."""
    gear_r = m.GEAR_M * (m.GEAR_Z + 2) / 2
    gear_front = 0.0
    gear_rear_6mm = -m.GEAR_W
    mount_front = gear_rear_6mm - m.MOTOR_GAP
    motor_gear_back = mount_front + SPACER_LEN
    assert abs(motor_gear_back - (gear_front - THICK)) < 1e-9        # the two steel gears line up
    # the collar's sleeve and hub against the motor gear's tips and the spacer (axes CD apart)
    assert COLLAR_SLEEVE_R + SPACER_R < m.CD - 1 and COLLAR_HUB_R + SPACER_R < m.CD - 1
    assert COLLAR_SLEEVE_R < m.CD - gear_r - 1.5                     # even if the motor gear sat 1.6 mm lower
    # the spacer rests on the wall face beside the Ø3.6 screw-head slot, and clears the shaft gear
    assert SPACER_R > m.FACE_POCKET_R + 1.0 and SPACER_R < m.CD - gear_r - 1
    # the collar's front face bears on the gear between its bore and its root circle
    assert COLLAR_SLEEVE_R < m.GEAR_M * m.GEAR_Z / 2 - 1.25 * m.GEAR_M - 0.5
    return motor_gear_back


def draw_map(path):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.patches import Polygon as MPoly
    from shapely import affinity
    fig, ax = plt.subplots(figsize=(10, 5.2), dpi=150)
    colour = {0.05: "#3b6fb6", 0.10: "#4a9a5b", 0.15: "#c0703a"}
    for kind, c, cx, cy in gear_rows():
        hole = mg.bore_poly(bore(kind, c))
        ax.add_patch(MPoly(list(affinity.translate(mg.teeth(0.0), cx, cy).exterior.coords), closed=True, fc=colour[c], ec="k", lw=0.4, alpha=0.85))
        ax.add_patch(MPoly(list(affinity.translate(hole, cx, cy).exterior.coords), closed=True, fc="white", ec="k", lw=0.4))
    for row, c in enumerate(FITS):
        md, sd = bore("motor", c), bore("shaft", c)
        ax.text(-PITCH * 0.62, -row * PITCH, f"+{c:.2f}\nclearance", ha="right", va="center", fontsize=9, color=colour[c])
        ax.text(PITCH * 5.6, -row * PITCH, f"motor D Ø{2 * md[1]:.2f} / {md[1] + md[2]:.2f}\nshaft D Ø{2 * sd[1]:.2f} / {sd[1] + sd[2]:.2f}",
                ha="left", va="center", fontsize=8)
    ax.text(PITCH, PITCH * 0.62, "motor gear (Ø3 D shaft) × 3", ha="center", fontsize=9)
    ax.text(PITCH * 4, PITCH * 0.62, "shaft gear (1/4\" D shaft) × 3", ha="center", fontsize=9)
    ax.set_xlim(-PITCH * 1.5, PITCH * 7.9)
    ax.set_ylim(-PITCH * 2.6, PITCH * 0.9)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.set_title('steel_gears_fablight.dxf / .svg: 18 gears, 0.125" cold-rolled steel, mm', fontsize=10)
    fig.tight_layout()
    fig.savefig(path)
    plt.close(fig)


def main():
    import cadquery as cq
    (OUT / "step").mkdir(exist_ok=True)
    (OUT / "printed").mkdir(exist_ok=True)
    cells = gear_rows()
    write_dxf(OUT / "steel_gears_fablight.dxf", cells)
    gap = check_dxf(OUT / "steel_gears_fablight.dxf", cells)
    W, H = write_svg(OUT / "steel_gears_fablight.svg", cells)
    err = check_svg(OUT / "steel_gears_fablight.svg", cells)
    print(f"18 gears, 0.125\" plate: DXF webs ≥ {gap:.2f} mm; SVG {W:.1f} × {H:.1f} mm, rendered area {err:+.3%}")
    for c in FITS:
        md, sd = bore("motor", c), bore("shaft", c)
        print(f"  +{c:.2f}: motor D Ø{2 * md[1]:.2f} / {md[1] + md[2]:.2f} flat (shaft 3.00 / 2.50, plate {2 * md[1] / THICK:.2f} T); "
              f"shaft D Ø{2 * sd[1]:.2f} / {sd[1] + sd[2]:.2f} flat (shaft 6.35 / 5.92)")
        for kind in ("motor", "shaft"):
            write_gear_step(OUT / "step" / f"{kind}_gear_fit{round(c * 100):02d}.step", kind, c)
    # mesh: teeth as designed; a cut off by ±0.05 per edge on both gears still runs
    print(f"mesh at CD {m.CD}: backlash {mg.mesh('nominal', 'nominal'):.3f} as drawn, "
          f"{mg.mesh('tight', 'tight'):.3f} .. {mg.mesh('loose', 'loose'):.3f} with the cut ±0.05 per edge")
    back = check_fit()
    col, spa = shaft_collar(), motor_spacer()
    for name, part in (("shaft_collar", col), ("motor_spacer", spa)):
        assert part.val().isValid() and len(part.solids().vals()) == 1
        cq.exporters.export(part, str(OUT / "printed" / f"{name}.step"))
        cq.exporters.export(part, str(OUT / "printed" / f"{name}.stl"), tolerance=0.01, angularTolerance=0.05)
        bb = part.val().BoundingBox()
        print(f"{name}: {bb.xlen:.1f} × {bb.ylen:.1f} × {bb.zlen:.2f} mm")
    print(f"motor gear back face at z {back:.3f} (shaft gear back face {-THICK:.3f})")
    draw_map(OUT / "gear_map.png")


if __name__ == "__main__":
    main()
