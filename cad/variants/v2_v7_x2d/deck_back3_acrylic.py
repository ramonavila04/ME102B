#!/usr/bin/env python3
"""Laser-cut acrylic deck for three modules (7 Dec).

    python cad/variants/v2_v7_x2d/deck_back3_acrylic.py                  # back three (90°, 150°, 30°)
    DECK_KEEP=0,2,4 python cad/variants/v2_v7_x2d/deck_back3_acrylic.py  # 120° apart (90°, 210°, 330°)

Same footprint and screw positions as the printed deck_x2d_back3, redrawn for a flat acrylic plate:
- **Central opening**: a plain Ø120 circle (the V7 opening's r 60 core) with a r 10 lobe and a straight
  neck only at the three module positions. Where there is no module the edge is just the circle.
  Every corner is rounded: FILLET_HOLE on the opening's own corners (the stress risers in acrylic),
  FILLET_TIP on the points of material between neck and circle, so there is no sharp edge anywhere.
- **Holes**
    A  shell screws (6, r 100)            Ø3.4  M3 clearance, down into the shell ring's inserts
    B  module ear inserts (2 per module)  Ø INSERT_D drawn: M3 heat-set insert from the top
    C  stand holes (2 per module)         Ø3.4  optional M3 from below into the stand

Writes laser/ (mm, 1:1): deck_back3_acrylic.dxf, deck_back3_acrylic.step (5 mm plate),
insert_test_coupon.dxf (INSERT_TEST hole sizes), deck_back3_acrylic.png.
"""
import importlib.util, math, os, sys
from pathlib import Path

import cadquery as cq
import ezdxf
from shapely.geometry import Point, Polygon
from shapely.ops import unary_union

HERE = Path(__file__).resolve().parent
s = importlib.util.spec_from_file_location("x2d", HERE / "build.py"); X = importlib.util.module_from_spec(s)
sys.modules["x2d"] = X; s.loader.exec_module(X)
OUT = HERE / "laser"

# module indices into MOD_ANGLES [90, 150, 210, 270, 330, 30]. Default: the back three (90, 150, 30).
# DECK_KEEP=0,2,4 gives three modules 120° apart (90, 210, 330).
KEEP = tuple(int(i) for i in os.environ.get("DECK_KEEP", "0,1,5").split(","))
NAME = {(0, 1, 5): "deck_back3_acrylic", (0, 2, 4): "deck_120_acrylic"}.get(KEEP, "deck_" + "".join(map(str, KEEP)) + "_acrylic")
OUTER_R = 113.0
CORE_R = 60.0               # V7 opening core
LOBE_R, NECK_W = 10.0, 20.0
FILLET_HOLE = 3.0           # opening's convex corners (material re-entrant corners)
FILLET_TIP = 5.0            # material points between neck and core circle
THICK = 5.0
CLEAR = 3.4
INSERT_D = 3.9              # drawn; a 0.1-0.15 mm kerf opens it to about Ø4.0, the insert's hole
INSERT_TEST = (3.7, 3.8, 3.9, 4.0, 4.1)
SHELL_R = 100.0
Q = 64                      # arc segments per quarter circle in the polyline


def to_deck(k, x, y):
    t = math.radians(X.m.MOD_ANGLES[k] - 90)
    yy = y + X.m.MOD_R
    return (x * math.cos(t) - yy * math.sin(t), x * math.sin(t) + yy * math.cos(t))


def opening():
    parts = [Point(0, 0).buffer(CORE_R, quad_segs=Q)]
    for k in KEEP:
        cx, cy = to_deck(k, 0, 0)
        parts.append(Point(cx, cy).buffer(LOBE_R, quad_segs=Q))
        a = math.radians(X.m.MOD_ANGLES[k]); u = (math.cos(a), math.sin(a)); v = (-u[1], u[0])
        r0, r1, h = CORE_R - 15, X.m.MOD_R, NECK_W / 2
        parts.append(Polygon([(u[0] * r + v[0] * sd * h, u[1] * r + v[1] * sd * h) for r, sd in ((r0, -1), (r1, -1), (r1, 1), (r0, 1))]))
    h = unary_union(parts)
    h = h.buffer(FILLET_TIP, quad_segs=Q).buffer(-FILLET_TIP, quad_segs=Q)     # round the material points
    h = h.buffer(-FILLET_HOLE, quad_segs=Q).buffer(FILLET_HOLE, quad_segs=Q)   # round the opening's corners
    return h.simplify(0.005)


def holes():
    h = [("A", SHELL_R * math.cos(math.radians(a)), SHELL_R * math.sin(math.radians(a)), CLEAR) for a in range(0, 360, 60)]
    for k in KEEP:
        for sx in (-1, 1):
            h.append(("B", *to_deck(k, sx * X.EAR_X, X.EAR_Y), INSERT_D))
        for ix, iy in X.m.INSERTS:
            h.append(("C", *to_deck(k, ix, iy), CLEAR))
    return h


def min_radius(poly):
    """Smallest radius of curvature on the outline, from each run of three points."""
    p = list(poly.exterior.coords)[:-1]
    best = 1e9
    for i in range(len(p)):
        (ax, ay), (bx, by), (cx, cy) = p[i - 1], p[i], p[(i + 1) % len(p)]
        cr = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
        if abs(cr) < 1e-9:
            continue
        la, lb, lc = math.dist(p[i - 1], p[i]), math.dist(p[i], p[(i + 1) % len(p)]), math.dist(p[i - 1], p[(i + 1) % len(p)])
        best = min(best, la * lb * lc / (2 * abs(cr)))
    return best


