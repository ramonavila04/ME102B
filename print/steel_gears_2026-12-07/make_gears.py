#!/usr/bin/env python3
"""Steel gears for the waterjet: both module gears at three tolerances, 3 of each (7 Dec).

    python print/steel_gears_2026-12-07/make_gears.py

The gears are the module's: module 1.5, 14 teeth, 20° pressure angle, 0.10 mm backlash thinning,
6 mm thick, 1:1 at a 21.15 mm centre distance (cad/variants/v2_v7_module/gear_plates.py).

Tolerance = how far every cut edge is moved into the part (OFFSET), the whole outline at once,
as if the machine cut that much wider:
  tight    −0.05  teeth 0.05 fatter on each flank, bores 0.10 smaller
  nominal   0     as designed: D bore Ø3.05 / 2.55 flat, round bore Ø6.40, 0.10 backlash
  loose    +0.05  teeth 0.05 thinner on each flank, bores 0.10 larger
So whatever the cutter does to the size, one of the three comes out at the design size.

The outlines are drawn exactly at each offset (tooth_vertices): tip and root arcs as polyline
bulges, the flanks as 0.1 mm segments; the round bore a CIRCLE, the D bore one closed arc + flat.

Writes (all mm, $INSUNITS = 4, everything on layer CUT, no text):
  dxf/steel_gears_all18.dxf             9 motor + 9 shaft gears: rows tight / nominal / loose
  dxf/sheet_{tight,nominal,loose}.dxf   one tolerance per sheet: 3 motor + 3 shaft gears
  dxf/single/{motor,shaft}_gear_{...}.dxf   one gear per file
  svg/...                               the same sheets and single gears as SVG (mm, outlines only)
  step/{motor,shaft}_gear_{...}.step    6 mm plates for Onshape
  gear_map.png                          which gear is where on the sheets
and checks every pairing of a motor gear with a shaft gear at the module's centre distance.
"""
from __future__ import annotations

import importlib.util
import math
from pathlib import Path

import ezdxf
from shapely import affinity
from shapely.geometry import Point, Polygon

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
_s = importlib.util.spec_from_file_location("gp", ROOT / "cad" / "variants" / "v2_v7_module" / "gear_plates.py")
gp = importlib.util.module_from_spec(_s)
_s.loader.exec_module(gp)
m, b = gp.m, gp.b

TOL = {"tight": -0.05, "nominal": 0.0, "loose": 0.05}
PER_TOL = 3                                   # gears of each kind per tolerance (3 modules)
PITCH = 32.0                                  # sheet spacing, centre to centre (Ø24 gears: 8 mm webs)
THICK = m.GEAR_W                              # 6.0
CD = m.CD                                     # 21.15: the module's centre distance
MOTOR_D, MOTOR_FLAT = b.SHAFT_D + gp.MOTOR_CLEAR, b.SHAFT_FLAT + gp.MOTOR_CLEAR   # 3.05, 2.55
SHAFT_BORE = b.DRIVE_D + gp.SHAFT_CLEAR                                         # 6.40
ARC_N = 72                                    # points on a bore when it is needed as a polygon
FLANK_PTS = 40                                # points on each involute flank (about 0.1 mm apart)


def tooth_vertices(off):
    """The tooth outline as DXF polyline vertices (x, y, bulge), CCW, every edge moved `off` into the
    part. Drawn exactly, not by offsetting a polyline:
    - involute flanks: an involute moved `off` along its normal is the same involute turned by
      off / r_base, so each flank turns off / r_base toward the tooth's centre;
    - tip and root circles: radius − off (arcs: the bulge on the vertex before them);
    - the radial lines from the root circle up to the base circle: moved `off` sideways.
    With off = 0 this is gear_plates.tooth_outline()."""
    z, mod = m.GEAR_Z, m.GEAR_M
    pa = math.radians(m.GEAR_PA)
    rp = mod * z / 2
    rb, ra, rf = rp * math.cos(pa), rp + mod - off, rp - 1.25 * mod - off
    assert rf < rb                                # the module's gear has radial lines below the base circle
    inv = lambda a: math.tan(a) - a
    half = math.pi / (2 * z) - (m.GEAR_BACKLASH / 2) / rp - off / rb
    th = lambda r: half + inv(pa) - inv(math.acos(min(1.0, rb / r)))   # flank half-angle at radius r
    rs = math.hypot(rb, off)                      # the flank meets the moved radial line here
    flank = [(r, th(r)) for r in (rs + (ra - rs) * i / FLANK_PTS for i in range(FLANK_PTS + 1))]
    # where the moved radial line meets the root circle
    th0 = math.pi / (2 * z) - (m.GEAR_BACKLASH / 2) / rp + inv(pa)     # the nominal line's half-angle
    phi_root = th0 - math.atan2(off, math.sqrt(rf * rf - off * off))
    tip = th(ra)
    assert tip > 0.01 and phi_root < math.pi / z, (tip, phi_root)       # a tip land, and a root gap
    pitch = 2 * math.pi / z
    pol = lambda r, a: (r * math.cos(a), r * math.sin(a))
    v = []
    for k in range(z):
        c = pitch * k
        v.append((*pol(rf, c - phi_root), 0.0))                         # radial line up to the flank
        v += [(*pol(r, c - t), 0.0) for r, t in flank[:-1]]            # left flank
        v.append((*pol(ra, c - tip), math.tan(2 * tip / 4)))          # tip arc
        v += [(*pol(r, c + t), 0.0) for r, t in reversed(flank)]       # right flank, then the radial line
        v.append((*pol(rf, c + phi_root), math.tan((pitch - 2 * phi_root) / 4)))   # root arc to the next tooth
    return v


