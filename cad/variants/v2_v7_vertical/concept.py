#!/usr/bin/env python3
"""The V2 inclined-disc module with a VERTICAL canister, on the V7 housing.

    python cad/variants/v2_v7_vertical/concept.py [iron|small]
        writes <kit>/stub.stl, <kit>/canister.stl, <kit>/manifest.json (printable parts),
        <kit>/sim_*.stl (simulator) and concept/*.stl, and prints the module's size
    python cad/check_printability.py cad/variants/v2_v7_vertical/<kit>/manifest.json

The V7-fit module (cad/variants/v2_v7_module) keeps the V2 hopper, a cylinder coaxial with
the disc, so it leans 40 deg outward and the hopper tops reach 148 mm from the axis. Here
only the part of the hopper next to the disc is kept (the bore that the disc's pockets fill
from, STUB_L along the axis, with the exit relief); above it a throat turns into an upright
canister standing over the module, as the V7 canisters do. Everything behind the disc
(back plate, duct, bearings, 1:1 gears, gearmotor, stand) is the v2_v7_module's, unchanged.

The throat opens into the bore through a D-shaped mouth whose straight edge is where the V2
half-cover's edge was, and the throat's solid closes the upper half of the bore: tablets
falling down the canister slide down its flat wall into the lower half of the bore, away from
the exit at the top of the disc, as in the V2. No separate cover.

Printed as two parts per module in place of the V2 hopper and cover: the stub (flange down,
bolted to the back plate as the hopper was) and the canister (throat + cap + upright rim, one
piece, open top on the bed), glued onto the stub's top face and located by the cap slab.
"""
from __future__ import annotations

import importlib.util
import math
import numpy as np
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
_s = importlib.util.spec_from_file_location("v7m", ROOT / "cad" / "variants" / "v2_v7_module" / "build.py")
m = importlib.util.module_from_spec(_s)
_s.loader.exec_module(m)
b = m.b

STUB_L_KIT = {"sjw_long": 35.0}   # longer straight bore for capsules (see stub_l)


def stub_l(pp):
    """Straight bore kept along the disc axis before the throat turns upright. Capsules: with
    20 mm, a 12-capsule pour leaves ~6 within 15 mm of the disc (the leaning V2 hopper, 70 mm
    of bore: ~3.3), and the crowd there stacks (doubles) and pinches (jams)."""
    return STUB_L_KIT.get(pp["pill"], STUB_L)


STUB_L = 20.0        # bore kept along the axis from the hopper flange: 15 mm in front of the disc
                     # face (V2: HOPPER_DEPTH 70); longer would push the bore wall past r 111
CAN_R = 30.0         # canister inner radius (V7 canister: 67.5 mm square outside)
CAN_WALL = 2.4
CAN_TOP_Z = 147.5    # canister top above the deck, as the V7 canisters
CAN_Y = 6.0          # canister axis, module y (+ = outward): 6 mm out of the V7 canister line,
                     # so the throat's inner side is steep enough (tube edge at r 110)
THROAT_Z = 144.0     # where the throat becomes the vertical canister (module z). The throat's
                     # inner (flat) wall must rise from the bore's top rim to the tube steeper
                     # than the stub's 50 deg top face, or the wall and the outside meet in a
                     # knife edge; at 144 every throat wall is 61 deg or steeper. That leaves a
                     # 2.5 mm upright rim at the top.


R_ENVELOPE = 111.0   # everything stays inside the V7 body's 113 mm radius (2 mm margin)


def envelope_local():
    """The V7 body's cylinder (enclosure axis, r R_ENVELOPE) in the local disc frame."""
    cyl = cq.Workplane("XY").workplane(offset=-50).center(0, -m.MOD_R).circle(R_ENVELOPE).extrude(400)
    return m.from_module(cyl)


