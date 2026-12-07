#!/usr/bin/env python3
"""PETG fit set for the gearmotor's Ø3 D-shaft (2.5 across the flat), 7 Dec.

    python print/motor_shaft_fit_petg_2026-12-07/make_set.py

1. Bore coupon: a 6 mm bar (the motor gear's width) with 9 D-holes, clearance +0.18 … +0.42 on
   the diameter and across the flat (centred on +0.30), each cut exactly like the motor gear's
   bore (0.5 mm 45° lead-in at both ends). The clearance in hundredths is debossed on the front
   face under each hole.
2. Retaining rings: Ø6 D-bore rings that push onto the motor shaft next to the gear, in two
   thicknesses (1.2 in front of the gear, 0.8 behind it in the 1.0 mm gap to the mount) and three
   bores (+0.15, +0.20, +0.25: tighter than the gear, so they grip). 1, 2 or 3 notches on the
   rim give the bore.
"""
import math
from pathlib import Path
import cadquery as cq

HERE = Path(__file__).resolve().parent
SHAFT_D, SHAFT_FLAT = 3.0, 2.5          # Pololu drawing: Ø3 D-shaft, 2.5 across the flat
LEAD = 0.5                              # 45° lead-in, as make_motor_gear (MOTOR_BORE_CHAMFER)
GEAR_W = 6.0                            # motor gear width = coupon thickness


def d_hole(clear, h, x=0.0, y=0.0, lead=LEAD, z0=0.0):
    """D-shaped hole through a plate of thickness h, clearance `clear` on the diameter and across
    the flat (the gear's convention), flat toward +y, with a 45° lead-in at both ends."""
    r = SHAFT_D / 2 + clear / 2
    flat_y = SHAFT_FLAT - SHAFT_D / 2 + clear / 2          # flat face, from the shaft centre
    bore = cq.Workplane("XY").workplane(offset=z0 - 1).center(x, y).circle(r).extrude(h + 2)
    bore = bore.cut(cq.Workplane("XY").workplane(offset=z0 - 1).center(x, y + flat_y + 2).rect(8, 4).extrude(h + 2))
    if lead > 0:
        for zz, d in ((z0, 1), (z0 + h, -1)):
            cone = cq.Solid.makeCone(r + lead + 0.01, r - 0.01, lead + 0.02,
                                     cq.Vector(x, y, zz - 0.01 * d), cq.Vector(0, 0, d))
            bore = bore.union(cq.Workplane(obj=cone))
    return bore


def coupon(clears, pitch=10.0, w=12.0):
    n = len(clears)
    L = (n - 1) * pitch + 14.0
    bar = (cq.Workplane("XY").center((n - 1) * pitch / 2, 0).rect(L, w).extrude(GEAR_W)
           .edges("|Z").fillet(2.0).faces("<Z").edges().chamfer(0.4).faces(">Z").edges().chamfer(0.4))
    for i, c in enumerate(clears):
        bar = bar.cut(d_hole(c, GEAR_W, x=i * pitch))
        label = (cq.Workplane("XZ", origin=(0, -w / 2, 0)).center(i * pitch, GEAR_W / 2)
                 .text(f"{round(c * 100):02d}", 3.4, -0.5, combine=False, halign="center", valign="center"))
        bar = bar.cut(label)
    return bar


RING_OD = 6.0


def ring(clear, t, notches):
    g = cq.Workplane("XY").circle(RING_OD / 2).extrude(t).cut(d_hole(clear, t, lead=0.0))
    for k in range(notches):                 # V notches on the rim, opposite the flat (−y side)
        a = math.radians(-90 + (k - (notches - 1) / 2) * 55)
        cx, cy = (RING_OD / 2) * math.cos(a), (RING_OD / 2) * math.sin(a)
        v = (cq.Workplane("XY").workplane(offset=-1).center(cx, cy)
             .transformed(rotate=(0, 0, math.degrees(a) + 45)).rect(0.75, 0.75).extrude(t + 2))   # 0.53 deep
        g = g.cut(v)
    return g


def main():
    clears = [0.18, 0.21, 0.24, 0.27, 0.30, 0.33, 0.36, 0.39, 0.42]
    cp = coupon(clears)
    cq.exporters.export(cp, str(HERE / "07_shaft_bore_coupon_PETG_018_to_042.stl"), tolerance=0.005, angularTolerance=0.05)
    cq.exporters.export(cp, str(HERE / "step" / "07_shaft_bore_coupon_PETG_018_to_042.step"))
    plate, asm = None, cq.Assembly(name="shaft_rings")
    rows = [(1.2, 0.15, 1), (1.2, 0.20, 2), (1.2, 0.25, 3), (0.8, 0.15, 1), (0.8, 0.20, 2), (0.8, 0.25, 3)]
    for j, (t, c, n) in enumerate(rows):
        r = ring(c, t, n)
        asm.add(r, name=f"ring_t{t}_bore{round(c * 100):03d}_{n}notch")
        for i in range(4):
            q = r.translate((i * 9.0, -j * 9.0, 0))
            plate = q if plate is None else plate.add(q)
    cq.exporters.export(plate, str(HERE / "07_shaft_rings_PETG_6x4.stl"), tolerance=0.005, angularTolerance=0.05)
    asm.save(str(HERE / "step" / "07_shaft_rings_one_of_each.step"))
    print("written")


if __name__ == "__main__":
    main()