def flatten(verts, step=math.radians(0.25)):
    """Polyline vertices with bulges → points (arcs split every `step` of sweep)."""
    pts = []
    n = len(verts)
    for i, (x, y, bu) in enumerate(verts):
        pts.append((x, y))
        if bu:
            x2, y2 = verts[(i + 1) % n][:2]
            sweep = 4 * math.atan(bu)
            chord = math.hypot(x2 - x, y2 - y)
            r = chord / (2 * math.sin(sweep / 2))
            mx, my = (x + x2) / 2, (y + y2) / 2
            d = math.sqrt(max(r * r - chord * chord / 4, 0.0))
            cx, cy = mx - d * (y2 - y) / chord, my + d * (x2 - x) / chord    # centre left of the chord (CCW)
            a0 = math.atan2(y - cy, x - cx)
            k = max(2, int(abs(sweep) / step))
            pts += [(cx + r * math.cos(a0 + sweep * j / k), cy + r * math.sin(a0 + sweep * j / k)) for j in range(1, k)]
    return pts


def teeth(off):
    """Tooth outline, every edge moved `off` into the part (shapely polygon)."""
    q = Polygon(flatten(tooth_vertices(off)))
    assert q.is_valid and q.geom_type == "Polygon"
    return q


def bore(kind, off):
    """('circle', r) or ('d', r, x_flat): the bore grown by `off` on every edge."""
    if kind == "shaft":
        return ("circle", SHAFT_BORE / 2 + off)
    r = MOTOR_D / 2 + off
    return ("d", r, MOTOR_FLAT + 2 * off - r)        # flat at x = across-flat − r (toward +x)