def stub(pp):
    """V2 hopper (flange, bore wall, exit-relief boss) cut off STUB_L above its flange, and
    its flange trimmed to the V7 body's radius."""
    h = m.make_hopper(pp)
    z0 = -pp["depth"] - b.RUN
    keep = cq.Workplane("XY").workplane(offset=z0 - 5).rect(400, 400).extrude(stub_l(pp) + 5)
    s = h.intersect(keep).intersect(envelope_local())
    if SCREW_EARS:
        # canister lock with short screws (the team's kit stops at M3 × 16): a column on the
        # flange at each canister-ear position, merged with the stub wall, with an M3 heat-set
        # insert in its top; the canister ear screws into it with M3 × 10. The flange holes at 225/315 are
        # left unused (the stub still bolts down at 45/135).
        z_top = z0 + stub_l(pp)
        for a in EAR_ANGLES:
            t = math.radians(a)
            x, y = EAR_BOLT_R * math.cos(t), EAR_BOLT_R * math.sin(t)
            col = cq.Workplane("XY").workplane(offset=z0).center(x, y).circle(COLUMN_R).extrude(z_top - z0)   # from the bed
            s = s.union(col.intersect(envelope_local()))
            s = s.cut(cq.Workplane("XY").workplane(offset=z_top - INSERT_DEPTH).center(x, y).circle(2.0).extrude(INSERT_DEPTH + 1))
            s = s.cut(cq.Workplane(obj=cq.Solid.makeCone(2.0 + 0.6 + 0.01, 2.0 - 0.01, 0.62, cq.Vector(x, y, z_top + 0.01), cq.Vector(0, 0, -1))))
    # 1 mm fillets on the flange's outer vertical corners; the bore is untouched
    return m.soften(s, keep=lambda e: min(math.hypot(v.X, v.Y) for v in e.Vertices()) < 33.5, vert_r=1.0)


def _rings(pp, z_l, inset, lift, wall, chord=None):
    """Matching polygon rings: the stub's actual bore opening at local height z_l (the V2
    bore narrows on the pool side, so it is not a circle), and the upright tube at
    THROAT_Z + lift. Point k of both rings points the same way in plan, so the ruled throat
    between them cannot twist."""
    n = 360
    lo, hi = [], []
    c0 = m.pt_module((0.0, 0.0, z_l))
    for k in range(n):
        th = 2 * math.pi * k / n
        r = b.bore_r(th, z_l) + wall - inset   # bore_r takes the height above the disc face
        x, y = r * math.cos(th), r * math.sin(th)
        if chord is not None and y > chord:
            y = chord                           # D-shaped opening: straight edge along the cover
        lo.append(cq.Vector(*m.pt_module((x, y, z_l))))
        d = m.pt_module((math.cos(th), math.sin(th), z_l))
        phi = math.atan2(d[1] - c0[1], d[0] - c0[0])
        R = CAN_R + wall
        hi.append(cq.Vector(R * math.cos(phi), CAN_Y + R * math.sin(phi), THROAT_Z + lift))
    return cq.Wire.makePolygon(lo, close=True), cq.Wire.makePolygon(hi, close=True)