def write_dxf(path, outline_r, op, hs):
    doc = ezdxf.new(units=ezdxf.units.MM)
    ms = doc.modelspace()
    if outline_r:
        ms.add_circle((0, 0), outline_r)
    if op is not None:
        ms.add_lwpolyline(list(op.exterior.coords)[:-1], close=True)
    for _, x, y, d in hs:
        ms.add_circle((x, y), d / 2)
    doc.saveas(path)


def plate(op, hs):
    p = cq.Workplane("XY").circle(OUTER_R).extrude(THICK)
    p = p.cut(cq.Workplane("XY").workplane(offset=-1).polyline(list(op.exterior.coords)[:-1]).close().extrude(THICK + 2))
    for _, x, y, d in hs:
        p = p.cut(cq.Workplane("XY").workplane(offset=-1).center(x, y).circle(d / 2).extrude(THICK + 2))
    return p.translate((0, 0, -THICK))        # top face at z 0, as the deck


def coupon():
    """40 x 12 strip: the five insert-hole sizes, smallest at the left, one notch per size step."""
    doc = ezdxf.new(units=ezdxf.units.MM); ms = doc.modelspace()
    w, hgt, pitch = 8.0 * len(INSERT_TEST), 12.0, 8.0
    pts = [(0, 0)]
    for i in range(len(INSERT_TEST)):              # i+1 small V notches on the bottom edge under hole i
        x0 = i * pitch + 4.0 - (i + 1) * 0.6
        for j in range(i + 1):
            xa = x0 + j * 1.2
            pts += [(xa, 0), (xa + 0.6, 0.8), (xa + 1.2, 0)]
    pts += [(w, 0), (w, hgt), (0, hgt)]
    ms.add_lwpolyline(pts, close=True)
    for i, d in enumerate(INSERT_TEST):
        ms.add_circle((i * pitch + 4.0, 7.0), d / 2)
    doc.saveas(OUT / "insert_test_coupon.dxf")


def picture(op, path):
    import matplotlib; matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, ax = plt.subplots(figsize=(9, 9.6))
    ax.add_patch(plt.Circle((0, 0), OUTER_R, fill=False, lw=1.5))
    xs, ys = op.exterior.xy; ax.plot(xs, ys, "k-", lw=1.2)
    col = {"A": "tab:red", "B": "tab:blue", "C": "tab:green"}
    for lab, x, y, d in holes():
        ax.add_patch(plt.Circle((x, y), 2.6, color=col[lab]))
        ax.annotate(f"{lab} ({x:.1f}, {y:.1f})", (x, y), textcoords="offset points", xytext=(0, 8), ha="center", fontsize=7)
    for k, n in {k: f"module {k + 1} ({X.m.MOD_ANGLES[k]}°)" for k in KEEP}.items():
        x, y = to_deck(k, 0, 0); ax.text(x * 0.62, y * 0.62, n, ha="center", fontsize=8, style="italic")
    ax.text(0, 0, "opening: pills fall\nthrough the lobes\nto the chute", ha="center", va="center", fontsize=9)
    ax.text(0, -100, "FRONT (screen panel)", ha="center", fontsize=9, weight="bold")
    ax.legend(handles=[plt.Line2D([], [], marker="o", ls="", color=col[k], label=t) for k, t in
                       [("A", "A  Ø3.4  M3 down into the shell ring's inserts (holds the deck)"),
                        ("B", f"B  Ø{INSERT_D} drawn  M3 heat-set insert, from the top (module ear screw)"),
                        ("C", "C  Ø3.4  optional: M3 from below into the module stand")]],
              loc="upper center", bbox_to_anchor=(0.5, -0.03), fontsize=8, frameon=False)
    ax.set_aspect("equal"); ax.set_xlim(-118, 118); ax.set_ylim(-118, 118); ax.grid(alpha=0.2)
    ax.set_title(f"{NAME}: top view (mm, +y = back)")
    fig.savefig(path, dpi=150, bbox_inches="tight")


def checks(op, hs):
    orig = X.Ly.v7_enclosure_pieces()[0]
    f = cq.Workplane(obj=orig).section(-2.5).faces().val()
    w = [w for w in f.innerWires() if w.BoundingBox().xlen > 20][0]
    import numpy as np
    vo = Polygon([(v.x, v.y) for v in w.positions(list(np.linspace(0, 1, 3000)))])
    lobes = unary_union([Point(*to_deck(k, 0, 0)).buffer(LOBE_R) for k in KEEP])
    print(f"min corner radius on the opening: {min_radius(op):.2f} mm")
    print(f"module lobes inside the new opening: {op.buffer(0.01).contains(lobes)}")
    print(f"material removed beyond the V7 opening: {op.difference(vo).area:.0f} mm² (rounded necks)")
    print(f"closest hole edge to the opening: {min(op.exterior.distance(Point(x, y)) - d / 2 for _, x, y, d in hs):.1f} mm")
    print(f"closest hole edge to the rim: {min(OUTER_R - math.hypot(x, y) - d / 2 for _, x, y, d in hs):.1f} mm")


def main():
    OUT.mkdir(exist_ok=True)
    op, hs = opening(), holes()
    checks(op, hs)
    write_dxf(OUT / f"{NAME}.dxf", OUTER_R, op, hs)
    cq.exporters.export(plate(op, hs), str(OUT / f"{NAME}.step"))
    coupon()
    picture(op, OUT / f"{NAME}.png")


if __name__ == "__main__":
    main()