def bore_poly(bd):
    if bd[0] == "circle":
        return Point(0, 0).buffer(bd[1], quad_segs=ARC_N // 4)
    _, r, xf = bd
    a = math.acos(xf / r)
    return Polygon([(r * math.cos(a + (2 * math.pi - 2 * a) * i / ARC_N),
                     r * math.sin(a + (2 * math.pi - 2 * a) * i / ARC_N)) for i in range(ARC_N + 1)])


def part(kind, tol):
    off = TOL[tol]
    return teeth(off), bore(kind, off)


def add_part(msp, kind, tol, cx, cy):
    """One gear: the tooth outline (closed polyline, arcs as bulges) and its bore (a CIRCLE, or a
    closed polyline arc + flat for the D)."""
    off = TOL[tol]
    cut = {"layer": "CUT"}
    msp.add_lwpolyline([(x + cx, y + cy, bu) for x, y, bu in tooth_vertices(off)], format="xyb", close=True, dxfattribs=cut)
    bd = bore(kind, off)
    if bd[0] == "circle":
        msp.add_circle((cx, cy), bd[1], dxfattribs=cut)
    else:
        msp.add_lwpolyline([(x + cx, y + cy, bu) for x, y, bu in d_vertices(bd)], format="xyb", close=True, dxfattribs=cut)


def d_vertices(bd):
    """The D bore as two polyline vertices: the arc (CCW, round the back) and the flat."""
    _, r, xf = bd
    a = math.acos(xf / r)
    yf = math.sqrt(r * r - xf * xf)
    return [(xf, yf, math.tan((2 * math.pi - 2 * a) / 4)), (xf, -yf, 0.0)]


def bore_area(bd):
    if bd[0] == "circle":
        return math.pi * bd[1] ** 2
    _, r, xf = bd
    return math.pi * r * r - (r * r * math.acos(xf / r) - xf * math.sqrt(r * r - xf * xf))   # circle minus the cap past the flat


def new_doc():
    doc = ezdxf.new("R2010", units=ezdxf.units.MM)
    doc.header["$MEASUREMENT"] = 1
    doc.layers.add("CUT", color=7)
    return doc


SVG_MARGIN = 1.0                              # mm round the sheet, so no stroke is clipped
SVG_STROKE = 0.1


def svg_d(verts, X, Y):
    """Closed polyline vertices with bulges → SVG path data. Arcs are SVG arcs: y is flipped, so a
    CCW arc (positive bulge) stays anticlockwise on screen, which is sweep-flag 0 in SVG."""
    n = len(verts)
    f = lambda v: f"{v:.4f}"
    d = [f"M{f(X(verts[0][0]))} {f(Y(verts[0][1]))}"]
    for i, (x, y, bu) in enumerate(verts):
        x2, y2 = verts[(i + 1) % n][:2]
        if bu:
            sweep = 4 * math.atan(bu)
            r = math.hypot(x2 - x, y2 - y) / (2 * math.sin(abs(sweep) / 2))
            d.append(f"A{f(r)} {f(r)} 0 {1 if abs(sweep) > math.pi else 0} {0 if bu > 0 else 1} {f(X(x2))} {f(Y(y2))}")
        elif i + 1 < n:
            d.append(f"L{f(X(x2))} {f(Y(y2))}")
    return " ".join(d) + " Z"


def write_svg(path, cells):
    """Outlines only, in mm (width/height in mm, 1 user unit = 1 mm), fill none, 0.1 mm black stroke.
    Tooth outlines in <g id="outlines">, bores after them in <g id="bores">."""
    boxes = [(teeth(TOL[tol]).bounds, cx, cy) for _, tol, cx, cy in cells]
    x0 = min(bb[0] + cx for bb, cx, cy in boxes) - SVG_MARGIN
    x1 = max(bb[2] + cx for bb, cx, cy in boxes) + SVG_MARGIN
    y0 = min(bb[1] + cy for bb, cx, cy in boxes) - SVG_MARGIN
    y1 = max(bb[3] + cy for bb, cx, cy in boxes) + SVG_MARGIN
    W, H = x1 - x0, y1 - y0
    outl, bores = [], []
    for kind, tol, cx, cy in cells:
        X, Y = (lambda x, cx=cx: x + cx - x0), (lambda y, cy=cy: y1 - (y + cy))
        outl.append(f'<path d="{svg_d(tooth_vertices(TOL[tol]), X, Y)}"/>')
        bd = bore(kind, TOL[tol])
        if bd[0] == "circle":
            bores.append(f'<circle cx="{X(0):.4f}" cy="{Y(0):.4f}" r="{bd[1]:.4f}"/>')
        else:
            bores.append(f'<path d="{svg_d(d_vertices(bd), X, Y)}"/>')
    style = f'fill="none" stroke="#000000" stroke-width="{SVG_STROKE}"'
    Path(path).write_text(
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.3f}mm" height="{H:.3f}mm" viewBox="0 0 {W:.3f} {H:.3f}">\n'
        f'<g id="outlines" {style}>\n' + "\n".join(outl) + "\n</g>\n"
        f'<g id="bores" {style}>\n' + "\n".join(bores) + "\n</g>\n</svg>\n")
    return W, H


def check_svg(path, cells, px_mm=30):
    """Render the SVG with cairo (its own arc code), outlines filled black and bores white, and
    compare the steel area with the drawn shapes: a flipped root or tip arc moves it ~1.4 %."""
    import io

    import cairosvg
    import numpy as np
    from PIL import Image
    style = f'fill="none" stroke="#000000" stroke-width="{SVG_STROKE}"'
    t = Path(path).read_text()
    assert t.count(style) == 2
    t = t.replace(f'<g id="outlines" {style}>', '<g id="outlines" fill="#000000" stroke="none">')
    t = t.replace(f'<g id="bores" {style}>', '<g id="bores" fill="#ffffff" stroke="none">')
    W = float(t.split('viewBox="0 0 ')[1].split()[0])
    img = np.asarray(Image.open(io.BytesIO(cairosvg.svg2png(bytestring=t.encode(), output_width=round(W * px_mm)))).convert("RGBA"), float) / 255
    cover = img[..., 3] * (1 - img[..., :3].mean(axis=2))
    got = cover.sum() / px_mm ** 2
    want = sum(teeth(TOL[tol]).area - bore_area(bore(kind, TOL[tol])) for kind, tol, _, _ in cells)
    assert abs(got / want - 1) < 2e-3, (path, got, want)
    return got / want - 1