def throat_and_canister(pp, return_inner=False):
    """Ruled throat from the stub's top opening (in the disc's tilted plane) up to the
    canister top. The inner loft runs 1 mm past both ends, so the cut opens them cleanly."""
    z0 = -pp["depth"] - b.RUN
    z_l = z0 + stub_l(pp) - 1.0          # 1 mm inside the stub: the solids overlap
    # The throat's outside follows the whole bore, but its opening is D-shaped: the straight
    # edge is the V2 half-cover's edge (local y = COVER_Y). The solid between them caps the
    # upper half of the stub, so the throat does the cover's job and there is no separate
    # cover: with one, its top face and the throat's flat wall made a level V-groove that
    # held tablets. Now the flat wall runs straight down into the bore.
    # One ruled loft through three matching rings (the bore opening, THROAT_Z, the canister
    # top) for the outside, and one for the opening: throat and upright tube are one solid
    # with no joint, so no ledge or sliver where they meet.
    def loft(z, lift, wall, chord, top_extra, inset=0.0):
        lo, hi = _rings(pp, z, inset, lift, wall, chord=chord)
        top = hi.translate(cq.Vector(0, 0, CAN_TOP_Z + top_extra - (THROAT_Z + lift)))
        return cq.Solid.makeLoft([lo, hi, top], True)
    outer = loft(z_l, 0.0, b.WALL, None, 0.0)
    # closed-pocket kits line the stub's bore with a RIB_DEPTH rib: the opening starts at the
    # lined bore, so the rib's cut end is not left as a shelf at the joint
    liner = b.RIB_DEPTH if pp.get("closed") else 0.0
    inner = loft(z_l - 1.0, 0.0, 0.0, mouth_y(pp), 1.0, inset=liner)
    if return_inner:
        return inner
    throat = cq.Workplane(obj=outer).cut(cq.Workplane(obj=inner))
    if pp.get("hub_r", 0.0) > 0:
        # long-pill discs: the hub cone rises to ~34 mm; a mouth edge below the bore's centre
        # (MOUTH_Y_KIT) puts the throat's solid over it, so it gets the cap's clearance too
        z_top = -pp["depth"] - b.RUN + stub_l(pp)
        throat = throat.cut(m.to_module(cq.Workplane(obj=hub_clearance(pp, 0.0))))   # cone + 1 mm tip only
    return throat


MOUTH_Y_KIT = {"sjw_m12": -12.0, "sjw_m18": -18.0, "sjw_m0": 0.0, "sjw_m6": 6.0}


def mouth_y(pp):
    """Straight edge of the throat's D-shaped mouth (local y); the cap closes the bore above it.
    Default: the V2 cover's edge (COVER_Y = +12), the whole lower half open. Capsules: a lower
    edge leaves only a crescent along the low wall, over the pool, so fewer capsules crowd the
    space in front of the disc (the vertical canister heaped ~7 there, the leaning hopper ~3)
    and the cap carries the column above."""
    return MOUTH_Y_KIT.get(pp["pill"], b.COVER_Y)


CAP_T = 2.4          # slab under the throat's cap (local z, into the stub's bore)
CAP_CLEAR = 0.15     # radial clearance to the bore, as the V2 cover's lip
KEY_CLEAR = 0.3      # all round the key in the exit-relief groove
CAP_OVER = 0.5       # slab top above the stub's top face, into the throat's solid
CAP_OVER_KIT = {"sjw": 0.9, "sjw_nh": 0.9, "sjw_skim": 0.9, "sjw_long": 0.9, "sjw_m12": 0.9, "sjw_m18": 0.9, "sjw_m0": 0.9, "sjw_m6": 0.9, "sambucol": 0.7}   # at 0.5 the slab's top edge lands on the capsule kit's throat
                               # wall and the union pinches (4 non-manifold edges)


