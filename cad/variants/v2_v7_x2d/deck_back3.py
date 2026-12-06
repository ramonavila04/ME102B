#!/usr/bin/env python3
"""X2D deck for three modules at the back only (7 Dec): positions 1, 2 and 6 (MOD_ANGLES 90°, 150°, 30°,
the half away from the front panel). The three front duct holes are filled flush and get no ear inserts.

    python cad/variants/v2_v7_x2d/deck_back3.py
"""
import importlib.util, math, sys
from pathlib import Path
import cadquery as cq

HERE = Path(__file__).resolve().parent
s = importlib.util.spec_from_file_location("x2d", HERE / "build.py"); X = importlib.util.module_from_spec(s); s.loader.exec_module(X)
KEEP = (0, 1, 5)            # module indices (MOD_ANGLES 90, 150, 30)
DUCT_R = 10.1               # the duct hole is a r 10 lobe of the central opening, centred at MOD_R
INNER_R = 62.0              # keep the central opening (lobes start at r 62)


def deck_back3():
    deck, _, _, _ = X.Ly.v7_enclosure_pieces()
    d = cq.Workplane(obj=deck)
    bb = deck.BoundingBox()
    for k in range(6):
        a = math.radians(X.m.MOD_ANGLES[k])
        if k in KEEP:
            for sx in (-1, 1):
                hole = cq.Workplane("XY").workplane(offset=-6).center(sx * X.EAR_X, X.EAR_Y).circle(X.DECK_INSERT_HOLE / 2).extrude(7)
                d = d.cut(X.a7.to_enclosure(hole, k))
        else:
            plug = (cq.Workplane("XY").workplane(offset=bb.zmin).center(X.m.MOD_R * math.cos(a), X.m.MOD_R * math.sin(a))
                    .circle(DUCT_R).extrude(bb.zmax - bb.zmin))
            plug = plug.cut(cq.Workplane(obj=cq.Solid.makeCylinder(INNER_R, bb.zmax - bb.zmin + 2, cq.Vector(0, 0, bb.zmin - 1))))
            d = d.union(plug)
    return d


if __name__ == "__main__":
    d = deck_back3()
    out = HERE / "parts"
    cq.exporters.export(d, str(out / "deck_x2d_back3.stl"), tolerance=0.03, angularTolerance=0.08)
    cq.exporters.export(d, str(out / "deck_x2d_back3.step"))
    print("solids", len(d.solids().vals()), "volume", round(d.val().Volume()))