def layout(tols):
    """[(kind, tol, cx, cy)]: one row per tolerance (top to bottom), motor gears then shaft gears."""
    cells = []
    for row, tol in enumerate(tols):
        for col, kind in enumerate(["motor"] * PER_TOL + ["shaft"] * PER_TOL):
            cells.append((kind, tol, col * PITCH, -row * PITCH))
    return cells


def write_sheet(path, cells):
    doc = new_doc()
    for kind, tol, cx, cy in cells:
        add_part(doc.modelspace(), kind, tol, cx, cy)
    doc.saveas(path)


def check_dxf(path, cells):
    """Read back: one closed tooth outline and one bore per gear, each the shape drawn (area within
    0.01 %, so the arcs bulge the right way), nothing overlapping."""
    from ezdxf import path as dpath
    msp = ezdxf.readfile(path).modelspace()
    def ring(e):
        pts = [(q.x, q.y) for q in dpath.make_path(e).flattening(0.0005)]
        return pts[:-1] if math.dist(pts[0], pts[-1]) < 1e-9 else pts   # the closing point, 1e-15 off the first
    shapes = [Polygon(ring(e)) for e in msp.query("LWPOLYLINE CIRCLE")]
    assert all(e.closed for e in msp.query("LWPOLYLINE"))
    assert all(p.is_valid for p in shapes)
    outer = sorted([p for p in shapes if p.area > 200], key=lambda p: (round(p.centroid.y), p.centroid.x), reverse=False)
    inner = [p for p in shapes if p.area <= 200]
    assert len(outer) == len(cells) and len(inner) == len(cells), (path, len(outer), len(inner))
    for kind, tol, cx, cy in cells:
        t, bd = part(kind, tol)
        o = [p for p in outer if p.centroid.distance(Point(cx, cy)) < 0.5]
        h = [p for p in inner if p.centroid.distance(Point(cx, cy)) < 0.5 or p.distance(Point(cx, cy)) < 3.5]
        assert len(o) == 1 and abs(o[0].area / t.area - 1) < 1e-4, (path, kind, tol)
        hp = bore_poly(bd)
        assert len(h) == 1 and abs(h[0].area / hp.area - 1) < 2e-3, (path, kind, tol, h[0].area if h else None, hp.area)
    gaps = [outer[i].distance(outer[j]) for i in range(len(outer)) for j in range(i + 1, len(outer))]
    return min(gaps) if gaps else None


def mesh(tm, ts, steps=28):
    """Motor gear (tolerance tm) driving the shaft gear (ts) 1:1 at CD over one tooth pitch:
    smallest backlash (mm on the pitch circle). From the conjugate position, turn the shaft gear
    each way until the outlines touch."""
    ga, gb = teeth(TOL[tm]), teeth(TOL[ts])
    rp = m.GEAR_M * m.GEAR_Z / 2
    pitch = 360.0 / m.GEAR_Z
    # shaft gear sits at (CD, 0), turned half a pitch so its gap faces the motor gear's tooth
    def place(theta_a, theta_b):
        A = affinity.rotate(ga, theta_a, origin=(0, 0))
        B = affinity.translate(affinity.rotate(gb, theta_b + pitch / 2, origin=(0, 0)), CD, 0)
        return A, B

    def free(theta_a, d):
        A, B = place(theta_a, -theta_a + d)
        return not A.intersects(B)

    worst = 1e9
    for k in range(steps):
        th = pitch * k / steps
        assert free(th, 0.0), (tm, ts, th)
        side = []
        for sgn in (1, -1):
            lo, hi = 0.0, 3.0                       # degrees: free at lo, binding at hi
            assert not free(th, sgn * hi)
            for _ in range(30):
                mid = (lo + hi) / 2
                lo, hi = (mid, hi) if free(th, sgn * mid) else (lo, mid)
            side.append(lo)
        worst = min(worst, math.radians(sum(side)) * rp)
    return worst