def cap_slab(pp):
    """The flat wall leaves the D's straight edge almost along the stub's top plane, so the
    solid closing the upper half of the bore is a knife-edge wedge there. This slab, CAP_T
    thick, fills the bore's upper half (local y > COVER_Y) just below the stub's top, as the V2
    cover's lip did: it makes the cap solid, and it locates the throat in the stub. Its
    straight edge faces down (local -y is 40 deg below level in the module), so tablets
    sliding off the flat wall fall past it into the lower half of the bore."""
    z0 = -pp["depth"] - b.RUN
    z_top = z0 + stub_l(pp)
    liner = b.RIB_DEPTH if pp.get("closed") else 0.0   # closed-pocket kits line the bore with a rib
    over = CAP_OVER_KIT.get(pp["pill"], CAP_OVER)

    def rad(th):
        return min(b.bore_r(th, z_top), b.bore_r(th, z_top - CAP_T - 0.5)) - liner - CAP_CLEAR

    def ends(lo, hi):                    # where the bore outline crosses y = COVER_Y
        for _ in range(50):
            mid = 0.5 * (lo + hi)
            if (rad(mid) * math.sin(mid) > my) == (rad(lo) * math.sin(lo) > my):
                lo = mid
            else:
                hi = mid
        return 0.5 * (lo + hi)

    my = mouth_y(pp)
    t0, t1 = ends(-math.pi / 2, math.pi / 2), ends(1.5 * math.pi, math.pi / 2)
    n = 180
    ts = [t0 + (t1 - t0) * k / n for k in range(n + 1)]
    # 8 deg draft on the curved edge (narrower at the bottom): printed with the tube end on the
    # bed, the top of that edge would otherwise overhang at 40 deg.
    d = (CAP_T + over) * math.tan(math.radians(8.0))

    def ring(z, dr):
        return cq.Wire.makePolygon([cq.Vector((rad(t) - dr) * math.cos(t), (rad(t) - dr) * math.sin(t), z)
                                    for t in ts], close=True)
    slab = cq.Solid.makeLoft([ring(z_top - CAP_T, d), ring(z_top + over, 0.0)], True)
    # key: a tab into the stub's exit-relief groove (it runs the bore's full height at the
    # top), KEY_CLEAR undersize, same draft. The half-round slab alone could turn in the round
    # bore, and the canister be glued on twisted; with the key it fits one way only.
    def outline(z, grow):
        pts = b.relief_outline(pp, grow)
        r_in = b.R_DISC - 1.0 - liner - 2.0          # inner edge well inside the slab
        pts = pts[:-3] + [(x * r_in / math.hypot(x, y), y * r_in / math.hypot(x, y)) for x, y in pts[-3:]]
        return cq.Wire.makePolygon([cq.Vector(x, y, z) for x, y in pts], close=True)
    key = cq.Solid.makeLoft([outline(z_top - CAP_T, -KEY_CLEAR - d), outline(z_top + over, -KEY_CLEAR)], True)
    cap = slab.fuse(key)
    if pp["pill"] in SKIM_Z:
        cap = cap.fuse(skimmer(pp, z_top - CAP_T + 0.3))
    if pp.get("hub_r", 0.0) > 0:
        cap = cap.cut(hub_clearance(pp, z_top + over + 1.0))
    return m.to_module(cq.Workplane(obj=cap.clean()))


HUB_CLEAR = 1.0   # radial clearance round the long-pill disc's hub and its 60° cone (0.87 mm normal)


def hub_clearance(pp, z_end):
    """The long-pill discs (capsule, caplet) have a central hub, hub_h tall, with a 60° cone
    rising to r 4 at ~34 mm. The cap slab reaches across the bore at ~13–16 mm, through that
    cone: 145 mm³ of overlap with the turning disc in the first capsule canister (the
    simulator does not collide the rotor with fixed parts, so it did not show). This volume is
    cut from the cap."""
    hr, hh = pp["hub_r"] + HUB_CLEAR, pp["hub_h"]
    tan = math.tan(math.radians(b.LONG_CONE_DEG))
    r_top = 4.0 + HUB_CLEAR
    z_cone = hh + (hr - r_top) * tan
    cyl = cq.Solid.makeCylinder(hr, hh + 1.0, cq.Vector(0, 0, -1.0))
    cone = cq.Solid.makeCone(hr, r_top, z_cone - hh, cq.Vector(0, 0, hh))
    tip = cq.Solid.makeCylinder(r_top, max(z_end - z_cone, 1.0), cq.Vector(0, 0, z_cone))
    return cyl.fuse(cone).fuse(tip)


SCREW_EARS = True
COLUMN_R = 3.75               # stub column under each ear: 1.75 mm of plastic round a Ø4.0 insert hole
INSERT_DEPTH = 7.0            # insert hole depth from the stub's top face (M3 insert up to 6 mm long)
EAR_ANGLES = (200.0, 340.0)   # canister screw positions (local angle). At the flange bolts (225/315, r 36)
                              # the V7 body trim (r 111 from the enclosure axis) cut each ear and stub column
                              # through the hole; here hole, ear wall and column stay inside it
