#!/usr/bin/env python3
"""One-piece yoke that replaces the chute's left and right brackets (6 Dec).

    python cad/variants/v2_v7_module/chute_yoke.py

Why: each side bracket held the chute with one screw into one post and one screw into a rib,
and the two side screws are on one line (x, at y 16). Every joint was a pivot, so the chute
could rock about that line and swing sideways on the posts: the team's print leaned right.

The yoke is one flat part in the plane of the two posts (y = 16):
- a cross bar on both post tops (one M3 from above into each post's insert, as before), so it
  cannot turn on either post;
- a saddle the chute floor rests on, its top cut to the floor's 37° underside;
- two cheeks flat against the chute's two side ribs, each with an M3 heat-set insert for the
  existing countersunk screw from inside the trough, so the chute is clamped side to side.
Uses the same chute, ribs and screws as v4/v5. The front bracket is unchanged.
Two versions: posts at x ±72 (V7 lower body) and x ±96 (cad/variants/v7_floor_elec).
Print: on its +y face (the saddle's slope then faces up), no supports.
"""
from __future__ import annotations

import importlib.util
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

OUT = HERE / "chute_v5_beam"
Y0, Y1 = 11.0, 21.0          # the side brackets' plane (post y 16 ± 5)
BAR_H = 8.0                  # cross bar height above the post tops (= the old brackets' foot)
CHEEK_W = 10.0               # cheek width outside the rib face
CHEEK_CLEAR = 0.2            # each side, so the chute drops in between the cheeks; the screws pull the ribs tight
FOOT_R = 7.0                 # foot half-length around each post screw
SADDLE_GAP = 0.0             # the floor rests on the saddle
TOP_LIMIT = -7.5             # stay under the deck (z -5) like the old brackets
WIN_R = 3.0                  # lightening windows: corner radius


def _xz(pts, y0=Y0, y1=Y1):
    return cq.Workplane("XZ", origin=(0, y1, 0)).polyline(pts).close().extrude(y1 - y0)


def yoke(post_x: float):
    side = [p for p in CH.POSTS if p["kind"] == "arm"]
    q, s, h = CH.joint_point(side[0])
    zm = side[0]["z"]                                  # post top
    x_face = abs(q.x) + side[0]["rib_out"] + CHEEK_CLEAR   # cheek inner face
    zt = min(q.z + 7.0, TOP_LIMIT)                     # cheek top
    xo = post_x + FOOT_R
    # cross bar on both posts
    bar = _xz([(-xo, zm), (xo, zm), (xo, zm + BAR_H), (-xo, zm + BAR_H)])
    # cheeks with a 45° gusset down to the bar on their outer side
    for sd in (-1, 1):
        xf, xc = sd * x_face, sd * (x_face + CHEEK_W)
        g = sd * (x_face + CHEEK_W + (zt - 10 - (zm + BAR_H)))   # gusset foot on the bar
        g = sd * min(abs(g), post_x - FOOT_R - 2)
        bar = bar.union(_xz([(xf, zm), (xc, zm), (g, zm + BAR_H), (xc, zt - 10), (xc, zt), (xf, zt)]))
    # saddle: everything between the cheeks below the chute floor's underside
    sad = _xz([(-x_face, zm), (x_face, zm), (x_face, zt), (-x_face, zt)])
    under = cq.Workplane(cq.Plane(origin=CH.O + CH.N * (-CH.T - SADDLE_GAP), xDir=cq.Vector(1, 0, 0), normal=CH.N)
                         ).rect(400, 400).extrude(200)
    body = bar.union(sad.cut(under))          # only the saddle is cut to the floor; the cheeks rise past it
    # lightening windows in the saddle (through y, so they print as vertical walls)
    top_c = body.intersect(_xz([(-0.1, zm), (0.1, zm), (0.1, 0), (-0.1, 0)])).val().BoundingBox().zmax
    for sd in (-1, 1):
        x0, x1 = sd * 6.0, sd * (x_face - 6.0)
        z0, z1 = zm + BAR_H + 4.0, top_c - 8.0
        if z1 - z0 > 2 * WIN_R + 1:
            w = (cq.Workplane("XZ", origin=(0, Y1 + 1, 0)).center((x0 + x1) / 2, (z0 + z1) / 2)
                 .rect(abs(x1 - x0), z1 - z0).extrude(Y1 - Y0 + 2).edges("|Y").fillet(WIN_R))
            body = body.cut(w)
    # post screws: vertical M3 clearance through the bar, head on the bar top
    up = cq.Vector(0, -1, 0)          # printed on its +y face: the roof of a horizontal hole points to -y
    for sd in (-1, 1):
        body = body.cut(CH._teardrop(cq.Vector(sd * post_x, 16.0, zm - 1), cq.Vector(0, 0, 1), up, CH.M3_CLEAR / 2, BAR_H + 2))
        # insert for the countersunk screw from inside the trough (same point as the old brackets)
        body = body.cut(CH._teardrop(cq.Vector(sd * (x_face - 0.01), q.y, q.z), cq.Vector(sd, 0, 0), up, CH.INSERT_HOLE / 2, 6.5))
    return body.cut(CH._keepout())


def main():
    for px in (72.0, 96.0):
        y = yoke(px)
        n = f"yoke_post{int(px)}"
        cq.exporters.export(y, str(OUT / f"{n}.step"))
        cq.exporters.export(y, str(OUT / f"{n}.stl"), tolerance=0.02, angularTolerance=0.08)
        bb = y.val().BoundingBox()
        print(f"{n}: x {bb.xmin:.1f}..{bb.xmax:.1f} y {bb.ymin:.1f}..{bb.ymax:.1f} z {bb.zmin:.1f}..{bb.zmax:.1f} "
              f"vol {y.val().Volume():.0f} solids {len(y.solids().vals())}")


if __name__ == "__main__":
    main()
