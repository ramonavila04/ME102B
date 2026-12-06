#!/usr/bin/env python3
"""Flat-plate versions of the two module gears, for a waterjet or a FabLight laser (6 Dec).

    python cad/variants/v2_v7_module/gear_plates.py

Same gear as the printed ones: module 1.5, 14 teeth, 20° pressure angle, 0.10 mm backlash
thinning, 6 mm wide, 21 mm pitch circle (1:1). The flanks are drawn finer (FLANK_PTS points)
than the printed model so the cut profile is smooth.

Writes gear_plates/ (all mm):
  motor_gear_plate.dxf        tooth outline + D bore for the Ø3 × 2.5 gearmotor shaft
  shaft_gear_plate.dxf        tooth outline + round bore for the 1/4" shaft
  shaft_gear_plate_pilot.dxf  same with a Ø5.0 pilot hole, to drill / ream to 1/4" afterwards
  *.step (6 mm plates), gear_plates.png

Bores are for metal, not the printed fits: the printed +0.35 and +0.20 allowances were for
PETG shrinking holes. Metal bores here: D bore Ø3.05 / 2.55 across the flat, round 6.40 (1/4" + 0.05).
"""
from __future__ import annotations

import importlib.util
import math
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
_s = importlib.util.spec_from_file_location("v7m", HERE / "build.py")
m = importlib.util.module_from_spec(_s)
_s.loader.exec_module(m)
b = m.b

OUT = HERE / "gear_plates"
FLANK_PTS = 40
ROOT_PTS = 12
THICK = m.GEAR_W                  # 6.0
MOTOR_CLEAR = 0.05                # on the diameter and across the flat
SHAFT_CLEAR = 0.05
PILOT_D = 5.0


def tooth_outline(z=m.GEAR_Z, mod=m.GEAR_M):
    pa = math.radians(m.GEAR_PA)
    rp = mod * z / 2
    rb, ra, rf = rp * math.cos(pa), rp + mod, rp - 1.25 * mod
    inv = lambda a: math.tan(a) - a
    half = (math.pi / (2 * z)) - (m.GEAR_BACKLASH / 2) / rp
    r0 = max(rb, rf)
    flank = []
    for i in range(FLANK_PTS + 1):
        r = r0 + (ra - r0) * i / FLANK_PTS
        a = math.acos(min(1.0, rb / r))
        flank.append((r, half + inv(pa) - inv(a)))
    th0 = flank[0][1]
    pitch = 2 * math.pi / z
    pts = []
    for k in range(z):
        c = pitch * k
        # root arc from the previous tooth's right flank to this tooth's left flank
        a0, a1 = c - pitch + th0, c - th0
        pts += [(rf * math.cos(a0 + (a1 - a0) * j / ROOT_PTS), rf * math.sin(a0 + (a1 - a0) * j / ROOT_PTS))
                for j in range(1, ROOT_PTS)]
        if r0 > rf:   # radial line from the root circle up to the base circle
            pts.append((rf * math.cos(c - th0), rf * math.sin(c - th0)))
        pts += [(r * math.cos(c - th), r * math.sin(c - th)) for r, th in flank]
        pts += [(r * math.cos(c + th), r * math.sin(c + th)) for r, th in reversed(flank)]
        if r0 > rf:
            pts.append((rf * math.cos(c + th0), rf * math.sin(c + th0)))
    return pts


def d_bore(d, flat):
    """D hole: circle Ø d cut by a flat at x = flat - d/2 (as the printed gear: flat toward +x)."""
    r = d / 2
    a = math.acos((flat - r) / r)          # angle where the flat meets the circle
    n = 60
    # arc from +a round the back to 2π - a; the closing edge is the flat
    return [(r * math.cos(a + (2 * math.pi - 2 * a) * i / n), r * math.sin(a + (2 * math.pi - 2 * a) * i / n))
            for i in range(n + 1)]


def plate(kind):
    w = cq.Workplane("XY").polyline(tooth_outline()).close()
    if kind == "motor":
        hole = cq.Workplane("XY").polyline(d_bore(b.SHAFT_D + MOTOR_CLEAR, b.SHAFT_FLAT + MOTOR_CLEAR)).close()
    elif kind == "shaft":
        hole = cq.Workplane("XY").circle((b.DRIVE_D + SHAFT_CLEAR) / 2)
    else:
        hole = cq.Workplane("XY").circle(PILOT_D / 2)
    return w.extrude(THICK).cut(hole.extrude(THICK))


def main():
    OUT.mkdir(exist_ok=True)
    names = {"motor": "motor_gear_plate", "shaft": "shaft_gear_plate", "pilot": "shaft_gear_plate_pilot"}
    for k, n in names.items():
        p = plate(k)
        cq.exporters.export(p, str(OUT / f"{n}.step"))
        face = p.faces("<Z")
        cq.exporters.exportDXF(cq.Workplane("XY").add(face.val()), str(OUT / f"{n}.dxf"))
        bb = p.val().BoundingBox()
        print(f"{n}: Ø{bb.xlen:.2f} x {bb.zlen:.1f} mm, area {face.val().Area():.1f} mm²")


if __name__ == "__main__":
    main()
