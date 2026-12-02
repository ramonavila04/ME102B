#!/usr/bin/env python3
"""V7 dispenser with the vertical-canister V2 modules, made to print on a Bambu Lab X2D
(single-nozzle volume 256 × 256 × 260 mm) and to assemble with fewer loose parts.

    python cad/variants/v2_v7_x2d/build.py

Writes parts/*.stl (+ .step where the part is a clean solid) and parts/manifest.json.
What changes against cad/variants/v2_v7_module + v2_v7_vertical (everything else is reused
unchanged: disc, back plate, stub, canister, gears, motor mount, strap, spacers, chute, cup,
brackets, the V7 shell, screen panel and weighing station):

- **Stand** (one part) replaces base + two cheeks + glue: the cheeks are printed with the
  base. The back plate's four tabs take M3 × 12 thread-forming screws through the cheeks
  (the tab holes are drilled out to Ø2.5 pilots by this build; the tabs are otherwise
  unchanged), so there are no loose nuts.
- **Top-down mounting**: two ears on the stand at module (±EAR_X, EAR_Y), the only places
  around a module where a screwdriver reaches the deck straight from above (checked by ray
  casting past the canister, disc and both neighbours). Each takes one M3 × 10 into a
  heat-set insert in the new deck. The stand keeps the V7 inserts underneath too, so it also
  bolts onto the original V7 deck from below.
- **Deck**: the V7 deck plus twelve M3 × 4 heat-set inserts (from the top) for the ears.
- **Lower body**: the V7 enclosure's lower body is 276.7 mm deep and does not fit the bed in
  any orientation. It is split at y = SPLIT_Y, just behind the weighing station, into the
  round body and the front lobe. Blocks on the floor against each side wall join them: the
  lobe's carry dovetail tongues, the body's have open-topped sockets, so the lobe is lowered
  straight in and cannot slide forward or sideways. No screws.
"""
from __future__ import annotations

import importlib.util
import json
import math
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
OUT = HERE / "parts"


def _load(name, path):
    s = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(s)
    s.loader.exec_module(mod)
    return mod


m = _load("v7m", ROOT / "cad" / "variants" / "v2_v7_module" / "build.py")
a7 = _load("v7a", ROOT / "cad" / "variants" / "v2_v7_module" / "assemble.py")
sys.path.insert(0, str(ROOT / "cad" / "variants" / "v8_housing"))
import layout as Ly  # noqa: E402

b = m.b
BED = (256.0, 256.0, 260.0)    # X2D, single nozzle

EAR_X, EAR_Y = 39.0, 10.0      # ear screw centres, module frame
EAR_R = 5.0                    # ear boss radius
SCREW_CLEAR = 1.7              # M3 clearance radius
TAB_INSERT_D = 4.0             # Ø4 hole for the M3 × 6 (OD 5) heat-set insert in each back-plate tab
TAB_GROW = 1.0                 # tab grown inward so it is 6 mm thick, the insert's length
PILOT_R = 1.25                 # Ø2.5 pilot for M3 thread-forming screws in the back-plate tabs
DECK_INSERT_HOLE = 4.0         # M3 × 4 (OD 5) heat-set insert, pressed in from the deck top: the
                               # 5 mm deck holds it without a boss, so the deck prints top-up as
                               # the V7's (a boss for an M3 × 6 hung below it: 226 mm² overhang)
SPLIT_Y = -90.0                # lower-body split, enclosure frame (station starts at −93.8)
FLOOR_TOP = -157.0             # lower body floor top, enclosure frame
BLOCK_X_REAR = (50.0, 65.4)    # joint blocks on the floor inside the side walls; the lobe's walls
BLOCK_X_FRONT = (50.0, 60.4)   # close in (inner face x 65.6 at the seam, 60.6 at y −98)
DOVE_X = 55.2                  # dovetail centre, |x|
FLOOR_BOT = -159.5             # underside of the floor (the bed)
BLOCK_H = 20.0
DOVE_NECK, DOVE_FLARE, DOVE_LEN = 5.0, 8.0, 6.0
DOVE_CLEAR = 0.2


# ------------------------------------------------------------------ stand
def _teardrop_x_up(x0, x1, y, z, r):
    """Hole along module x that prints with the stand base-down (roof toward +z)."""
    prof = cq.Workplane("YZ").workplane(offset=x0).center(y, z).circle(r).extrude(x1 - x0)
    roof = (cq.Workplane("YZ").workplane(offset=x0)
            .polyline([(y - r * 0.7071, z + r * 0.7071), (y, z + r * 1.6), (y + r * 0.7071, z + r * 0.7071),
                       (y, z)]).close().extrude(x1 - x0))
    return prof.union(roof)


