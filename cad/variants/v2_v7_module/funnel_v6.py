#!/usr/bin/env python3
"""Funnel v6 "paddle": a round funnel bowl with a tube spout, for the beam break (7 Dec).

    python cad/variants/v2_v7_module/funnel_v6.py

Replaces chute v5 (the 37° slide). Same lip, same 37° floor line, same beam-break sensors and pads,
same electronics floor (posts at x ±96) or V7 lower body (x ±72).

No pill cup (7 Dec): the pills drop from the lip straight into the scale's tray, so the user picks
them out of the tray (sim.v7_funnel_beam with the cup off: every pill comes to rest on the tray
alone, at its front).

Shape
- **Bowl:** a round rim RIM_R under the deck, with straight-line walls from every point on the
  rim down to the throat. Its back line is the 37° floor of the old chute; every other line is
  steeper, so nothing rests on it.
  - Measured with sim.v7_drop: the pills from all six modules cross the rim height within 16 mm
    of the centre, so the rim has a wide margin.
- **Tube:** a 26 × 12.5 rounded tube (the "handle") from the throat down to the lip.
  - It is closed (roofed) where the front panel leaves room (s ≥ S_ROOF) and an open U below that.
  - The roof is the old hood, so pills cannot skip high over the beam.
- **Beam break:** the v5 Adafruit 2167 pads, on the tube's side walls at BEAM_S.
- **Mounting:**
  - Two ears level with the rim (at the side posts' y 16) rest on the two uprights of a flat
    cradle. The cradle's bar sits on both side posts (one M3 into each post insert, as the yoke).
  - One countersunk M3 from above through each ear into an M3 × 6 insert in the upright.
- **Printing:** floor down (rotate −37° about x), tree supports from the build plate only. The
  only overhang over the part itself is the tube roof, which bridges 26 mm.

Frame: enclosure frame, mm (deck top z 0, +y to the back). s runs up the floor from the lip, n
along the floor normal (into the funnel), as in chute.py.
"""
from __future__ import annotations

import importlib.util
import math
import os
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
os.environ.setdefault("CHUTE_BEAM", "1")
_s = importlib.util.spec_from_file_location("chute", HERE / "chute.py")
CH = importlib.util.module_from_spec(_s)
sys.modules["chute"] = CH
_s.loader.exec_module(CH)

OUT = HERE / os.environ.get("FUNNEL_OUT", "funnel_v6")
O, E_B, N, S, C, T = CH.O, CH.E_B, CH.N, CH.S, CH.C, CH.T
X = cq.Vector(1, 0, 0)
TOP_Z = CH.TOP_Z                                  # −6.5, 1.5 under the deck
S_TOP = (TOP_Z - CH.LIP_Z) / S                    # where the floor line meets the rim height
Y_BACK = CH.LIP_Y + S_TOP * C                     # 33.3

RIM_R = float(os.environ.get("RIM_R", "48.0"))    # bowl rim radius (inside); 48: the front wall prints without support
RIM_YC = Y_BACK - RIM_R                           # rim centre: the rim's back point is on the floor line
S_T = float(os.environ.get("S_THROAT", "70.0"))   # throat (bowl → tube), slope distance from the lip
W_IN, H_IN = 26.0, CH.HOOD_G                      # tube inside: width (as the v5 lip), height (the v5 hood)
R_BOT, R_TOP = 2.0, 5.0                           # tube inside corner radii (floor, roof)
S_ROOF = float(os.environ.get("S_ROOF", "32.0"))  # roof only above this: the front panel bay is over the rest
TOP_GAP = 0.3                                     # open part's wall tops under the keepout's corners
Z_EXT = 2.0                                       # surfaces run past the rim, then are cut at TOP_Z


def P(s, x, n):
    return O + E_B * s + X * x + N * n