EAR_BOLT_R = 34.5             # canister screw radius (local): 2.5 mm of wall from the insert hole to the bore
EAR_H = 5.0                   # ear thickness above the stub's top face
EAR_D = 8.6                   # ear width: ≥ 1.2 mm round the Ø3.4 teardrop hole even at the drafted (narrower) base
EAR_R_IN = 31.0               # inner end of the ear, inside the throat wall (bore 30.4)


def canister_ears(pp):
    """Positive lock, no glue (the 0.15 mm crush ribs did not hold). Two ears on the canister,
    on the stub's top face over two of its flange bolts. Those two bolts become M3 × 30: through
    the ear, down the outside of the stub (1.7 mm clear of its wall), through the flange and the
    back plate into the same inserts. Module frame."""
    z0 = -pp["depth"] - b.RUN
    z_top = z0 + stub_l(pp)
    ears = None
    for a in EAR_ANGLES:
        t = math.radians(a)
        rm = 0.5 * (EAR_BOLT_R + EAR_R_IN)
        ln = EAR_BOLT_R - EAR_R_IN + EAR_D
        # 8° draft (narrower at the stub's face): the canister prints open top down, where
        # walls parallel to the stub axis lean 40° from horizontal
        dr = EAR_H * math.tan(math.radians(8.0))
        e = (cq.Workplane("XY").workplane(offset=z_top).center(rm * math.cos(t), rm * math.sin(t))
             .slot2D(ln - 2 * dr, EAR_D - 2 * dr, a).workplane(offset=EAR_H).slot2D(ln, EAR_D, a).loft())
        # teardrop hole: the canister prints open top down, so this hole runs ~50° off
        # vertical and its upper side would be a ceiling; the point faces print-up
        cx, cy = EAR_BOLT_R * math.cos(t), EAR_BOLT_R * math.sin(t)
        o = np.array(m.pt_module((0.0, 0.0, 0.0)))
        up = -np.array([np.array(m.pt_module(e_))[2] - o[2] for e_ in ((1, 0, 0), (0, 1, 0))])  # module −z, local xy
        up = up / np.linalg.norm(up)
        px, py = -up[1], up[0]
        r = 1.7
        tip = (cx + up[0] * r * math.sqrt(2), cy + up[1] * r * math.sqrt(2))
        side = [(cx + px * r / math.sqrt(2) + up[0] * r / math.sqrt(2), cy + py * r / math.sqrt(2) + up[1] * r / math.sqrt(2)),
                (cx - px * r / math.sqrt(2) + up[0] * r / math.sqrt(2), cy - py * r / math.sqrt(2) + up[1] * r / math.sqrt(2))]
        tri = cq.Workplane("XY").workplane(offset=z_top - 1).polyline([side[0], tip, side[1], (cx, cy)]).close().extrude(EAR_H + 2)
        e = e.cut(cq.Workplane("XY").workplane(offset=z_top - 1).center(cx, cy).circle(r).extrude(EAR_H + 2)).cut(tri)
        ears = e if ears is None else ears.union(e)
    ears = m.to_module(ears.intersect(envelope_local()))
    return ears.cut(cq.Workplane(obj=throat_and_canister(pp, return_inner=True)))


SKIM_Z = {"sjw_skim": 5.5, "sambucol_s70w": 2.4}   # skimmer underside above the disc face, per kit
SKIM_DRAFT = 8.0             # deg, on the curved faces (printed with the tube end on the bed)


