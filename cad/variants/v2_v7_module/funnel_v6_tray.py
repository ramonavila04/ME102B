#!/usr/bin/env python3
"""Scale tray with a fence, for funnel v6 without the pill cup (7 Dec).

    python cad/variants/v2_v7_module/funnel_v6_tray.py

Why: with no cup the pills fall straight into the V7 scale tray. Single pills stay in, but in
4-pill doses (sim.v7_drop --dose 4) a pill that lands on an earlier one skims across it at about
0.9 m/s, runs up the tray's front ramp and leaves over the rim at z −120. The enclosure's front
wall stops at the same height and the pickup bay is open above it, so the pill is lost
(St John's Wort 3 of 40 doses, iron 2 of 40) or comes to rest on the rim against the enclosure.

Also: two capsules stacked under the funnel lip touched it (2 of 40 St John's Wort doses), so
part of the weight went to the funnel instead of the load cell.

What: the V7 tray (`Weighing_station`, its largest body, from cad/onshape) with
- a fence on its rim: the rim's own top face, extruded up FENCE_H, around the front and both
  sides (everything in front of FENCE_Y). A pill that runs up the front ramp hits it and falls
  back. The pocket is still open from above, so the pills are picked out over the fence.
- a ramp in the back of the pocket, under the funnel lip (RAMP_*), so no pill stays there.

Writes funnel_v6/: scale_tray_fence.step/.stl (the whole tray, to print instead of the V7 one)
and weighed_tray_fence.stl, weighed_tray_ramp.stl (the additions alone; sim.v7_drop adds every
weighed_*.stl in CHUTE_DIR as part of the weighed station).
"""
from __future__ import annotations

import math
import os
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
OUT = Path(os.environ.get("TRAY_OUT", HERE / "funnel_v6"))
V7_STEP = ROOT / "cad" / "onshape" / "V7_Pill_Dispenser_Heat_Inserts.step"

RIM_Z = -120.0                                          # the tray's rim (and the enclosure's front wall top)
FENCE_H = float(os.environ.get("TRAY_FENCE_H", "12"))  # above the rim
FENCE_Y = -116.0                                        # fence only in front of this (clear of the funnel and the enclosure at the back)
FENCE_R = 1.0                                           # fillet on the fence's top edges
# back ramp: the pocket floor (z −135) behind RAMP_Y0 rises to RAMP_Z1 at the tray's back (RAMP_Y1),
# so no pill rests under the funnel lip (y −116, lowest edge z −120.9), where a second one landing
# on it touched the lip (dose 4, St John's Wort 2 of 40). 32°: steeper than the steepest friction
# in the sim (0.6), so pills slide off it; 8.6 mm under the lip, more than any pill is thick.
RAMP = os.environ.get("TRAY_RAMP", "1") == "1"
RAMP_Y0, RAMP_Y1, RAMP_Z1 = -125.0, -112.0, -127.0
FLOOR_Z = -135.0
RAMP_X = (-60.0, 62.0)                                  # across the whole pocket, clipped to the tray's outline


def v7_tray():
    """The V7 tray (largest solid of Weighing_station), enclosure frame."""
    from OCP.STEPCAFControl import STEPCAFControl_Reader
    from OCP.TCollection import TCollection_ExtendedString
    from OCP.TDataStd import TDataStd_Name
    from OCP.TDF import TDF_LabelSequence
    from OCP.TDocStd import TDocStd_Document
    from OCP.XCAFDoc import XCAFDoc_DocumentTool
    doc = TDocStd_Document(TCollection_ExtendedString("d"))
    r = STEPCAFControl_Reader()
    r.SetNameMode(True)
    r.ReadFile(str(V7_STEP))
    r.Transfer(doc)
    st = XCAFDoc_DocumentTool.ShapeTool_s(doc.Main())
    labs, ch = TDF_LabelSequence(), TDF_LabelSequence()
    st.GetFreeShapes(labs)
    st.GetComponents_s(labs.Value(1), ch)
    for i in range(1, ch.Length() + 1):
        a = TDataStd_Name()
        n = a.Get().ToExtString() if ch.Value(i).FindAttribute(TDataStd_Name.GetID_s(), a) else "?"
        if n.split(" <")[0] == "Weighing_station":
            s = cq.Shape.cast(st.GetShape_s(ch.Value(i)))
            tray = max(s.Solids(), key=lambda x: x.Volume())
            bb = tray.BoundingBox()
            assert abs(bb.zmax - RIM_Z) < 0.05 and abs(bb.ymin + 160.3) < 0.1, bb   # the part this is drawn for
            return tray
    raise RuntimeError("Weighing_station not found in " + str(V7_STEP))