def make_stand(ref):
    cy0, cy1 = m.cheek_y_span(ref)
    y0 = m.DECK_OPEN_R - m.MOD_R + 1.0
    y1 = max(cy1 + 4, 30.0)
    xo = m._cheek_x() + m.CHEEK_T + 3.0
    base = m._box(-xo, xo, y0, y1, 0, m.BASE_T).intersect(m.wedge_module())
    base = base.edges("|Z").fillet(2.0)
    for (x, y) in m.INSERTS:                        # V7 deck inserts, kept (from below)
        base = base.union(cq.Workplane("XY").center(x, y).circle(5.0).extrude(m.BOSS_H))
    cheek = m.make_cheek(ref)
    stand = base.union(cheek).union(cheek.mirror("YZ"))
    for sx in (-1, 1):                              # ears for the top-down screws
        ear = (cq.Workplane("XY").center(sx * EAR_X, EAR_Y).circle(EAR_R).extrude(m.BASE_T)
               .union(m._box(min(sx * (xo - 2), sx * EAR_X), max(sx * (xo - 2), sx * EAR_X),
                             EAR_Y - EAR_R, EAR_Y + EAR_R, 0, m.BASE_T)))
        stand = stand.union(ear)
        stand = stand.cut(cq.Workplane("XY").workplane(offset=-1).center(sx * EAR_X, EAR_Y)
                          .circle(SCREW_CLEAR).extrude(m.BASE_T + 2))
    for (x, y) in m.INSERTS:
        stand = stand.cut(cq.Workplane("XY").workplane(offset=-1).center(x, y).circle(m.INSERT_HOLE / 2)
                          .extrude(m.BOSS_H + 2))
    stand = stand.cut(cq.Workplane("XY").workplane(offset=-1).center(0, -6).slot2D(18, 10, 90)
                      .extrude(m.BASE_T + 2))
    # cheek screw holes: clearance, teardrop roof up (the stand prints base-down)
    x_in, x_out = m._cheek_x() - 1.0, m._cheek_x() + m.CHEEK_T + 1.0
    for (y, z) in sorted({(round(p[1], 4), round(p[2], 4)) for p in map(m.pt_module, m.tab_holes_local(ref))}):
        stand = stand.cut(_teardrop_x_up(x_in, x_out, y, z, SCREW_CLEAR))
        stand = stand.cut(_teardrop_x_up(-x_out, -x_in, y, z, SCREW_CLEAR))
    return stand


def backplate_with_pilots(kit, module_frame=False):
    """The kit's back plate (labelled, as v2_v7_module exports it) with each tab hole filled and
    re-drilled for an M3 heat-set insert. Local frame, or the module frame for checks."""
    pp = b.pocket_params(kit)
    plate = m.label_backplate(m.make_backplate(pp), pp, kit)
    for (x, y, z) in m.tab_holes_local(pp):
        plug = cq.Workplane("YZ").workplane(offset=x - 3).center(y, z).circle(2.95).extrude(6)
        tab = m._box(x - 2.5, x + 2.5, y - 5, y + 5, z - 5, z + 5)
        plate = plate.union(plug.intersect(tab))
        # M3 × 6 (OD 5) heat-set insert instead of a captured nut (the team found the nuts hard to
        # get in): the tab grows TAB_GROW inward so the 6 mm insert fits its length, Ø4 teardrop
        # through, pressed in from the outer (cheek) face with a 45° lead-in there. M3 × 10 through
        # the 4 mm cheek then reaches 5.8 mm into the insert.
        sx = math.copysign(1.0, x)
        xi, xo = sx * m.TAB_X[0], sx * m.TAB_X[1]
        zb = m.frames(pp)["zb"]
        x0, x1 = sorted((xi, xi - sx * TAB_GROW))
        plate = plate.union(m._box(x0, x1, y - 5, y + 5, m.tab_hole_z() - m.TAB_DEPTH / 2, zb))
        x0, x1 = sorted((xi - sx * (TAB_GROW + 1), xo + sx))
        plate = plate.cut(b._teardrop_x(x0, x1, y, z, TAB_INSERT_D / 2))
        lead = cq.Solid.makeCone(TAB_INSERT_D / 2 + 0.8, TAB_INSERT_D / 2, 0.8,
                                 cq.Vector(xo + sx * 0.2, y, z), cq.Vector(-sx, 0, 0))
        plate = plate.cut(cq.Workplane(obj=lead))
    # 1 mm fillets on the outer vertical corners (where the |x| = 34 trim meets the round
    # plate); exit hole, bearing seat and relief edges stay as simulated
    corner = lambda e: e.Length() > 1.0 and all(abs(abs(v.X) - m.PLATE_TRIM) < 0.05 and math.hypot(v.X, v.Y) > b.FLANGE_R - 0.2 for v in e.Vertices())
    plate = m.soften(plate, keep=lambda e: not corner(e), vert_r=1.0)
    return m.to_module(plate) if module_frame else plate.rotate((0, 0, 0), (1, 0, 0), 180)