# ------------------------------------------------------------------ profiles
def _segments(off=0.0):
    """Tube profile (inside, grown by off) in (x, n) as 10 segments, from the floor centre toward +x,
    round and back: floor, corner, wall, corner, roof (right half), then the left half. Each is
    (kind, data) with kind "line" (a, b) or "arc" (centre, r, a0, a1 in degrees from +x toward +n)."""
    w, rb, rt, n0, n1 = W_IN / 2 + off, R_BOT + off, R_TOP + off, -off, H_IN + off
    return [("line", ((0.0, n0), (w - rb, n0))),
            ("arc", ((w - rb, n0 + rb), rb, -90.0, 0.0)),
            ("line", ((w, n0 + rb), (w, n1 - rt))),
            ("arc", ((w - rt, n1 - rt), rt, 0.0, 90.0)),
            ("line", ((w - rt, n1), (0.0, n1))),
            ("line", ((0.0, n1), (-(w - rt), n1))),
            ("arc", ((-(w - rt), n1 - rt), rt, 90.0, 180.0)),
            ("line", ((-w, n1 - rt), (-w, n0 + rb))),
            ("arc", ((-(w - rb), n0 + rb), rb, 180.0, 270.0)),
            ("line", ((-(w - rb), n0), (0.0, n0)))]


def _seg_pt(seg, t):
    kind, d = seg
    if kind == "line":
        (ax, an), (bx, bn) = d
        return ax + (bx - ax) * t, an + (bn - an) * t
    (cx, cn), r, a0, a1 = d
    a = math.radians(a0 + (a1 - a0) * t)
    return cx + r * math.cos(a), cn + r * math.sin(a)


def _psi(x, n):
    """Ray angle of a profile point seen from the profile centre (0, H_IN/2): 0 toward the floor, 90° +x."""
    return math.atan2(x, -(n - H_IN / 2)) % (2 * math.pi)


def _seg_edge(seg, s):
    """The segment as an exact 3D edge (line or circular arc) in the cross-section at s."""
    q = lambda t: P(s, *_seg_pt(seg, t))
    if seg[0] == "line":
        return cq.Edge.makeLine(q(0), q(1))
    return cq.Edge.makeThreePointArc(q(0), q(0.5), q(1))


def _psi_u(x, n, left):
    """_psi, unwrapped along the profile: the left half (segments 5–9) runs from 180° to 360°."""
    p = _psi(x, n)
    return p + 2 * math.pi if left and p < math.pi else p


def _profile_hit(psi, off=0.0):
    """Where the ray at psi from the profile centre leaves the profile grown by off (psi grows
    monotonically along each segment: the profile is convex round its centre)."""
    psi %= 2 * math.pi
    for k, seg in enumerate(_segments(off)):
        f = lambda t: _psi_u(*_seg_pt(seg, t), k >= 5)
        if f(0) - 1e-12 <= psi <= f(1) + 1e-12:
            lo, hi = 0.0, 1.0
            for _ in range(60):
                mid = (lo + hi) / 2
                lo, hi = (mid, hi) if f(mid) < psi else (lo, mid)
            return _seg_pt(seg, (lo + hi) / 2)
    raise ValueError(psi)


def rim_pt(phi, z=TOP_Z):
    """Inside rim at angle phi (0 at the back, toward +x)."""
    return cq.Vector(RIM_R * math.sin(phi), RIM_YC + RIM_R * math.cos(phi), z)


def _extend(a, b, z):
    """Point on line b→a (rim a, throat b) at height z."""
    k = (z - b.z) / (a.z - b.z)
    return b + (a - b) * k


def generator(psi, off):
    """The wall line at ray angle psi: (rim point at TOP_Z, throat point), inside (off 0) or outside
    (off T: the outside throat, and the inside rim moved T along the wall normal)."""
    rim = rim_pt(psi)
    thr_i = P(S_T, 0, 0) + X * _profile_hit(psi)[0] + N * _profile_hit(psi)[1]
    if off == 0.0:
        return rim, thr_i
    x, n = _profile_hit(psi, off)
    thr_o = P(S_T, x, n)
    tng = cq.Vector(math.cos(psi), -math.sin(psi), 0)
    nrm = (thr_i - rim).cross(tng).normalized()
    if nrm.dot(rim - cq.Vector(0, RIM_YC, TOP_Z)) < 0:
        nrm = -nrm
    return _extend(rim + nrm * off, thr_o, TOP_Z), thr_o