def tip_root(tm, ts):
    """Tip of one gear to the root of the other at CD (radial clearance)."""
    ra = max(Point(0, 0).distance(Point(c)) for c in teeth(TOL[tm]).exterior.coords)
    rf = teeth(TOL[ts]).exterior.distance(Point(0, 0))
    return CD - ra - rf


def arc_mid(p1, p2):
    """Midpoint of the bulged segment p1 → p2 (p1 carries the bulge; CCW arc, sweep < 180°)."""
    (x, y, bu), (x2, y2) = p1, p2[:2]
    return ((x + x2) / 2 + bu / 2 * (y2 - y), (y + y2) / 2 - bu / 2 * (x2 - x))


def write_step(path, kind, tol):
    """6 mm plate with the same edges as the DXF: lines, arcs, and a spline through each flank's points."""
    import cadquery as cq
    V = lambda p: cq.Vector(p[0], p[1], 0)
    off = TOL[tol]
    v = tooth_vertices(off)
    F, n = FLANK_PTS, 2 * FLANK_PTS + 4                  # vertices per tooth
    edges = []
    for k in range(m.GEAR_Z):
        t, nxt = v[k * n:(k + 1) * n], v[((k + 1) * n) % len(v)]
        edges += [cq.Edge.makeLine(V(t[0]), V(t[1])),                                    # radial line
                  cq.Edge.makeSpline([V(q) for q in t[1:F + 2]]),                         # left flank
                  cq.Edge.makeThreePointArc(V(t[F + 1]), V(arc_mid(t[F + 1], t[F + 2])), V(t[F + 2])),   # tip
                  cq.Edge.makeSpline([V(q) for q in t[F + 2:2 * F + 3]]),                 # right flank
                  cq.Edge.makeLine(V(t[2 * F + 2]), V(t[2 * F + 3])),                    # radial line
                  cq.Edge.makeThreePointArc(V(t[2 * F + 3]), V(arc_mid(t[2 * F + 3], nxt)), V(nxt))]   # root
    outer = cq.Wire.assembleEdges(edges)
    bd = bore(kind, off)
    if bd[0] == "circle":
        inner = cq.Wire.makeCircle(bd[1], cq.Vector(0, 0, 0), cq.Vector(0, 0, 1))
    else:
        _, r, xf = bd
        yf = math.sqrt(r * r - xf * xf)
        inner = cq.Wire.assembleEdges([cq.Edge.makeThreePointArc(V((xf, yf)), V((-r, 0)), V((xf, -yf))),
                                       cq.Edge.makeLine(V((xf, -yf)), V((xf, yf)))])
    solid = cq.Solid.extrudeLinear(cq.Face.makeFromWires(outer, [inner]), cq.Vector(0, 0, THICK))
    want = (teeth(off).area - bore_poly(bd).area) * THICK
    assert solid.isValid() and abs(solid.Volume() / want - 1) < 1e-3, (path, solid.Volume(), want)
    cq.exporters.export(cq.Workplane(obj=solid), str(path))


def draw_map(path):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.patches import Polygon as MPoly
    fig, ax = plt.subplots(figsize=(10, 5.4), dpi=150)
    colour = {"tight": "#3b6fb6", "nominal": "#4a9a5b", "loose": "#c0703a"}
    for kind, tol, cx, cy in layout(list(TOL)):
        out, bd = part(kind, tol)
        shape = out.difference(bore_poly(bd))
        ax.add_patch(MPoly(list(affinity.translate(shape, cx, cy).exterior.coords), closed=True,
                           fc=colour[tol], ec="k", lw=0.4, alpha=0.85))
        ax.add_patch(MPoly(list(affinity.translate(bore_poly(bd), cx, cy).exterior.coords), closed=True, fc="white", ec="k", lw=0.4))
    for row, tol in enumerate(TOL):
        o = TOL[tol]
        mb, sb = bore("motor", o), bore("shaft", o)
        ax.text(-PITCH * 0.62, -row * PITCH, f"{tol}\nedge {o:+.2f}", ha="right", va="center", fontsize=9, color=colour[tol])
        ax.text(PITCH * 6 - PITCH * 0.4, -row * PITCH,
                f"D bore Ø{2 * mb[1]:.2f} / {mb[1] + mb[2]:.2f}\nround bore Ø{2 * sb[1]:.2f}",
                ha="left", va="center", fontsize=8)
    ax.text(PITCH, PITCH * 0.62, "motor gear (D bore) × 3", ha="center", fontsize=9)
    ax.text(PITCH * 4, PITCH * 0.62, "shaft gear (Ø1/4\" bore) × 3", ha="center", fontsize=9)
    ax.set_xlim(-PITCH * 1.5, PITCH * 7.6)
    ax.set_ylim(-PITCH * 2.6, PITCH * 0.9)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.set_title("steel_gears_all18.dxf: 18 gears, 6 mm steel, mm, 32 mm pitch", fontsize=10)
    fig.tight_layout()
    fig.savefig(path)
    plt.close(fig)


