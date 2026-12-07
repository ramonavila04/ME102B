"""Assemblies for Onshape (and viewing), built from the current print parts.

    python cad/variants/v2_v7_x2d/assembly.py [kit]        (default sambucol_s70)

Writes to cad/variants/v2_v7_x2d/assembly/:
  module_<kit>.step      one module, every part a separate named body (module frame:
                         z up, the deck top at z = 0)
  module_<kit>.stl       the same, one mesh, for quick viewing
  dispenser_<kit>.step   six modules on the V7 housing parts (the six modules are instances
                         of one sub-assembly, so the file stays small)
Bought parts (shaft, bearings, gearmotor, screws) are simple stand-ins of the right size.
"""
from __future__ import annotations

import importlib.util
import math
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]


def _load(name, path):
    s = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(s)
    s.loader.exec_module(mod)
    return mod


import os
# with V7_SET=beam_floor (the default) the chute carries the one beam break, so the modules get the
# no-beam back plate. Set before the module build loads, which reads V2_BEAM once.
if os.environ.get("V7_SET", "beam_floor") in ("beam_floor", "funnel_v6"):
    os.environ.setdefault("V2_BEAM", "0")
X = _load("x2d", HERE / "build.py")
A = _load("v7asm", ROOT / "cad" / "variants" / "v2_v7_module" / "assemble.py")
sys.path.insert(0, str(ROOT / "cad" / "variants" / "v2_v7_vertical"))
import concept as C  # noqa: E402

m, b = X.m, X.b
OUT = HERE / "assembly"
CHUTE = True    # the dispenser assembly uses the jam-free chute set instead of the V7 funnel
import os
# 5 Dec: V7_SET=beam_floor -> chute v5 with the beam break and the electronics floor
# (cad/variants/v7_floor_elec), written as dispenser_<kit>_beam_floor.step
# 7 Dec: V7_SET=funnel_v6 -> the round funnel (cad/variants/v2_v7_module/funnel_v6.py) with the beam
# break, on its cradle on the same electronics floor, written as dispenser_<kit>_funnel_v6.step
SET = os.environ.get("V7_SET", "beam_floor")
FLOOR_SETS = ("beam_floor", "funnel_v6")
CHUTE_DIR = ROOT / "cad" / "variants" / "v2_v7_module" / {"beam_floor": "chute_v5_beam", "funnel_v6": "funnel_v6"}.get(SET, "chute_v4")
FLOOR_DIR = ROOT / "cad" / "variants" / "v7_floor_elec" / "parts"

COL = {"printed": cq.Color(0.95, 0.55, 0.65), "printed2": cq.Color(0.55, 0.75, 0.95),
       "disc": cq.Color(0.70, 0.80, 0.95), "metal": cq.Color(0.75, 0.75, 0.78),
       "motor": cq.Color(0.80, 0.65, 0.30), "screw": cq.Color(0.15, 0.15, 0.15)}


def canister_solid(pp):
    """The print canister as an exact solid (throat trimmed at the stub's top face, then cap
    slab, key, crush ribs and screw ears), matching the print STL to 0.07 cm³."""
    z_top = -pp["depth"] - b.RUN + C.stub_l(pp)
    cut = C.m.to_module(cq.Workplane("XY").workplane(offset=z_top - 400).rect(800, 800).extrude(400))
    can = C.throat_and_canister(pp).cut(cut).union(C.cap_slab(pp)).union(C.crush_ribs(pp))
    return can.union(C.canister_ears(pp)) if C.SCREW_EARS else can