# ------------------------------------------------------------------ deck
def make_deck():
    deck, _, _, _ = Ly.v7_enclosure_pieces()
    d = cq.Workplane(obj=deck)
    for k in range(6):
        for sx in (-1, 1):
            hole = cq.Workplane("XY").workplane(offset=-6).center(sx * EAR_X, EAR_Y) \
                .circle(DECK_INSERT_HOLE / 2).extrude(7)
            d = d.cut(a7.to_enclosure(hole, k))
    return d


# ------------------------------------------------------------------ lower body
def _dove(y_seam, sx, grow=0.0, z0=FLOOR_BOT, h=FLOOR_TOP + BLOCK_H - FLOOR_BOT):
    """Dovetail tongue crossing the seam toward +y (narrow at the seam, wide inside the body).
    It stands on the bed (z0 = the floor's underside), so it prints without support."""
    xc = sx * DOVE_X
    n, f = DOVE_NECK / 2 + grow, DOVE_FLARE / 2 + grow
    pts = [(xc - n, y_seam - 0.01 - grow), (xc + n, y_seam - 0.01 - grow),
           (xc + f, y_seam + DOVE_LEN + grow), (xc - f, y_seam + DOVE_LEN + grow)]
    return cq.Workplane("XY").workplane(offset=z0).polyline(pts).close().extrude(h)


def split_lower_body():
    _, _, lower, _ = Ly.v7_enclosure_pieces()
    lw = cq.Workplane(obj=lower)
    big = 400.0
    rear = lw.intersect(m._box(-big, big, SPLIT_Y, big, -big, big))
    front = lw.intersect(m._box(-big, big, -big, SPLIT_Y, -big, big))
    for sx in (-1, 1):
        x0, x1 = sorted((sx * BLOCK_X_REAR[0], sx * BLOCK_X_REAR[1]))
        rear = rear.union(m._box(x0, x1, SPLIT_Y, SPLIT_Y + DOVE_LEN + 6, FLOOR_TOP - 0.5, FLOOR_TOP + BLOCK_H))
        # socket: open at the top and through the floor
        rear = rear.cut(_dove(SPLIT_Y, sx, grow=DOVE_CLEAR, z0=FLOOR_BOT - 1, h=FLOOR_TOP + BLOCK_H - FLOOR_BOT + 2))
        x0, x1 = sorted((sx * BLOCK_X_FRONT[0], sx * BLOCK_X_FRONT[1]))
        front = front.union(m._box(x0, x1, SPLIT_Y - 8, SPLIT_Y, FLOOR_TOP - 0.5, FLOOR_TOP + BLOCK_H))
        front = front.union(_dove(SPLIT_Y, sx))
    return rear, front


# ------------------------------------------------------------------ export
def fits_bed(shape) -> tuple[bool, tuple]:
    bb = shape.val().BoundingBox() if hasattr(shape, "val") else shape.BoundingBox()
    d = (bb.xlen, bb.ylen, bb.zlen)
    best = None
    for footprint in ((0, 1, 2), (0, 2, 1), (1, 2, 0)):
        a, c, h = d[footprint[0]], d[footprint[1]], d[footprint[2]]
        if h <= BED[2] and max(a, c) <= BED[0] and min(a, c) <= BED[1]:
            return True, d
    return False, d


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    ref = max((b.pocket_params(p) for p in m.KITS), key=lambda q: q["depth"])
    rear, front = split_lower_body()
    parts = [
        ("stand", make_stand(ref), [0, 0, 0], "base down"),
        ("deck_x2d", make_deck(), [0, 0, 0], "top face up, as the V7 deck"),
        ("lower_body_rear", rear, [0, 0, 0], "floor down"),
        ("lower_body_front", front, [0, 0, 0], "floor down"),
    ]
    for kit in sys.argv[1:] or ["sambucol"]:
        tag = {"1": "", "0": "_nobeam", "mount": "_beammount"}[m.BEAM_MODE]
        parts.append((f"backplate_{kit}{tag}", backplate_with_pilots(kit), [0, 0, 0], "front face down (as v2_v7_module)"))
    man = dict(variant="v2_v7_x2d", pill="common", parts=[], clearances=[])
    for name, shape, rot, how in parts:
        ok, d = fits_bed(shape)
        print(f"{name:22s} {d[0]:6.1f} x {d[1]:6.1f} x {d[2]:6.1f}  fits X2D: {ok}")
        cq.exporters.export(shape, str(OUT / f"{name}.stl"), tolerance=0.03, angularTolerance=0.08)
        try:
            cq.exporters.export(shape, str(OUT / f"{name}.step"))
        except Exception:
            pass
        man["parts"].append(dict(name=name, stl=f"{name}.stl", print_rotation=rot, bed=how))
    (OUT / "manifest.json").write_text(json.dumps(man, indent=1))


if __name__ == "__main__":
    main()