def skimmer(pp, z_hi):
    """Capsules: the cap slab sits ~13 mm above the disc face, so a second capsule (7.75 mm)
    can lie on one seated in a pocket (3.6 mm proud) and ride with it to the exit (a double,
    full-canister seed 2002). The skimmer fills the bore's upper half (y > COVER_Y) down to
    SKIM_Z above the face, over the pocket track only (outside the disc's hub, which stands
    hub_h above the face): a seated capsule passes under it with ~1.9 mm to spare, a capsule
    lying on it meets the skimmer's straight edge and falls back to the pool (gravity in the
    disc plane points away from that edge)."""
    z_lo = SKIM_Z[pp["pill"]]
    p = b.PILLS[pp["pill"]]
    proud = (p.width if p.kind == "capsule" else p.thickness) + p.tol - pp["depth"]   # seated pill above the face
    assert z_lo > proud + 0.5, "skimmer must clear a seated pill"
    # over the pocket track only: outside a long-pill disc's hub, or inside the notches' inner edge
    r_in = pp["hub_r"] + 1.0 if pp.get("hub_r", 0.0) > 0 else pp["r_inner"] - 1.0
    zs = [z_lo + (z_hi - z_lo) * k / 8 for k in range(9)]

    def rad(t):
        return min(b.bore_r(t, z) for z in zs) - CAP_CLEAR

    def cross(rf, lo, hi):              # angle where r(t)·sin t = COVER_Y, between lo and hi
        for _ in range(50):
            mid = 0.5 * (lo + hi)
            if (rf(mid) * math.sin(mid) > b.COVER_Y) == (rf(lo) * math.sin(lo) > b.COVER_Y):
                lo = mid
            else:
                hi = mid
        return 0.5 * (lo + hi)

    def ring(z, dr):
        ro = lambda t: rad(t) - dr
        ri = lambda t: r_in + dr
        a0, a1 = cross(ro, 0.0, math.pi / 2), cross(ro, math.pi, math.pi / 2)
        c0, c1 = cross(ri, 0.0, math.pi / 2), cross(ri, math.pi, math.pi / 2)
        n = 120
        pts = [(ro(t) * math.cos(t), ro(t) * math.sin(t)) for t in (a0 + (a1 - a0) * k / n for k in range(n + 1))]
        pts += [(ri(t) * math.cos(t), ri(t) * math.sin(t)) for t in (c1 + (c0 - c1) * k / n for k in range(n + 1))]
        return cq.Wire.makePolygon([cq.Vector(x, y, z) for x, y in pts], close=True)
    d = (z_hi - z_lo) * math.tan(math.radians(SKIM_DRAFT))
    return cq.Solid.makeLoft([ring(z_lo, d), ring(z_hi, 0.0)], True)


def module_bodies(kit: str):
    """(name, solid in the module frame) for one vertical-canister module."""
    sp = importlib.util.spec_from_file_location("v7asm", ROOT / "cad" / "variants" / "v2_v7_module" / "assemble.py")
    a = importlib.util.module_from_spec(sp)
    sp.loader.exec_module(a)
    pp = b.pocket_params(kit)
    out = [(n, s) for n, c, s, bought in a.module_bodies(kit) if n not in ("hopper", "cover")]
    out.append(("stub", m.to_module(stub(pp))))
    out.append(("throat", throat_and_canister(pp)))
    out.append(("cap", cap_slab(pp)))
    return out


def module_to_world(shape):
    """Module frame -> the V2 world frame the simulator uses (to_module's inverse without
    the tilt: the module frame is the V2 world turned 180 deg about z and moved)."""
    return shape.translate((0, -m.Y0, -m.Z0)).rotate((0, 0, 0), (0, 0, 1), 180)


def export_sim(kit: str, out: Path):
    """Static parts in the V2 world, for the simulator: the bore stub, the throat + upright
    canister. Stub and throat overlap by 1 mm; the simulator collides each
    static part on its own, so they are not unioned (OpenCASCADE's boolean of the curved bore
    and the ruled throat fails for some disc depths)."""
    pp = b.pocket_params(kit)
    out.mkdir(parents=True, exist_ok=True)
    for name, shape in (("sim_hopper", m.to_module(stub(pp))), ("sim_throat", throat_and_canister(pp)),
                        ("sim_cap", cap_slab(pp))):
        cq.exporters.export(module_to_world(shape), str(out / f"{name}.stl"), tolerance=0.02, angularTolerance=0.08)