def screws(pp, L):
    """Stand-ins for the screws: canister (2 × M3 × 10 into inserts in the stub), mount to posts (2 × M3 × 12),
    strap (2 × M3 × 16), gearbox face to mount (2 × M1.6 × 3), stand (4 × M3 × 12). Module frame."""
    out = []
    z0 = -pp["depth"] - b.RUN
    ztop = z0 + C.stub_l(pp) + C.EAR_H
    for a in C.EAR_ANGLES:
        t = math.radians(a)
        x, y = C.EAR_BOLT_R * math.cos(t), C.EAR_BOLT_R * math.sin(t)
        s = (cq.Workplane("XY").workplane(offset=ztop - 10).center(x, y).circle(1.5).extrude(10)
             .union(cq.Workplane("XY").workplane(offset=ztop).center(x, y).circle(2.75).extrude(3)))
        out.append((f"screw_canister_M3x10_{int(a)}", C.m.to_module(s)))
    gw, gh = b.GEARBOX
    xh, yh = gw / 2 + b.RUN, gh / 2 + b.RUN
    ex = xh + m.SLEEVE_WALL + m.EAR / 2
    for sx in (-1, 1):
        s = (cq.Workplane("XY").workplane(offset=-7).center(sx * m.POST_XY[0], 0).circle(2.75).extrude(3)
             .union(cq.Workplane("XY").workplane(offset=-4).center(sx * m.POST_XY[0], 0).circle(1.5).extrude(12)))
        out.append((f"screw_mount_M3x12_{'R' if sx > 0 else 'L'}", m.to_module(s.translate((0, -m.CD, L["mount_front"])))))
        s = (cq.Workplane("XZ").workplane(offset=yh + 6).center(sx * ex, m.STRAP_Z).circle(2.75).extrude(-3)
             .union(cq.Workplane("XZ").workplane(offset=yh + 3).center(sx * ex, m.STRAP_Z).circle(1.5).extrude(-16)))
        out.append((f"screw_strap_M3x16_{'R' if sx > 0 else 'L'}", m.to_module(s.translate((0, -m.CD, L["mount_front"])))))
        # 7 Dec: M1.6 × 3 pan head from the gear side through the mount's front wall into the gearbox face
        s = (cq.Workplane("XY").workplane(offset=-m.FACE_POCKET_D).center(sx * m.FACE_SCREW_X, 0).circle(1.5).extrude(1.2)
             .union(cq.Workplane("XY").workplane(offset=-m.FACE_POCKET_D - 3.0).center(sx * m.FACE_SCREW_X, 0).circle(0.75).extrude(3.0)))
        out.append((f"screw_motor_face_M1.6x3_{'R' if sx > 0 else 'L'}", m.to_module(s.translate((0, -m.CD, L["mount_front"])))))
    xo = m.CHEEK_X + m.CHEEK_T
    for i, (x, y, z) in enumerate(m.tab_holes_local(pp)):
        sg = 1 if x > 0 else -1
        s = (cq.Workplane("YZ").workplane(offset=min(sg * xo, sg * (xo - 10))).center(y, z).circle(1.5).extrude(10)
             .union(cq.Workplane("YZ").workplane(offset=xo if sg > 0 else -xo - 3).center(y, z).circle(2.75).extrude(3)))
        out.append((f"screw_stand_M3x10_{i}", m.to_module(s)))
    return out


def _cyl(axis, pos, a, c, r, length):
    """Cylinder starting at `pos` along `axis` (x or y), centred on (a, c), running `length` (signed)."""
    if axis == "x":
        return cq.Workplane("YZ").workplane(offset=pos).center(a, c).circle(r).extrude(length)
    return cq.Workplane("XZ").workplane(offset=-pos).center(a, c).circle(r).extrude(-length)