def main():
    (HERE / "dxf" / "single").mkdir(parents=True, exist_ok=True)
    (HERE / "svg" / "single").mkdir(parents=True, exist_ok=True)
    (HERE / "step").mkdir(exist_ok=True)

    # the exact outline: at 0 it is the module's gear (whose polyline has a straight tip land, 0.008
    # under the tip arc); at ±0.05 it is that gear offset (round corners aside)
    nom = Polygon(gp.tooth_outline())
    assert teeth(0.0).hausdorff_distance(nom) < 0.01, teeth(0.0).hausdorff_distance(nom)
    for o in TOL.values():
        if o:
            hd = teeth(o).hausdorff_distance(nom.buffer(-o, join_style="round", quad_segs=16))
            print(f"edge {o:+.2f}: exact outline vs offset polyline, largest difference {hd:.4f} mm")
            assert hd < abs(o)

    print("tolerance   edge   OD     root Ø   D bore Ø / flat   round bore Ø")
    for tol, o in TOL.items():
        out, _ = part("motor", tol)
        ra = max(Point(0, 0).distance(Point(c)) for c in out.exterior.coords)
        rf = out.exterior.distance(Point(0, 0))
        mb, sb = bore("motor", o), bore("shaft", o)
        print(f"{tol:9s} {o:+.2f}  {2 * ra:6.2f}  {2 * rf:6.2f}   {2 * mb[1]:.2f} / {mb[1] + mb[2]:.2f}       {2 * sb[1]:.2f}")

    gap = None
    write_sheet(HERE / "dxf" / "steel_gears_all18.dxf", layout(list(TOL)))
    gap = check_dxf(HERE / "dxf" / "steel_gears_all18.dxf", layout(list(TOL)))
    for tol in TOL:
        write_sheet(HERE / "dxf" / f"sheet_{tol}.dxf", layout([tol]))
        check_dxf(HERE / "dxf" / f"sheet_{tol}.dxf", layout([tol]))
        for kind in ("motor", "shaft"):
            write_sheet(HERE / "dxf" / "single" / f"{kind}_gear_{tol}.dxf", [(kind, tol, 0.0, 0.0)])
            check_dxf(HERE / "dxf" / "single" / f"{kind}_gear_{tol}.dxf", [(kind, tol, 0.0, 0.0)])
            write_step(HERE / "step" / f"{kind}_gear_{tol}.step", kind, tol)
    print(f"sheet: 18 gears, smallest web between gears {gap:.2f} mm")

    errs = []
    W, H = write_svg(HERE / "svg" / "steel_gears_all18.svg", layout(list(TOL)))
    errs.append(check_svg(HERE / "svg" / "steel_gears_all18.svg", layout(list(TOL))))
    for tol in TOL:
        write_svg(HERE / "svg" / f"sheet_{tol}.svg", layout([tol]))
        errs.append(check_svg(HERE / "svg" / f"sheet_{tol}.svg", layout([tol])))
        for kind in ("motor", "shaft"):
            f = HERE / "svg" / "single" / f"{kind}_gear_{tol}.svg"
            write_svg(f, [(kind, tol, 0.0, 0.0)])
            errs.append(check_svg(f, [(kind, tol, 0.0, 0.0)], px_mm=100))
    print(f"svg: all18 {W:.1f} x {H:.1f} mm; rendered steel area vs drawn: {min(errs):+.3%} .. {max(errs):+.3%}")

    print(f"mesh at CD {CD:.2f} (motor gear × shaft gear): backlash on the pitch circle, tip-root clearance")
    for tm in TOL:
        for ts in TOL:
            bl = mesh(tm, ts)
            tr = min(tip_root(tm, ts), tip_root(ts, tm))
            assert bl > 0.02 and tr > 0.3, (tm, ts, bl, tr)
            print(f"  motor {tm:8s} × shaft {ts:8s}: backlash {bl:.3f} mm, tip-root {tr:.2f} mm")
    draw_map(HERE / "gear_map.png")


if __name__ == "__main__":
    main()
