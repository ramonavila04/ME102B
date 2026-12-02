#!/usr/bin/env python3
"""The team's V7 funnel (cad/onshape/V7_Pill_Dispenser_Heat_Inserts.step, part "Funnel") with one
Adafruit 2167 beam break across the mouth of its spout, where it feeds the weighing tray. One
sensor pair counts the pills from all six modules (the prototype firmware's common chute counter:
Beam.h, one disc move, one passage).

    python cad/variants/v7_funnel_beam/build.py

Spout, measured on the STEP: open U trough, inner floor flat over ±13 mm, walls curving up to beads
10.2 mm above the floor, 2.3-2.6 mm thick; the floor falls about 19° toward the tip (y -119).
Beside the spout the enclosure's window frame comes within 23 mm of the centre line forward of
y -104; from y -102 back there are 37 mm or more. So the beam crosses BEAM_Y_FROM_TIP behind the tip.

Mount (same as the back-plate mount): each housing (GrabCAD: 20 × 10 × 8, Ø8 lens ring 1.02 proud,
Ø3 LED 2.15 beyond, Ø2.4 hole 10 mm from the lens) lies flat on a pad grown out of the spout wall,
lens toward the spout, long side up the slope (hole end toward the back, so the leads run back).
The lens ring sits in a Ø8.6 × 1.3 pocket; the LED looks through a Ø3.6 hole in the wall. A wood
dowel through the housing's hole into a blind socket in the pad, and a push-on cap, hold it.

Writes funnel_beam.step/.stl and stand-ins (sensors, dowels, caps) for checks and the assembly.
"""
from __future__ import annotations

import math
import os
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from v7_step import v7_part  # noqa: E402

ROOT = HERE.parents[2]
STEP = ROOT / "cad" / "onshape" / "V7_Pill_Dispenser_Heat_Inserts.step"

# spout, enclosure frame (deck top z = 0, front at -y), measured on the STEP
SLOPE = 0.3394                        # floor rise per mm toward +y (19°)
FLOOR = lambda y: -111.36 + SLOPE * (y + 99.0)   # inner floor top on the centre line
BEAM_Y = float(os.environ.get("BEAM_Y", "-97.0"))   # lens centre line (22 mm behind the tip)
BEAM_H = float(os.environ.get("BEAM_H", "3.0"))     # above the floor, along the floor normal
XS = 20.0                             # pad face |x| (covers the 19.4 bead; LED tip clear of the inside)
SENS_LEN, SENS_W, SENS_T, LENS_TO_END, LENS_TO_HOLE = 20.0, 10.0, 8.0, 5.0, 10.0
LENS_POCKET_D, LENS_RING_DEPTH, LED_POCKET_D = 8.6, 1.3, 3.6
DOWEL_D = float(os.environ.get("DOWEL_D", "2.3"))
DOWEL_SOCKET_D, DOWEL_DEPTH = DOWEL_D + 0.1, 2.5
MARGIN = 1.5
N_LO, N_HI = -3.6, 9.6                # pad from the rail bottom to just under the bead top

a = math.atan(SLOPE)
E = cq.Vector(0, math.cos(a), math.sin(a))      # up the spout
N = cq.Vector(0, -math.sin(a), math.cos(a))     # floor normal
O = cq.Vector(0, BEAM_Y, FLOOR(BEAM_Y))         # floor top, centre line, at the beam


def P(x, s, n):
    return cq.Vector(x, 0, 0) + O + E * s + N * n


def _box(x0, x1, s0, s1, n0, n1):
    # normal -E so the plane's y is +N; extruding negative runs up the spout (+E)
    pl = cq.Plane(origin=P(x0, s0, n0), xDir=cq.Vector(1, 0, 0), normal=-E)
    return cq.Workplane(pl).center((x1 - x0) / 2, (n1 - n0) / 2).rect(x1 - x0, n1 - n0).extrude(-(s1 - s0))


def _hole(p, axis, r, length):
    """Hole along `axis` with a 45° roof toward +z (whatever way up the funnel is printed, its
    walls are then not bridged flat)."""
    side = axis.cross(cq.Vector(0, 0, 1)).normalized()
    pl = cq.Plane(origin=p, xDir=side, normal=axis)
    up = pl.yDir.z >= 0
    h = r * math.sqrt(2)
    tip = (0, h if up else -h)
    k = r / math.sqrt(2)
    return (cq.Workplane(pl).circle(r).extrude(length)
            .union(cq.Workplane(pl).polyline([(-k, k if up else -k), (k, k if up else -k), tip]).close().extrude(length)))


def _bisect(inside, lo, hi, tol=0.005):
    """First boundary going from lo (outside the material) toward hi: scan in 0.1 mm steps to the
    first point inside, then bisect."""
    step = 0.1 if hi > lo else -0.1
    k = 1
    while not inside(lo + k * step):
        k += 1
        if (lo + k * step - hi) * step > 0:
            raise ValueError("no material between %.2f and %.2f" % (lo, hi))
    lo, hi = lo + (k - 1) * step, lo + k * step
    while abs(hi - lo) > tol:
        mid = (lo + hi) / 2
        lo, hi = (lo, mid) if inside(mid) else (mid, hi)
    return lo