def beam_sensors(g):
    """Stand-ins for the Adafruit 2167 pair (GrabCAD: body 20 × 10 × 8, Ø8 ring 1.02 proud, Ø3 LED 2.15 beyond),
    plus the dowels and caps (side mount) or clips and M3 screws (vertical mount). Local frame -> module frame."""
    st = g["stand"]
    out = []
    for i, nm in enumerate(("emitter", "receiver")):
        ax, pos, a, c_, d = st["lenses"][i]   # housing face position, coordinates, direction toward the duct
        body = m._box(*st["bodies"][i]).union(_cyl(ax, pos, a, c_, 4.0, 1.02 * d)).union(_cyl(ax, pos + 1.02 * d, a, c_, 1.5, 2.15 * d))
        out.append((f"ir_{nm}_adafruit2167", m.to_module(body), "screw"))
        if "dowels" in st:
            ax, pos, a, c_, d = st["dowels"][i]   # pad face, coordinates, outward direction
            dowel = _cyl(ax, pos - d * m.DOWEL_DEPTH, a, c_, m.DOWEL_D / 2, d * (m.DOWEL_DEPTH + 8.0 + 3.0))
            cap = _cyl(ax, pos + d * 8.0, a, c_, 3.0, d * 4.0)
            out.append((f"dowel_{nm}", m.to_module(dowel), "screw"))
            out.append((f"07_dowel_cap_{nm}", m.to_module(cap), "printed2"))
        else:
            out.append((f"07_beam_clip_{nm}", m.to_module(m._box(*st["clips"][i])), "printed2"))
            ax, pos, a, c_, d = st["screws"][i]
            out.append((f"screw_beam_clip_M3x8_{nm}", m.to_module(_cyl(ax, pos, a, c_, 1.5, -8.0 * d).union(_cyl(ax, pos, a, c_, 2.75, 3.0 * d))), "screw"))
    return out


def module_parts(kit):
    pp = b.pocket_params(kit)
    L = m.frames(pp)
    B = {n: (c, s, bought) for n, c, s, bought in A.module_bodies(kit)}
    ref = max((X.b.pocket_params(p) for p in X.m.KITS), key=lambda q: q["depth"])
    shaft = A.cyl(b.DRIVE_D / 2, L["shaft_front"] - 50.8, L["shaft_front"])   # the team's 2" shafts
    parts = [
        (f"02_disc_{kit}", B["disc"][1], "disc"),
        (f"03_backplate_{kit}_{b.BEARING}" + {"1": "", "0": "_nobeam", "mount": "_beammount"}[m.BEAM_MODE], X.backplate_with_pilots(kit, module_frame=True), "printed"),
        ("04_stub_insert_columns", C.m.to_module(C.stub(pp)), "printed2"),
        ("05_canister_screw_ears", canister_solid(pp), "printed2"),
        ("06_stand", X.make_stand(ref), "printed"),
        ("07_shaft_gear", B["shaft_gear"][1], "printed"),
        ("07_motor_gear", B["motor_gear"][1], "printed"),
        ("07_motor_mount", B["motor_mount"][1], "printed"),
        ("07_strap", B["strap"][1], "printed"),
        ("shaft_quarter_inch_2in", m.to_module(shaft), "metal"),
        (f"bearing_front_{b.BEARING}", B["bearing_front_R4ZZ"][1], "metal"),
        (f"bearing_rear_{b.BEARING}", B["bearing_rear_R4ZZ"][1], "metal"),
        ("gearmotor_pololu_encoder", B["gearmotor"][1], "motor"),
    ]
    if "spacer" in B:
        parts.append(("07_front_washer", B["spacer"][1], "printed"))
    if m.BEAM_MODE == "mount" and m.LAST_BEAM is not None:
        parts += beam_sensors(m.LAST_BEAM)
    parts += [(n, s, "screw") for n, s in screws(pp, L)]
    return parts