def fence(tray):
    """The rim's top face (z = RIM_Z) in front of FENCE_Y, extruded up FENCE_H, top edges filleted."""
    # the rim, 1 mm deep, in front of FENCE_Y (the box spans the whole tray: y −160.3..FENCE_Y)
    slab = cq.Workplane(obj=tray).intersect(
        cq.Workplane("XY").box(400, 200, 1.0, centered=(True, False, True)).translate((0, FENCE_Y - 200, RIM_Z - 0.5)))
    faces = [f for f in slab.faces(">Z").vals() if abs(f.Center().z - RIM_Z) < 1e-3]
    assert faces, "no rim face at RIM_Z"
    walls = [cq.Solid.extrudeLinear(f, cq.Vector(0, 0, FENCE_H)) for f in faces]
    f = cq.Workplane(obj=walls[0])
    for w in walls[1:]:
        f = f.union(cq.Workplane(obj=w))
    try:
        f = f.edges(cq.selectors.BoxSelector((-200, -200, RIM_Z + FENCE_H - 0.01), (200, 0, RIM_Z + FENCE_H + 0.01))).fillet(FENCE_R)
    except Exception as e:   # a fillet that OCC cannot make leaves the edge square
        print("fence top fillet skipped:", e)
    return f


def ramp(tray):
    """Wedge on the pocket floor under the lip, (y, z) = (RAMP_Y0, floor) → (RAMP_Y1, RAMP_Z1),
    filling the pocket out to its walls: a wide wedge minus the tray leaves the piece inside the
    pocket (kept) and pieces outside the tray's side walls (dropped)."""
    pts = [(RAMP_Y0 - 0.8, FLOOR_Z - 0.5), (RAMP_Y0, FLOOR_Z), (RAMP_Y1, FLOOR_Z - 0.5), (RAMP_Y1, RAMP_Z1)]
    w = cq.Workplane("YZ", origin=(RAMP_X[0], 0, 0)).polyline(pts).close().extrude(RAMP_X[1] - RAMP_X[0])
    pieces = w.cut(cq.Workplane(obj=tray)).solids().vals()
    inside = cq.Vector(0, RAMP_Y1 - 2.0, FLOOR_Z + 1.0)    # under the lip, in the pocket
    keep = [p for p in pieces if p.isInside(inside)]
    assert len(keep) == 1, [round(p.Volume()) for p in pieces]
    return cq.Workplane(obj=keep[0])


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    tray = v7_tray()
    fen = fence(tray)
    whole = cq.Workplane(obj=tray).union(fen)
    if RAMP:
        rmp = ramp(tray)
        whole = whole.union(rmp)
        cq.exporters.export(rmp, str(OUT / "weighed_tray_ramp.stl"), tolerance=0.02, angularTolerance=0.08)
        print(f"ramp: {RAMP_Y0}..{RAMP_Y1}, top z {RAMP_Z1}, "
              f"{math.degrees(math.atan2(RAMP_Z1 - FLOOR_Z, RAMP_Y1 - RAMP_Y0)):.1f}°")
    v = whole.val()
    assert v.isValid() and len(whole.solids().vals()) == 1
    cq.exporters.export(whole, str(OUT / "scale_tray_fence.step"))
    cq.exporters.export(whole, str(OUT / "scale_tray_fence.stl"), tolerance=0.02, angularTolerance=0.08)
    cq.exporters.export(fen, str(OUT / "weighed_tray_fence.stl"), tolerance=0.02, angularTolerance=0.08)
    bb = fen.val().BoundingBox()
    print(f"fence: x {bb.xmin:.1f}..{bb.xmax:.1f} y {bb.ymin:.1f}..{bb.ymax:.1f} z {bb.zmin:.1f}..{bb.zmax:.1f}"
          f" vol {fen.val().Volume():.0f} mm³; tray {tray.Volume():.0f} → {v.Volume():.0f} mm³")


if __name__ == "__main__":
    main()