# ------------------------------------------------------------------ canister lock
# Crush ribs: no glue, no screws. Four thin ribs on the cap slab's curved edge stand
# RIB_INTERF proud of the stub's bore; pressed in, they deform and hold the canister by
# friction (gravity already seats it). They follow the slab's 8° draft, so the grip builds as
# it goes in and the canister prints with no support. Print files only: the ribs press into
# the bore wall, nowhere near the pill path, so the simulation's cap is unchanged.
RIB_ANGLES = (30.0, 50.0, 130.0, 150.0)   # local angle on the slab arc; the exit relief (about
                                          # 57–123°) is wider than the bore, a rib there would not grip
RIB_ANGLES_KIT = {"sjw": (30.0, 40.0, 140.0, 150.0), "sjw_nh": (30.0, 40.0, 140.0, 150.0), "sjw_skim": (30.0, 40.0, 140.0, 150.0), "sjw_long": (30.0, 40.0, 140.0, 150.0), "sjw_m12": (30.0, 40.0, 140.0, 150.0), "sjw_m18": (30.0, 40.0, 140.0, 150.0), "sjw_m0": (30.0, 40.0, 140.0, 150.0), "sjw_m6": (30.0, 40.0, 140.0, 150.0)}   # the capsule's relief groove is wider (about 43–137°); the slab ends near 24° and 156°
RIB_W, RIB_INTERF = 1.2, 0.15


def crush_ribs(pp):
    z0 = -pp["depth"] - b.RUN
    z_top = z0 + stub_l(pp)
    over = CAP_OVER_KIT.get(pp["pill"], CAP_OVER)
    liner = b.RIB_DEPTH if pp.get("closed") else 0.0
    d = (CAP_T + over) * math.tan(math.radians(8.0))
    ribs = None
    for a in RIB_ANGLES_KIT.get(pp["pill"], RIB_ANGLES):
        t = math.radians(a + (12.0 if a == 90.0 else 0.0))   # beside the key, not on it
        r_bore = min(b.bore_r(t, z_top), b.bore_r(t, z_top - CAP_T - 0.5)) - liner
        def ring(z, r_out):
            r_in = r_out - 1.2
            ux, uy, tx, ty = math.cos(t), math.sin(t), -math.sin(t), math.cos(t)
            w = RIB_W / 2
            return cq.Wire.makePolygon([cq.Vector(r_in * ux + w * tx, r_in * uy + w * ty, z),
                                        cq.Vector(r_out * ux + w * tx, r_out * uy + w * ty, z),
                                        cq.Vector(r_out * ux - w * tx, r_out * uy - w * ty, z),
                                        cq.Vector(r_in * ux - w * tx, r_in * uy - w * ty, z)], close=True)
        rib = cq.Solid.makeLoft([ring(z_top - CAP_T, r_bore + RIB_INTERF - d), ring(z_top, r_bore + RIB_INTERF)], True)
        ribs = rib if ribs is None else ribs.fuse(rib)
    return m.to_module(cq.Workplane(obj=ribs))


def _mesh(shape, tol=0.03):
    import tempfile
    import trimesh
    f = tempfile.NamedTemporaryFile(suffix=".stl", delete=False).name
    cq.exporters.export(shape, f, tolerance=tol, angularTolerance=0.08)
    return trimesh.load(f)