def main():
    kit = sys.argv[1] if len(sys.argv) > 1 else "sambucol_s70"
    OUT.mkdir(exist_ok=True)
    parts = module_parts(kit)
    mod = cq.Assembly(name=f"module_{kit}")
    for n, s, c in parts:
        mod.add(s, name=n, color=COL[c])
    mod.save(str(OUT / f"module_{kit}.step"))
    comp = cq.Compound.makeCompound([s.val() for _, s, _ in parts])
    cq.exporters.export(cq.Workplane(obj=comp), str(OUT / f"module_{kit}.stl"), tolerance=0.05, angularTolerance=0.1)
    print("module:", len(parts), "parts")
    tag = f"_{SET}" if SET in FLOOR_SETS else ""
    disp = cq.Assembly(name=f"dispenser_{kit}{tag}")
    grey = cq.Color(0.9, 0.9, 0.9)
    for n, s in A.v7_parts():
        if CHUTE and n.startswith("Funnel") and not n.startswith("Funnel_mounts"):
            continue          # replaced by the jam-free chute set below
        if SET in FLOOR_SETS and n.startswith("Funnel_mounts"):
            continue          # the V7 funnel's mounts: not used with the chute
        if SET in FLOOR_SETS and n == "Enclosure":
            deck, shell, _, small = X.Ly.v7_enclosure_pieces()
            disp.add(cq.Workplane(obj=deck), name="v7_deck", color=grey)
            disp.add(cq.Workplane(obj=shell), name="v7_shell", color=grey)
            for i, sm in enumerate(small):
                disp.add(cq.Workplane(obj=sm), name=f"v7_insert_{i}", color=COL["metal"])
            disp.add(cq.importers.importStep(str(FLOOR_DIR / "lower_body_rear_elec.step")), name="09_lower_body_rear_elec", color=grey)
            disp.add(cq.importers.importStep(str(HERE / "parts" / "lower_body_front.step")), name="09_lower_body_front", color=grey)
            for nm in ("breadboard_A", "breadboard_B", "feather_A", "feather_B"):
                disp.add(cq.importers.importStep(str(FLOOR_DIR / f"standin_{nm}.step")), name=f"standin_{nm}",
                         color=cq.Color(0.95, 0.95, 0.9) if "board" in nm else cq.Color(0.2, 0.3, 0.35))
            continue
        disp.add(s, name="v7_" + n.replace(" ", "_"), color=grey)
    if CHUTE and SET == "funnel_v6":   # enclosure frame, as funnel_v6.py writes them
        for n in ("funnel", "cradle_post96"):   # 7 Dec: no pill cup, the pills fall into the scale's tray
            disp.add(cq.importers.importStep(str(CHUTE_DIR / f"{n}.step")), name=f"08_{n}", color=COL["printed2"])
        for sd in ("emitter", "receiver"):
            disp.add(cq.importers.importStep(str(CHUTE_DIR / f"ir_{sd}_adafruit2167.step")), name=f"ir_{sd}", color=COL["screw"])
            disp.add(cq.importers.importStep(str(CHUTE_DIR / f"dowel_{sd}.step")), name=f"dowel_{sd}", color=COL["motor"])
            disp.add(cq.importers.importStep(str(CHUTE_DIR / f"dowel_cap_{sd}.step")), name=f"07_dowel_cap_{sd}", color=COL["printed"])
    elif CHUTE:   # enclosure frame, as cad/variants/v2_v7_module/chute.py writes them
        names = ["chute", "bracket_front", "pill_cup"]
        names += [] if SET == "beam_floor" else ["bracket_right", "bracket_left"]
        for n in names:
            disp.add(cq.importers.importStep(str(CHUTE_DIR / f"{n}.step")), name=f"08_{n}", color=COL["printed2"])
        if SET == "beam_floor":
            # 6 Dec: one yoke across both side posts replaces the left and right brackets
            disp.add(cq.importers.importStep(str(CHUTE_DIR / "yoke_post96.step")), name="08_yoke_post96", color=COL["printed2"])
            for sd in ("emitter", "receiver"):
                disp.add(cq.importers.importStep(str(CHUTE_DIR / f"ir_{sd}_adafruit2167.step")), name=f"ir_{sd}", color=COL["screw"])
                disp.add(cq.importers.importStep(str(CHUTE_DIR / f"dowel_{sd}.step")), name=f"dowel_{sd}", color=COL["motor"])
                disp.add(cq.importers.importStep(str(CHUTE_DIR / f"dowel_cap_{sd}.step")), name=f"07_dowel_cap_{sd}", color=COL["printed"])
    for k in range(6):
        loc = cq.Location(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), m.MOD_ANGLES[k] - 90) * cq.Location(cq.Vector(0, m.MOD_R, 0))
        disp.add(mod, name=f"module_{k + 1}", loc=loc)
    disp.save(str(OUT / f"dispenser_{kit}{tag}.step"))
    print("dispenser: V7 parts + 6 modules")


if __name__ == "__main__":
    main()
