#!/usr/bin/env python3
"""V7 lower body with a floor laid out for the electronics (5 Dec).

    python cad/variants/v7_floor_elec/build.py

Starts from the V7 enclosure's lower body (cad/onshape/V7_Pill_Dispenser_Heat_Inserts.step) as the
X2D build splits it (cad/variants/v2_v7_x2d: rear body + front lobe, dovetail joint at y −90),
and changes only the rear body:

- **Two full-size breadboards** (BB830, assumed 165.1 × 54.6 mm; pocket BB_L × BB_W) lie long
  side left-right, one in front of the other: board A (display Feather, front panel, scale) at
  y BOARD_Y[0], board B (motor Feather and drivers) at BOARD_Y[1]. Low corner stops locate them.
  They leave a LANE_W harness lane between them and an area behind B for the 12 V parts
  (fuse, ground block, buck converter).
- **Side funnel posts moved out** from x ±72 to x ±POST_X (same y, same height, same insert at the
  top). On the V7 floor they stand where the boards go; only one board fits between them. The
  chute's two side brackets get a longer arm (built here); its front post and bracket are unchanged.
  The original V7 funnel does not fit the moved posts: use the chute (cad/variants/v2_v7_module/chute.py).
- **Zip-tie anchors** on the floor: along the lane, to the front panel and load cell, beside each
  board end (motor and beam-break leads come down the sides), and behind board B.
- **Rear wall openings:** two slots for the Feathers' USB cables and a Ø11 hole for a panel-mount
  12 V barrel jack.
Everything prints floor down without supports (the openings have 45° roofs, the anchors' tunnels
are 4.6 mm bridges).
"""
from __future__ import annotations

import importlib.util
import math
import os
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
OUT = HERE / "parts"


def _load(name, path):
    s = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(s)
    sys.modules[name] = mod
    s.loader.exec_module(mod)
    return mod


X = _load("x2d", ROOT / "cad" / "variants" / "v2_v7_x2d" / "build.py")
Ly = X.Ly
os.environ.setdefault("CHUTE_BEAM", "1")
CH = _load("chute", ROOT / "cad" / "variants" / "v2_v7_module" / "chute.py")

FLOOR_TOP = X.FLOOR_TOP                # −157
OLD_POST_X, POST_Y, POST_TOP = 72.0, 16.0, -59.0
POST_X = 96.0                          # 4.75 mm from board B's corner, 2.3 mm from the wall columns' fillets
POST_CUT_R = 9.5                       # post plus its base fillet
BB_L, BB_W, BB_H = 166.1, 55.6, 9.5    # pocket (board + 0.5 each way); board height for checks
BOARD_Y = (-33.0, 36.5)                # board centres; lane between them 13.9 mm
STOP_LEG, STOP_T, STOP_H = 12.0, 2.0, 5.0
ANCHOR = (8.0, 6.0, 4.6)               # along the bundle, across, height
TIE_W, TIE_H = 4.6, 2.2                # zip-tie tunnel (ties up to 3.6 × 1.2)
# (x, y, bundle direction in degrees from +x)
ANCHORS = [(-70, 1.75, 0), (-25, 1.75, 0), (25, 1.75, 0), (70, 1.75, 0),          # lane
           (-92, -40, 90), (92, -40, 90), (-90, 50, 90), (90, 46, 90),          # board ends
           (-40, -76, 0), (52, -70, 0),                                          # to the front panel / scale
           (-40, 80, 0), (40, 80, 0)]                                            # 12 V area
# rear wall openings: (angle from +y toward +x in degrees, width, height, z centre, kind)
OPENINGS = [(-22.0, 12.0, 8.0, -149.0, "slot"), (-36.0, 12.0, 8.0, -149.0, "slot"),
            (26.0, 11.0, 11.0, -146.0, "round")]


_V7_PIECES = Ly.v7_enclosure_pieces


def lower_body():
    _, _, lower, _ = _V7_PIECES()
    return cq.Workplane(obj=lower)


def _cyl(x, y, r, z0, z1):
    return cq.Workplane("XY").workplane(offset=z0).center(x, y).circle(r).extrude(z1 - z0)


def move_posts(body):
    for sd in (-1, 1):
        reg = _cyl(sd * OLD_POST_X, POST_Y, POST_CUT_R, FLOOR_TOP, POST_TOP + 0.5)
        post = body.intersect(reg)
        body = body.cut(reg)
        body = body.union(post.translate((sd * (POST_X - OLD_POST_X), 0, 0)))
    return body


