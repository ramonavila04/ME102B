#!/usr/bin/env python3
"""Printed pins for the Adafruit 2167 beam-break sensors on funnel v6 (7 Dec).

    python print/beam_pins_2026-12-07/make_set.py

Each pin replaces a wood dowel and its push-on cap: the shank goes through the sensor's Ø2.4 hole
into the Ø2.4 × 2.5 socket in the funnel's pad, and the head clamps the sensor to the pad.

- Shank: 10.3 long under the head, so the head seats on the sensor (8.0 thick) before the tip
  reaches the bottom of the 2.5 socket (10.55 in all). 0.3 chamfer on the tip.
- Head: Ø5 × 1.5, 0.4 chamfer on its outer edge.
- Sizes: shank Ø2.15, 2.25, 2.35, marked by 1, 2 or 3 notches on the head's rim. Printed pins come
  out about 0.05–0.1 under size, so the fit is found by trying them.
- Printed standing, head down: the shank comes out round.
"""
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
SIZES = [2.15, 2.25, 2.35]
SHANK_L, HEAD_D, HEAD_T = 10.3, 5.0, 1.5
PER_SIZE = 4
PITCH = 9.0


def pin(d, notches):
    head = cq.Workplane("XY").circle(HEAD_D / 2).extrude(HEAD_T).faces(">Z").edges().chamfer(0.4)
    shank = (cq.Workplane("XY").workplane(offset=HEAD_T).circle(d / 2).extrude(SHANK_L)
             .faces(">Z").edges().chamfer(0.3))
    p = head.union(shank)
    for i in range(notches):   # 0.6 notches in the head's rim, 40° apart
        n = cq.Workplane("XY").box(0.8, 0.8, HEAD_T + 0.2).translate((HEAD_D / 2, 0, HEAD_T / 2)).rotate((0, 0, 0), (0, 0, 1), 40 * i)
        p = p.cut(n)
    return p


def main():
    (HERE / "step").mkdir(exist_ok=True)
    plate = []
    for j, d in enumerate(SIZES):
        one = pin(d, j + 1)
        cq.exporters.export(one, str(HERE / "step" / f"beam_pin_D{int(round(d * 100))}.step"))
        for i in range(PER_SIZE):
            plate.append(one.val().translate(cq.Vector(i * PITCH, j * PITCH, 0)))
    comp = cq.Workplane(obj=cq.Compound.makeCompound(plate))
    cq.exporters.export(comp, str(HERE / "07_beam_pins_3sizes_x4_head_down.stl"), tolerance=0.01, angularTolerance=0.05)
    print(f"{len(plate)} pins, plate {PITCH * (PER_SIZE - 1) + HEAD_D:.0f} x {PITCH * (len(SIZES) - 1) + HEAD_D:.0f} mm")


if __name__ == "__main__":
    main()