def interior(funnel, sd):
    """The open inside of the trough next to one pad (x between 11 and the wall), as a prism along
    the spout: the floor and the inner wall sampled to 0.005 mm at the beam station (the spout's
    section is the same along the pad), so cutting it removes nothing of the funnel."""
    s0, s1 = -LENS_TO_END - MARGIN - 1, -LENS_TO_END + SENS_LEN + MARGIN + 1
    ins = lambda x, n: funnel.isInside(P(sd * x, 0, n), 1e-4)
    prof = []
    for i in range(13):                                   # floor from x 11 to 13.4
        x = 11.0 + 0.2 * i
        prof.append((x, _bisect(lambda n: ins(x, n), 4.0, -1.5)))
    n = prof[-1][1] + 0.25
    while n < 9.95:                                       # inner wall up to the bead
        prof.append((_bisect(lambda x: ins(x, n), 11.0, 22.0), n))
        n += 0.25
    prof += [(prof[-1][0], 14.0), (11.0, 14.0)]
    prof = [(sd * x, n) for x, n in prof]
    pl = cq.Plane(origin=P(0, s0, 0), xDir=cq.Vector(1, 0, 0), normal=-E)     # plane y = +N
    return cq.Workplane(pl).polyline(prof).close().extrude(-(s1 - s0)), prof


def pads(funnel):
    """The material added to the funnel: two pads with their pockets and sockets."""
    s0, s1 = -LENS_TO_END - MARGIN, -LENS_TO_END + SENS_LEN + MARGIN
    out, profs = None, []
    for sd in (-1, 1):
        x0, x1 = sorted((sd * 12.0, sd * XS))
        inside, prof = interior(funnel.val(), sd)
        profs.append(prof)
        pad = _box(x0, x1, s0, s1, N_LO, N_HI).cut(inside)
        out = pad if out is None else out.union(pad)
    return out, profs


def holes():
    out = None
    for sd in (-1, 1):
        ax = cq.Vector(-sd, 0, 0)
        lens = P(sd * (XS + 0.05), 0, BEAM_H)
        hole = P(sd * (XS + 0.05), LENS_TO_HOLE, BEAM_H)
        for h in (_hole(lens, ax, LENS_POCKET_D / 2, LENS_RING_DEPTH + 0.05),
                  _hole(lens, ax, LED_POCKET_D / 2, XS + 1),          # through the wall into the spout
                  _hole(hole, ax, DOWEL_SOCKET_D / 2, DOWEL_DEPTH + 0.05)):
            out = h if out is None else out.union(h)
    return out


def build():
    funnel = cq.Workplane(obj=v7_part("Funnel", str(STEP)))
    pd, prof = pads(funnel)
    cut = holes()
    return funnel.union(pd).cut(cut), pd.cut(cut), cut, prof


def stand_ins():
    out = {}
    for sd, nm in ((-1, "emitter"), (1, "receiver")):
        ax = cq.Vector(sd, 0, 0)
        cyl = lambda p, r, l: cq.Workplane(cq.Plane(origin=p, xDir=cq.Vector(0, 1, 0), normal=ax)).circle(r).extrude(l)
        x0, x1 = sorted((sd * XS, sd * (XS + SENS_T)))
        hb = _box(x0, x1, -LENS_TO_END, -LENS_TO_END + SENS_LEN, BEAM_H - SENS_W / 2, BEAM_H + SENS_W / 2)
        lens0 = P(sd * XS, 0, BEAM_H)
        hb = hb.union(cyl(lens0, 4.0, -1.02)).union(cyl(lens0 - ax * 1.02, 1.5, -2.15))
        hole0 = P(sd * XS, LENS_TO_HOLE, BEAM_H)
        out[f"ir_{nm}_adafruit2167"] = hb.cut(cyl(hole0 - ax * 0.1, 1.2, SENS_T + 0.2))
        out[f"dowel_{nm}"] = cyl(hole0 - ax * DOWEL_DEPTH, DOWEL_D / 2, DOWEL_DEPTH + SENS_T + 3.0)
        out[f"dowel_cap_{nm}"] = cyl(hole0 + ax * SENS_T, 3.0, 4.0)
    return out


if __name__ == "__main__":
    body, pd, cut, prof = build()
    print("inside profile (x, n):", ", ".join(f"{x:.2f}:{n:.2f}" for x, n in prof[1][::4]))
    cq.exporters.export(pd, str(HERE / "pads_only.stl"), tolerance=0.02)
    cq.exporters.export(cut, str(HERE / "holes_only.step"))
    cq.exporters.export(body, str(HERE / "funnel_beam.step"))
    cq.exporters.export(body, str(HERE / "funnel_beam.stl"), tolerance=0.05, angularTolerance=0.15)
    for n, w in stand_ins().items():
        cq.exporters.export(w, str(HERE / f"{n}.stl"))
    v = body.val()
    print("valid", v.isValid(), "solids", len(v.Solids()), "volume %.0f mm3" % v.Volume(),
          [round(x.Volume(), 1) for x in v.Solids()])