def export_print(kit: str, out: Path):
    """Printable parts: the stub (the V2 hopper cut down; flange down as saved) and the
    canister (throat + cap slab + upright tube as one part, printed with the tube's open top
    on the bed). The throat is trimmed at the stub's top face, where the two are glued; the
    cap slab sits inside the stub's bore with CAP_CLEAR all round and locates the canister,
    as the V2 cover's lip did. A mesh union (manifold3d), since OpenCASCADE's fuse of the
    ruled throat and the slab is not a valid solid."""
    import json
    import numpy as np
    import manifold3d as m3
    import trimesh
    pp = b.pocket_params(kit)
    out.mkdir(parents=True, exist_ok=True)
    M = lambda t: m3.Manifold(m3.Mesh(np.asarray(t.vertices, np.float32), np.asarray(t.faces, np.uint32)))
    z_top = -pp["depth"] - b.RUN + stub_l(pp)
    o = np.array(m.pt_module((0.0, 0.0, 0.0)))
    nrm = np.array(m.pt_module((0.0, 0.0, 1.0))) - o           # local +z in the module frame
    off = float(np.dot(nrm, np.array(m.pt_module((0.0, 0.0, z_top)))))
    throat = M(_mesh(throat_and_canister(pp))).trim_by_plane(nrm.tolist(), off)
    base = throat + M(_mesh(cap_slab(pp))) + M(_mesh(crush_ribs(pp)))
    ears0 = M(_mesh(canister_ears(pp))) if SCREW_EARS else None
    for grow in (1.0, 1.001, 1.002, 1.004):
        can = base
        if ears0 is not None:
            ears = ears0
            if grow != 1.0:
                # The ears are cut by the same bore solid as the throat, so their cut faces lie on
                # the bore wall; the two tessellations can leave slivers (sjw_nh). Scaling each ear
                # 0.1-0.4 % about its own centre (~0.03-0.1 mm) breaks the coincidence.
                parts = []
                for e in ears0.decompose():
                    bb = e.bounding_box()
                    ce = [(bb[i] + bb[i + 3]) / 2 for i in range(3)]
                    parts.append(e.translate([-v for v in ce]).scale([grow] * 3).translate(ce))
                ears = parts[0]
                for e in parts[1:]:
                    ears = ears + e
            can = can + ears
        mm = can.to_mesh()
        t = trimesh.Trimesh(mm.vert_properties[:, :3], mm.tri_verts)
        t.merge_vertices()
        if not t.is_watertight:   # a rib edge touching the slab along a line: re-run through Manifold once
            mm = max(M(t).decompose(), key=lambda x: x.volume()).to_mesh()
            t = trimesh.Trimesh(mm.vert_properties[:, :3], mm.tri_verts)
            t.merge_vertices()
        if t.is_watertight:
            break
    assert t.is_watertight, "canister mesh not watertight"
    t.export(out / "canister.stl")
    cq.exporters.export(stub(pp), str(out / "stub.stl"), tolerance=0.03, angularTolerance=0.08)
    man = dict(variant="v2_v7_vertical", pill=kit, parts=[
        dict(name="stub", stl="stub.stl", print_rotation=[0, 0, 0], bed="flange down (as saved)"),
        dict(name="canister", stl="canister.stl", print_rotation=[180, 0, 0],
             bed="open top of the tube down"),
    ], clearances=[])
    (out / "manifest.json").write_text(json.dumps(man, indent=1))


if __name__ == "__main__":
    kit = sys.argv[1] if len(sys.argv) > 1 else "iron"
    (HERE / "concept").mkdir(exist_ok=True)
    export_print(kit, HERE / kit)
    export_sim(kit, HERE / kit)
    bodies = module_bodies(kit)
    for n, s in bodies:
        if n in ("stub", "throat", "cap"):
            cq.exporters.export(s, str(HERE / "concept" / f"{n}.stl"), tolerance=0.05)
    comp = cq.Compound.makeCompound([s.val() for _, s in bodies])
    bb = comp.BoundingBox()
    r = max(math.hypot(v.X, v.Y + m.MOD_R) for v in comp.Vertices())
    print(f"one module: x {bb.xmin:.0f}..{bb.xmax:.0f}, y {bb.ymin:.0f}..{bb.ymax:.0f}, z {bb.zmin:.0f}..{bb.zmax:.0f}; "
          f"furthest point {r:.0f} mm from the enclosure axis")