# ------------------------------------------------------------------ the wall
J = 24              # points per segment on the rim splines
S_END = -15.0       # the tube runs past the lip; cut at the lip plane below


def _rim_edge(k, seg, off):
    """Top edge (at Z_EXT) of the bowl face over throat segment k: each throat point is joined to the
    rim at its own ray angle, so the bowl turns smoothly into the tube."""
    def top(t):
        x, n = _seg_pt(seg, t)
        rim, _ = generator(_psi_u(x, n, k >= 5), off)
        thr = P(S_T, x, n)
        return _extend(rim, thr, Z_EXT)
    ts = [j / J for j in range(J + 1)]
    pts = [top(t) for t in ts]
    h = 1e-4
    t0 = (top(h) - top(0)) * (1 / h)
    t1 = (top(1) - top(1 - h)) * (1 / h)
    return cq.Edge.makeSpline(pts, tangents=[t0, t1], parameters=ts, scale=False)


def _prism(edge, vec):
    from OCP.BRepPrimAPI import BRepPrimAPI_MakePrism
    return cq.Shape.cast(BRepPrimAPI_MakePrism(edge.wrapped, vec.wrapped).Shape())


def _skin(off):
    """Faces of one side of the wall (inside off 0, outside off T): the bowl's ruled faces, one per
    profile segment, and the tube's exact planes and cylinders; with the edges of its top (Z_EXT)
    and end (S_END) rings."""
    faces, top, end = [], [], []
    down = E_B * (S_END - S_T)
    for k, seg in enumerate(_segments(off)):
        e_thr = _seg_edge(seg, S_T)
        e_top = _rim_edge(k, seg, off)
        faces += [cq.Face.makeRuledSurface(e_top, e_thr), _prism(e_thr, down)]
        top.append(e_top)
        end.append(_seg_edge(seg, S_END))
    return faces, top, end


def _sew(faces):
    from OCP.BRepBuilderAPI import BRepBuilderAPI_Sewing
    sew = BRepBuilderAPI_Sewing(1e-3)
    for f in faces:
        sew.Add(f.wrapped)
    sew.Perform()
    sol = cq.Solid.makeSolid(cq.Shape.cast(sew.SewedShape()))
    if sol.Volume() < 0:
        sol = cq.Solid(sol.wrapped.Reversed())
    return sol.fix()


def _wire(edges):
    return cq.Wire.assembleEdges(edges)


def _wall_solid():
    """The funnel wall as one solid sewn from its faces, with no boolean between bowl and tube or
    inside and outside (those were not reliable with the bowl's ruled B-spline faces):
    - bowl: ruled faces from the rim (extended to Z_EXT) to the throat, one per profile segment;
    - tube: the throat's lines and arcs swept straight down the floor (exact planes and cylinders);
    - flat rings closing the top (cut at TOP_Z later) and the tube end (cut at the lip later)."""
    fi, ti, ei = _skin(0.0)
    fo, to, eo = _skin(T)
    caps = [cq.Face.makeFromWires(_wire(to), [_wire(ti)]), cq.Face.makeFromWires(_wire(eo), [_wire(ei)])]
    return _sew(fi + fo + caps)


def _filled(off):
    """Everything inside the skin at off (the wall's outside for off T), as one solid."""
    f, t, e = _skin(off)
    return _sew(f + [cq.Face.makeFromWires(_wire(t)), cq.Face.makeFromWires(_wire(e))])


def _box_sxn(s0, s1, x0, x1, n0, n1):
    """Box in the floor frame."""
    pl = cq.Plane(origin=P(s0, x0, n0), xDir=X, normal=N)
    return cq.Workplane(pl).center((x1 - x0) / 2, (s1 - s0) / 2).rect(x1 - x0, s1 - s0).extrude(n1 - n0)


def lip_trim():
    """Vertical cut at the lip (as v5): nothing of the funnel overhangs the tray's front part."""
    return cq.Workplane("XY").box(400, 100, 300, centered=(True, False, True)).translate((0, CH.LIP_Y - 100, -60))