def stops(body):
    for yc in BOARD_Y:
        for sx in (-1, 1):
            for sy in (-1, 1):
                x0, y0 = sx * BB_L / 2, sy * BB_W / 2 + yc        # pocket corner
                a = X.m._box(*sorted((x0, x0 - sx * STOP_LEG)), *sorted((y0, y0 + sy * STOP_T)), FLOOR_TOP - 0.2, FLOOR_TOP + STOP_H)
                b = X.m._box(*sorted((x0, x0 + sx * STOP_T)), *sorted((y0 + sy * STOP_T, y0 - sy * STOP_LEG)), FLOOR_TOP - 0.2, FLOOR_TOP + STOP_H)
                body = body.union(a.union(b).edges(">Z").chamfer(0.6))
    return body


def anchor(x, y, ang):
    a, c, h = ANCHOR
    blk = cq.Workplane("XY").workplane(offset=FLOOR_TOP - 0.2).rect(a, c).extrude(h + 0.2).edges(">Z").chamfer(1.0)
    tun = cq.Workplane("XY").workplane(offset=FLOOR_TOP - 0.01).rect(TIE_W, c + 2).extrude(TIE_H)
    return blk.cut(tun).rotate((0, 0, 0), (0, 0, 1), ang).translate((x, y, 0))


def openings(body):
    for ang, w, h, zc, kind in OPENINGS:
        t = math.radians(ang)
        d = cq.Vector(math.sin(t), math.cos(t), 0)
        pl = cq.Plane(origin=d * 100.0 + cq.Vector(0, 0, zc), xDir=cq.Vector(math.cos(t), -math.sin(t), 0), normal=d)
        if kind == "round":
            r = w / 2
            prof = cq.Workplane(pl).circle(r).extrude(20)
            roof = cq.Workplane(pl).polyline([(-r * 0.7071, r * 0.7071), (0, r * 1.4142), (r * 0.7071, r * 0.7071)]).close().extrude(20)
            cut = prof.union(roof)
        else:
            pts = [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (0, h / 2 + w / 2), (-w / 2, h / 2)]
            cut = cq.Workplane(pl).polyline(pts).close().extrude(20)
        body = body.cut(cut)
    return body


def elec_lower():
    body = move_posts(lower_body())
    body = stops(body)
    for x, y, a in ANCHORS:
        body = body.union(anchor(x, y, a))
    return openings(body)


def side_brackets():
    keep = CH._keepout()
    out = {}
    for p in CH.POSTS:
        if p["kind"] != "arm":
            continue
        q = dict(p, x=p["side"] * POST_X)
        out[f"{p['name']}_post{int(POST_X)}"] = CH.bracket(q).cut(keep)
    return out


def standins():
    """Boards with a Feather each (not printed): for the checks and the picture."""
    out = {}
    for i, yc in enumerate(BOARD_Y):
        bb = X.m._box(-165.1 / 2, 165.1 / 2, yc - 54.6 / 2, yc + 54.6 / 2, FLOOR_TOP, FLOOR_TOP + BB_H)
        fe = X.m._box(40, 92.8, yc - 11.4, yc + 11.4, FLOOR_TOP + BB_H + 8.5, FLOOR_TOP + BB_H + 8.5 + 7.0)
        out[f"breadboard_{'AB'[i]}"] = bb
        out[f"feather_{'AB'[i]}"] = fe.translate((-120, 0, 0))   # at the board's left end
    return out


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    deck, shell, _, small = _V7_PIECES()
    new = elec_lower().val()
    Ly.v7_enclosure_pieces = lambda: (deck, shell, new, small)    # split_lower_body() reads it
    rear, front = X.split_lower_body()
    parts = {"lower_body_rear_elec": rear, **side_brackets()}
    for n, s in parts.items():
        ok, d = X.fits_bed(s)
        print(f"{n:30s} {d[0]:6.1f} x {d[1]:6.1f} x {d[2]:6.1f}  fits X2D: {ok}  solids {len(s.solids().vals())}")
        cq.exporters.export(s, str(OUT / f"{n}.stl"), tolerance=0.03, angularTolerance=0.08)
        cq.exporters.export(s, str(OUT / f"{n}.step"))
    for n, s in standins().items():
        cq.exporters.export(s, str(OUT / f"standin_{n}.stl"), tolerance=0.1)
        cq.exporters.export(s, str(OUT / f"standin_{n}.step"))


if __name__ == "__main__":
    main()