# ------------------------------------------------------------------ beam break (as v5, on the tube)
BEAM_S = float(os.environ.get("FUNNEL_BEAM_S", "36.0"))   # lens centre, slope distance from the lip: 4 mm under the roof (sim, README)
BEAM_H = float(os.environ.get("FUNNEL_BEAM_H", "3.0"))    # above the floor
PAD_S0 = BEAM_S - CH.LENS_TO_END - CH.PAD_MARGIN
PAD_S1 = BEAM_S - CH.LENS_TO_END + CH.SENS_LEN + CH.PAD_MARGIN
XS = max(W_IN / 2 + T, W_IN / 2 + CH.LENS_DEPTH + 1.2, W_IN / 2 + CH.DOWEL_DEPTH + 1.2)   # pad face |x| (17.5)
PAD_TOP = BEAM_H + CH.SENS_W / 2 + CH.PAD_MARGIN


def beam_points():
    return P(BEAM_S, 0, BEAM_H), P(BEAM_S + CH.LENS_TO_HOLE, 0, BEAM_H)


def beam_pads(body):
    """A flat pad (⟂ x) on each side wall of the tube, with the lens pocket, the LED hole through the
    wall and the dowel's blind socket, as on chute v5."""
    for sd in (-1, 1):
        x0, x1 = sorted((sd * W_IN / 2, sd * XS))
        body = body.union(_box_sxn(PAD_S0, PAD_S1, x0, x1, -T, PAD_TOP))
    lens, hole = beam_points()
    for sd in (-1, 1):
        ax = cq.Vector(-sd, 0, 0)                                  # from the pad face inward
        face = lambda p: cq.Vector(sd * (XS + 0.05), p.y, p.z)
        body = body.cut(CH._teardrop(face(lens), ax, N, CH.LENS_POCKET_D / 2, CH.LENS_RING_DEPTH + 0.05))
        body = body.cut(CH._teardrop(face(lens), ax, N, CH.LED_POCKET_D / 2, XS + 1))       # into the tube
        body = body.cut(CH._teardrop(face(hole), ax, N, CH.DOWEL_SOCKET_D / 2, CH.DOWEL_DEPTH + 0.05))
    return body


def beam_parts():
    """Stand-ins for checks and the assembly: housings (lens ring and LED), dowels, caps."""
    lens, hole = beam_points()
    out = {}
    for sd, nm in ((-1, "emitter"), (1, "receiver")):
        ax = cq.Vector(sd, 0, 0)
        cyl = lambda p, r, l, d=ax: cq.Workplane(cq.Plane(origin=p, xDir=CH._any_perp(d), normal=d)).circle(r).extrude(l)
        hb = _box_sxn(BEAM_S - CH.LENS_TO_END, BEAM_S - CH.LENS_TO_END + CH.SENS_LEN,
                      *sorted((sd * XS, sd * (XS + CH.SENS_T))), BEAM_H - CH.SENS_W / 2, BEAM_H + CH.SENS_W / 2)
        lens0 = cq.Vector(sd * XS, lens.y, lens.z)
        hb = hb.union(cyl(lens0, 4.0, 1.02, -ax)).union(cyl(lens0 - ax * 1.02, 1.5, 2.15, -ax))
        hole0 = cq.Vector(sd * XS, hole.y, hole.z)
        out[f"ir_{nm}_adafruit2167"] = hb.cut(cyl(hole0 - ax * 0.1, 1.2, CH.SENS_T + 0.2))
        out[f"dowel_{nm}"] = cyl(hole0 - ax * CH.DOWEL_DEPTH, CH.DOWEL_D / 2, CH.DOWEL_DEPTH + CH.SENS_T + 3.0)
        out[f"dowel_cap_{nm}"] = cyl(hole0 + ax * CH.SENS_T, 3.0, 4.0)
    return out


# ------------------------------------------------------------------ ears and cradle
EAR_Y = 16.0          # the side posts' plane (posts at x ±96 or ±72, y 16)
EAR_X = 46.0          # ear screw, |x|: just outside the rim (outer rim at y 16: |x| 39.3)
EAR_W = 12.0          # ear width along y
EAR_T = 4.5           # ear thickness; its top is the rim's (TOP_Z), so it adds nothing under the deck
EAR_R = 6.0           # ear end radius
UP_X0 = 40.5          # cradle upright's inner face |x| (1.2 mm outside the rim at y 16)


def ears(body):
    """Two ears level with the rim at y 16, one countersunk M3 down through each into the cradle's
    insert. Each ear sits on its cradle upright right up to the bowl (no gusset: at y 16 the bowl's
    outside falls only about 22° across, so a 45° gusset would run on under the bowl)."""
    z0 = TOP_Z - EAR_T
    cav = cq.Workplane(obj=_filled(0.0))
    for sd in (-1, 1):
        ear = (cq.Workplane("XY").workplane(offset=z0).center(sd * (EAR_X + 28) / 2, EAR_Y)
               .rect(EAR_X - 28, EAR_W).extrude(EAR_T + 0.5)
               .union(cq.Workplane("XY").workplane(offset=z0).center(sd * EAR_X, EAR_Y).circle(EAR_R).extrude(EAR_T + 0.5)))
        body = body.union(ear.cut(cav))
        hole = cq.Workplane("XY").workplane(offset=z0 - 1).center(sd * EAR_X, EAR_Y).circle(CH.M3_CLEAR / 2).extrude(EAR_T + 3)
        csk = cq.Solid.makeCone(CH.CSK_D / 2, CH.M3_CLEAR / 2, (CH.CSK_D - CH.M3_CLEAR) / 2,
                                cq.Vector(sd * EAR_X, EAR_Y, TOP_Z), cq.Vector(0, 0, -1))
        body = body.cut(hole).cut(cq.Workplane(obj=csk)).cut(
            cq.Workplane("XY").workplane(offset=TOP_Z).center(sd * EAR_X, EAR_Y).circle(CH.CSK_D / 2).extrude(2))
    return body


BAR_H = 8.0           # cradle bar on the post tops (as the yoke)
POST_Z = -59.0        # post tops
FOOT_R = 7.0          # bar end past each post screw
INSERT_DEPTH = 7.0    # M3 × 6 heat-set insert in each upright's top


def cradle(post_x: float):
    """Flat cradle in the posts' plane (y 11..21, printed on its +y face): a bar on both post tops
    (one M3 from above into each post's insert, as the yoke) and two uprights up to the funnel's ears,
    each with a heat-set insert for the ear screw."""
    y0, y1 = EAR_Y - 5.0, EAR_Y + 5.0
    z_top = TOP_Z - EAR_T                         # under the ear
    xo = post_x + FOOT_R
    zb = POST_Z + BAR_H
    xz = lambda pts: cq.Workplane("XZ", origin=(0, y1, 0)).polyline(pts).close().extrude(y1 - y0)
    body = xz([(-xo, POST_Z), (xo, POST_Z), (xo, zb), (-xo, zb)])
    for sd in (-1, 1):
        x_in, x_out = sd * UP_X0, sd * (EAR_X + EAR_R)
        gx = sd * min(abs(x_out) + (z_top - 12 - zb), post_x - FOOT_R - 2)     # 45° gusset foot on the bar
        body = body.union(xz([(x_in, POST_Z), (x_out, POST_Z), (gx, zb), (x_out, z_top - 12), (x_out, z_top),
                              (x_in, z_top)]))
    body = body.edges("|Y").fillet(1.0)
    up = cq.Vector(0, -1, 0)          # printed on its +y face: the roof of a horizontal hole points to −y
    for sd in (-1, 1):
        body = body.cut(CH._teardrop(cq.Vector(sd * post_x, EAR_Y, POST_Z - 1), cq.Vector(0, 0, 1), up,
                                     CH.M3_CLEAR / 2, BAR_H + 2))
        body = body.cut(CH._teardrop(cq.Vector(sd * EAR_X, EAR_Y, z_top + 0.01), cq.Vector(0, 0, -1), up,
                                     CH.INSERT_HOLE / 2, INSERT_DEPTH))
    return body.cut(CH._keepout())


def funnel_body(pads=True, with_ears=True):
    body = cq.Workplane(obj=_wall_solid())
    # open U below S_ROOF (the front panel bay is over it): roof and roof corners off, straight walls
    # back up to H_IN
    body = body.cut(_box_sxn(S_END - 1, S_ROOF, -30, 30, H_IN - R_TOP, 40))
    for sd in (-1, 1):
        x0, x1 = sorted((sd * W_IN / 2, sd * (W_IN / 2 + T)))
        body = body.union(_box_sxn(S_END - 1, S_ROOF, x0, x1, H_IN - R_TOP - 1.0, H_IN))
    # wall tops in the open part: one straight line under the front panel bay's steps (the keepout's
    # corners at y −112, z −102 and y −100, z −98), not a stepped edge
    k = 1 / math.sqrt(10)
    slope = cq.Workplane(cq.Plane(origin=cq.Vector(0, -100.0, -98.0 - TOP_GAP), xDir=X,
                                  normal=cq.Vector(0, -k, 3 * k))).rect(200, 400).extrude(100)
    body = body.cut(slope.intersect(_box_sxn(S_END - 1, S_ROOF, -40, 40, 0.5, 60)))
    if pads:
        body = beam_pads(body)
    if with_ears:
        body = ears(body)
    body = body.cut(lip_trim()).cut(CH._keepout())
    # lip: the floor's underside ends square to the floor at s 0 (as v5), over the back of the tray's pocket
    body = body.cut(_box_sxn(S_END - 1, 0.0, -40, 40, -10, 0.0))
    return body


def main():
    """Writes funnel_v6/: the funnel, the cradles, beam-break stand-ins, the set as one STEP, and a
    manifest with print orientations."""
    import json
    OUT.mkdir(parents=True, exist_ok=True)
    fun = funnel_body()
    parts = {"funnel": (fun, [-CH.FLOOR_DEG, 0, 0], "floor down; tree supports from the build plate only"),
             "cradle_post96": (cradle(96.0), [-90, 0, 0], "on its +y (back) face"),
             "cradle_post72": (cradle(72.0), [-90, 0, 0], "on its +y (back) face")}
    man = dict(variant="v2_v7_module", pill="funnel_v6", beam_s=BEAM_S, beam_h=BEAM_H, parts=[])
    for n, (shape, rot, how) in parts.items():
        v = shape.val()
        assert v.isValid() and len(shape.solids().vals()) == 1, n
        cq.exporters.export(shape, str(OUT / f"{n}.step"))
        cq.exporters.export(shape, str(OUT / f"{n}.stl"), tolerance=0.02, angularTolerance=0.08)
        bb = v.BoundingBox()
        print(f"{n}: x {bb.xmin:.1f}..{bb.xmax:.1f} y {bb.ymin:.1f}..{bb.ymax:.1f} z {bb.zmin:.1f}..{bb.zmax:.1f} "
              f"vol {v.Volume():.0f} mm³")
        man["parts"].append(dict(name=n, stl=f"{n}.stl", step=f"{n}.step", print_rotation=rot, bed=how))
    stand = beam_parts()
    for n, shape in stand.items():   # not printed except the caps (same as chute v5's)
        cq.exporters.export(shape, str(OUT / f"{n}.stl"), tolerance=0.02, angularTolerance=0.08)
        cq.exporters.export(shape, str(OUT / f"{n}.step"))
    for f in ("pill_cup.step", "pill_cup.stl"):   # 7 Dec: no cup with this funnel (the sim keys off this file)
        (OUT / f).unlink(missing_ok=True)
    # the set in the enclosure frame, for Onshape: insert at the origin of the V7 housing
    asm = cq.Assembly(name="funnel_v6_set")
    blue, pink, dark = cq.Color(0.55, 0.75, 0.95), cq.Color(0.95, 0.55, 0.65), cq.Color(0.15, 0.15, 0.15)
    asm.add(fun, name="funnel", color=blue)
    asm.add(parts["cradle_post96"][0], name="cradle_post96", color=pink)
    for n, shape in stand.items():
        asm.add(shape, name=n, color=dark if n.startswith("ir_") else pink)
    asm.save(str(OUT / "funnel_v6_set.step"))
    (OUT / "manifest.json").write_text(json.dumps(man, indent=2))


if __name__ == "__main__":
    main()
