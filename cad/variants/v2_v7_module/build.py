#!/usr/bin/env python3
"""V2 inclined pocket disc, packaged as a dispensing module for the V7 enclosure.

    python cad/variants/v2_v7_module/build.py            # iron and small kits + common parts
    python cad/variants/v2_v7_module/build.py iron

The pill-handling parts are the V2 parts unchanged (disc, hopper, cover, spacer, and the
front of the back plate), so the V2 simulation results carry over; only what is behind
the back plate is new:

- a short exit duct that ends over the V7 deck's central opening (pills fall into the
  V7 funnel and on to the weighing station);
- a geared drive: the disc's 1/4" shaft turns in two R4-ZZ bearings and carries a printed
  spur gear, driven 1:1 by a second gear on the gearmotor, which lies beside the bearing
  tube. Shafts, bearings and gears are the transmission;
- a stand (base plate and two cheeks) that bolts to the V7 deck exactly where a V7 module
  does: two M3 screws from under the deck into heat-set inserts in the base plate.

Frames. "Local" is the V2 disc frame (disc face z=0, exit +y, hopper +z). "Module" has its
origin on the deck top at the module centre, +y radially outward, +z up. Module 1 of the
V7 sits at enclosure (0, 72); the others are rotated by 60° steps.
"""
from __future__ import annotations

import importlib.util
import json
import math
import os
import sys
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
_spec = importlib.util.spec_from_file_location("v2_build", HERE.parent / "v2_inclined_disc" / "build.py")
b = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(b)

KITS = ["iron", "small"]          # the two kits that pass the V2 campaign

# ----------------------------------------------------------------- V7 interface
MOD_R = 72.0                      # module centre radius on the V7 deck (enclosure frame)
MOD_ANGLES = [90, 150, 210, 270, 330, 30]   # module 1..6 positions, degrees
INSERTS = [(-24.0, 0.0), (22.0, 0.0)]       # M3 heat-set inserts, module frame (from V7 deck holes)
INSERT_HOLE = 4.0                 # M3 × 6 OD5 heat-set insert, pressed in from below
DECK_OPEN_R = 48.0                # the deck's central opening reaches this radius between lobes
FUNNEL_TOP_Z = -36.0              # top of the V7 funnel below the deck

# ----------------------------------------------------------------- placement
Y0, Z0 = 6.0, 64.0                # disc centre in the module frame
RELIEF_CONE_R0 = {"sjw": 19.0, "sjw_skim": 19.0, "sjw_long": 19.0, "sjw_m12": 19.0, "sjw_m18": 19.0, "sjw_m0": 19.0, "sjw_m6": 19.0, "sjw_nc": 19.0, "sjw_nh": 19.0, "sjw_h45": 19.0, "sjw_h55": 19.0}     # start radius of the taper cone that closes the exit-relief
#   section (default 28). The capsule's relief section reaches in to r ≈ 19, so a cone from 28
#   left its sides as a flat ceiling (4.8 mm²) over a 0.2 mm wall; the thicker relief-section
#   duct wall is carried over the longer cone too.
BEAM_MODE = os.environ.get("V2_BEAM", "mount")   # "mount" (2 Dec): Adafruit 2167 pads on the duct's lower surface;
                                                 # "1": the old Ø3.2 LED holes; "0": no beam break
BEAM_BREAK = BEAM_MODE == "1"
# Adafruit 2167 IR break beam (3 mm LEDs), team drawing + Adafruit: body 20 × 10 × 8 mm, lens Ø8 (protrudes a
# little), mounting hole Ø2.4 with its centre 10 mm from the lens centre. Lens pocket allows 3.5 mm of lens.
BEAM_ABOVE_FLOOR = 2.2     # beam axis above the duct's lower surface (pills slide on it: tablets 4.2-5 thick)
BEAM_Z_IN = 24.0           # beam this far behind the plate's back face: past the duct's wide relief/cone section
                           # (narrow by 22 mm), so the 10 mm housing sits where the duct is only the pill's notch
SIDE_ORIENT = os.environ.get("V2_SIDE_ORIENT", "down")   # "down" | "z_plate" (tried: touches the neighbours)
SENS_FLIP = True           # housings point down (hole and leads toward the shaft): clear of the neighbouring
                           # modules' sensors, which the upward housings hit in the six-module ring
BEAM_VERTICAL_KIT = {"sjw_nh"}   # wide capsule duct: emitter under the floor, receiver over the ceiling,
                                 # beam up through the duct on its centre line (side pads hit the neighbours)
SENS_L, SENS_W = 20.0, 10.0        # housing: along local y (lens end toward the floor), along z
SENS_LENS_TO_HOLE = 10.0
SENS_CLR = 0.2             # recess clearance per side
SENS_RECESS = 8.0          # pocket depth = housing thickness (8): the back sits flush with the pad face
LENS_POCKET_R = 4.3        # Ø8.6 pocket for the Ø8 lens ring (1.02 proud in the GrabCAD model)
LENS_RING_DEPTH = 1.3
LED_POCKET_R = 1.8         # Ø3.6 pocket for the Ø3 LED, 2.15 beyond the ring
LENS_DEPTH = 3.3           # total pocket depth (ring 1.02 + LED 2.15 = 3.17 in the GrabCAD model)
DOWEL_D = float(os.environ.get("DOWEL_D", "2.3"))   # team's wood dowel through the housing's Ø2.4 hole (assumed)
DOWEL_SOCKET_D = DOWEL_D + 0.1
DOWEL_DEPTH = 2.5          # socket depth in the pad: locates the dowel; the cap clamps the housing (the socket
                           # sits beside the shaft gear's clearance, so it cannot be deeper)
BEAM_WALL = 1.2            # duct wall left in front of the lens; the beam looks through a Ø3.2 aperture
LAST_BEAM = None
CLAMP_OFF = 3.8            # M3 insert centre below the housing's lens end (1.6 mm of plastic to the pocket);
                           # a printed clip (beam_clip) under the screw head lies 3 mm over the housing's back
CLIP = dict(t=2.0, w=8.0, over=3.0, end=4.0)   # clip thickness, width (along y), overlap on the housing, beyond the screw
DUCT_WALL = {"sjw": 2.0, "sjw_skim": 2.0, "sjw_long": 2.0, "sjw_m12": 2.0, "sjw_m18": 2.0, "sjw_m0": 2.0, "sjw_m6": 2.0, "sjw_nc": 2.0, "sjw_nh": 2.0, "sjw_h45": 2.0, "sjw_h55": 2.0}           # duct wall per kit (default 1.6): the capsule's wide exit hole
                                  # left 1.19 mm walls at 1.6
RELIEF_DUCT = 12.0                # length of duct that keeps the exit-relief section
DUCT_LEN_KIT = {"sjw_nh": 47.0}   # capsule: longer duct so the beam-break pair under/over it sits behind the gear hub
DUCT_LEN = 38.0                   # exit duct behind the plate (V2 stand-alone: 96). Long
                                  # enough that a pill leaving it falls past the end of the
                                  # drive, not onto the gears or the motor

# ----------------------------------------------------------------- drive
TUBE = 18.0                       # bearing tube length from the plate's front face
GEAR_M, GEAR_Z, GEAR_W = 1.5, 14, 6.0   # module 1.5, 14 teeth each: 1:1, 21 mm pitch circle
GEAR_PA = 20.0                    # pressure angle
GEAR_BACKLASH = 0.10              # tooth thinning per gear at the pitch circle
CD = GEAR_M * GEAR_Z + 0.15       # centre distance (0.15 mm running allowance)
MOTOR_BORE_CLEAR = 0.35          # motor gear bore over the 3 mm D-shaft, on the diameter and across
                                  # the flat: the team's fit coupon fitted at +0.35 (0.10 did not go on)
GEAR_GAP = b.BRG_FL_T + b.BRG_INNER_PROUD   # tube end to the shaft gear: the gear sits on the rear bearing's proud inner race (no spacer)
                                  # clear of the rear bearing's flange, which sits on the tube end
HUB_L, HUB_R = 7.0, 9.0           # set-screw hub behind the shaft gear
MOTOR_GAP = 1.0                   # motor gear to the motor mount's front wall
MOUNT_WALL = 3.0                  # motor mount front wall (the gearbox face rests on it). 7 Dec: 1.5 -> 3.0 so two
                                  #   M1.6 screws can hold the gearbox face to it (heads sunk 1.6, 1.4 mm under the
                                  #   head). The motor sits 1.5 further back: its shaft now ends flush with the motor
                                  #   gear's front face (was 1.5 proud), so the gear still has its full 6 mm on the shaft
FACE_SCREW_X = 4.5                # Pololu drawing: 2 × M1.6 tapped holes in the gearbox face, ±4.5 from the shaft
                                  #   along the 12 mm side, level with the shaft
FACE_SCREW_CLEAR_R = 0.95         # Ø1.9 through the wall (M1.6 clearance, printed)
FACE_POCKET_R, FACE_POCKET_D = 1.8, 1.6   # head pocket on the gear side: one Ø3.6 slot over both screws and the
                                  #   boss hole, 1.6 deep (pan or cheese head up to Ø3.2 × 1.3 sits 0.3 below the face;
                                  #   the motor gear runs 1.0 in front of the face)
BOSS_HOLE_R = 2.4                 # Ø4.8 for the gearbox's Ø4 × 0.7 boss (was Ø6.4: smaller leaves 1.15 mm of wall
                                  #   between it and each screw hole)
MOUNT_L = 12.0                    # motor mount length along the motor
POST_XY = (17.0, None)            # motor-mount posts at local (±17, −CD)
POST_R = 4.0                      # 2 mm of wall round the Ø4 insert hole (was 3.5: 1.5 mm)
HOPPER_BOSS_R = 3.75              # bosses behind the plate for the hopper M3 × 6 inserts (1.75 mm wall;
HOPPER_BOSS_H = 3.5               # R4 would touch the R40 plate edge). 3 + 3.5 mm holds the 6 mm insert
LABEL_H, LABEL_DEPTH = 3.6, 0.6   # kit name debossed on the back plate and hopper flange
MOTOR_LEN = 36.0                  # Pololu drawing, 1000:1: gearbox 12.5 + motor 15 + encoder 8 (OL max 36)
SLEEVE_L = 24.0                   # motor channel length (grips gearbox and can)
SLEEVE_WALL = 2.0
EAR = 5.6                         # strap ear width: ends at x 14.0, clear of the post screws' heads (Ø5.5 at x ±17 start at 14.25;
                                  #   the 7 mm ear reached 15.4 and stopped them seating). Ø3.4 hole: M3 screw + nut, no pilot
STRAP_Z = -7.5                    # strap screw position along the mount (front wall z = 0): the nut pocket clears the post ears (z > −4)
STRAP_PILOT_R, STRAP_CLEAR_R = 1.25, 1.7   # M3 thread-forming into the ears, through the strap
                                  # (the team has no M2 screws; M3 is in the BOM kit)
PLATE_TRIM = 34.0                 # back plate and hopper flange trimmed to |x| ≤ this
TAB_X = (24.0, 29.0)              # stand tabs behind the plate, local |x|
TAB_Y = (-16.0, -3.0)             # on the low side, clear of the hopper bolt inserts
WEDGE_MARGIN = 1.5                # clearance to the 60° slice of deck each module owns
TAB_DEPTH = 10.0
CHEEK_T = 4.0
CHEEK_X = 29.2                    # inner face of each cheek, module |x|
BASE_T = 5.0
BOSS_H = 9.0


def frames(pp):
    zf = -pp["depth"] - b.RUN                     # plate front face (local z)
    zb = zf - b.BP_T
    L = dict(z_front=zf, zb=zb, tube_rear=zf - TUBE)
    L["gear_front"] = L["tube_rear"] - GEAR_GAP
    L["gear_rear"] = L["gear_front"] - GEAR_W
    L["hub_rear"] = L["gear_rear"] - HUB_L
    # the motor lies behind the gear plane, below the shaft, its output shaft toward the plate
    L["mount_front"] = L["gear_rear"] - MOTOR_GAP
    L["gearbox_face"] = L["mount_front"] - MOUNT_WALL
    L["motor_end"] = L["gearbox_face"] - MOTOR_LEN
    L["shaft_front"] = zf + b.RUN + 8.0                         # top of the disc boss
    L["shaft_rear"] = L["hub_rear"] + 1.0
    return L


def to_module(shape: cq.Workplane) -> cq.Workplane:
    """Local disc frame → module frame."""
    w = b._rot_world(shape)                                     # tilt by BETA about x
    return w.rotate((0, 0, 0), (0, 0, 1), 180).translate((0, Y0, Z0))


def pt_module(p):
    x, y, z = b._world(p)
    return (-x, -y + Y0, z + Z0)


def from_module(shape: cq.Workplane) -> cq.Workplane:
    """Module frame → local disc frame (inverse of to_module)."""
    return (shape.translate((0, -Y0, -Z0)).rotate((0, 0, 0), (0, 0, 1), 180)
            .rotate((0, 0, 0), (1, 0, 0), -b.BETA))


def wedge_module(margin: float = WEDGE_MARGIN) -> cq.Workplane:
    """The 60° slice of the deck that belongs to this module, shrunk by `margin` on each
    side, as a tall prism in the module frame. Everything a module has must fit inside it,
    or it would touch a neighbour."""
    t = math.tan(math.radians(30))
    apex = -MOD_R + margin / math.sin(math.radians(30))
    far = 400.0
    return (cq.Workplane("XY").workplane(offset=-100)
            .polyline([(0, apex), (far * t, apex + far), (-far * t, apex + far)]).close().extrude(400))


def wedge_half_width(y: float, margin: float = WEDGE_MARGIN) -> float:
    return (y + MOD_R) * math.tan(math.radians(30)) - margin / math.cos(math.radians(30))


# ----------------------------------------------------------------- gears
def _involute_gear(z: int, m: float, width: float, bore: cq.Workplane | None = None) -> cq.Workplane:
    """Involute spur gear in the XY plane, z ∈ [0, width]."""
    pa = math.radians(GEAR_PA)
    rp = m * z / 2
    rb = rp * math.cos(pa)
    ra = rp + m
    rf = rp - 1.25 * m
    inv = lambda a: math.tan(a) - a
    # half tooth angle at the pitch circle, thinned for backlash
    half = (math.pi / (2 * z)) - (GEAR_BACKLASH / 2) / rp
    pts = []
    n = 8
    for k in range(z):
        c = 2 * math.pi * k / z
        flank = []
        for i in range(n + 1):
            r = max(rb, rf) + (ra - max(rb, rf)) * i / n
            a = math.acos(min(1.0, rb / r))
            th = half + inv(pa) - inv(a)
            flank.append((r, th))
        left = [(r * math.cos(c - th), r * math.sin(c - th)) for r, th in flank]
        right = [(r * math.cos(c + th), r * math.sin(c + th)) for r, th in reversed(flank)]
        # root arc to the start of this tooth
        th0 = flank[0][1]
        root_a = c - th0 - (2 * math.pi / z - 2 * th0) / 2
        pts.append((rf * math.cos(root_a), rf * math.sin(root_a)))
        pts += [(rf * math.cos(c - th0), rf * math.sin(c - th0))] + left + right
        pts.append((rf * math.cos(c + th0), rf * math.sin(c + th0)))
    g = cq.Workplane("XY").polyline(pts).close().extrude(width)
    return g


def make_shaft_gear() -> cq.Workplane:
    """Gear on the 1/4" shaft, behind the rear bearing. Its hub carries an M3 set screw
    (captured nut) on the shaft's rear flat and holds the shaft axially (it replaces the
    V2 collar). Modelled with the gear face at z=0 and the hub toward −z."""
    g = _involute_gear(GEAR_Z, GEAR_M, GEAR_W).translate((0, 0, -GEAR_W))
    g = g.union(cq.Workplane("XY").workplane(offset=-GEAR_W - HUB_L).circle(HUB_R).extrude(HUB_L))
    g = g.cut(cq.Workplane("XY").workplane(offset=-GEAR_W - HUB_L - 1).circle(b.DRIVE_D / 2 + b.SHAFT_SNUG / 2)
              .extrude(GEAR_W + HUB_L + 2))
    zc, r = -GEAR_W - HUB_L / 2, 1.65
    g = g.cut(cq.Workplane("XY").workplane(offset=-GEAR_W - HUB_L - 1).center(5.9, 0).rect(2.7, 5.8)
              .extrude(HUB_L / 2 + 1 + 2.9))                               # nut slot from the hub end
    # set-screw hole along +x; printed gear face down, so its teardrop roof points to −z
    g = g.cut(cq.Workplane("YZ").center(0, zc).circle(r).extrude(HUB_R + 1))
    g = g.cut(cq.Workplane("YZ").polyline([(-r * 0.7071, zc - r * 0.7071), (0, zc - r * 1.5),
                                           (r * 0.7071, zc - r * 0.7071)]).close().extrude(HUB_R + 1))
    return g


def make_rear_spacer() -> cq.Workplane:
    """Ring between the rear bearing's inner race and the shaft gear."""
    return cq.Workplane("XY").circle(4.6).circle(b.DRIVE_D / 2 + b.SHAFT_SLIDE / 2).extrude(GEAR_GAP)


MOTOR_BORE_CHAMFER = 0.5     # 45° lead-in at both ends of the motor-gear bore

def make_motor_gear(clear: float = MOTOR_BORE_CLEAR) -> cq.Workplane:
    """Gear on the gearmotor's 3 mm D-shaft. The team's coupon took the shaft at +0.35, but two
    gears printed at +0.35 (100 % infill, fine layers, face down) were too tight: solid,
    fine-layer prints close holes more than the 15 % coupon, and the first layer's squash
    narrows the entry. Both ends get a 45° lead-in; `motor_gear_fit/` has a bore set."""
    g = _involute_gear(GEAR_Z, GEAR_M, GEAR_W).translate((0, 0, -GEAR_W))
    c = clear / 2
    r = b.SHAFT_D / 2 + c
    bore = cq.Workplane("XY").workplane(offset=-GEAR_W - 1).circle(r).extrude(GEAR_W + 2)
    flat = (cq.Workplane("XY").workplane(offset=-GEAR_W - 1)
            .center(b.SHAFT_FLAT - b.SHAFT_D / 2 + c + 2, 0).rect(4, 6).extrude(GEAR_W + 2))
    g = g.cut(bore.cut(flat))
    ch = MOTOR_BORE_CHAMFER
    for z0, up in ((-GEAR_W, True), (0.0, False)):
        cone = cq.Solid.makeCone(r + ch + 0.01, r - 0.01, ch + 0.02,
                                 cq.Vector(0, 0, z0 - 0.01 if up else z0 + 0.01),
                                 cq.Vector(0, 0, 1 if up else -1))
        g = g.cut(cq.Workplane(obj=cone))
    return g


# ----------------------------------------------------------------- back plate
def _box(x0, x1, y0, y1, z0, z1):
    return (cq.Workplane("XY").workplane(offset=z0).center((x0 + x1) / 2, (y0 + y1) / 2)
            .rect(x1 - x0, y1 - y0).extrude(z1 - z0))


def tab_hole_z() -> float:
    """Tab holes sit at the same place for every kit (the thickest disc's back plate sets
    it), so the shared cheeks fit all kits; a thinner kit's tabs are simply longer."""
    zb_ref = min(frames(b.pocket_params(k))["zb"] for k in KITS)
    return zb_ref - TAB_DEPTH / 2


def tab_holes_local(pp=None):
    zc = tab_hole_z()
    return [(sx * (TAB_X[0] + TAB_X[1]) / 2, y, zc) for sx in (-1, 1) for y in TAB_Y]


def duct_len(pp):
    return DUCT_LEN_KIT.get(pp["pill"], DUCT_LEN)


def _teardrop_y(y0, y1, x, z, r):
    """Hole along local y (horizontal when the plate prints front face down), with a 45° roof toward −z."""
    prof = cq.Workplane("XZ").workplane(offset=-y1).center(x, z).circle(r).extrude(y1 - y0)
    roof = (cq.Workplane("XZ").workplane(offset=-y1)
            .polyline([(x - r * 0.7071, z - r * 0.7071), (x, z - r * 1.6), (x + r * 0.7071, z - r * 0.7071), (x, z)])
            .close().extrude(y1 - y0))
    return prof.union(roof)


def _duct_span(hole, axis, y=None, z=0.0):
    """Interior of the duct at height z: axis "floor" -> lowest interior y on the centre line (x = 0);
    axis "half" -> interior half-width (max |x|) at local y."""
    if axis in ("floor", "ceil"):
        cut = hole.intersect(_box(-0.1, 0.1, -60, 60, z - 0.1, z + 0.1))
        bb = cut.val().BoundingBox()
        return bb.ymin if axis == "floor" else bb.ymax
    cut = hole.intersect(_box(-60, 60, y - 0.05, y + 0.05, z - 0.1, z + 0.1))
    try:
        bb = cut.val().BoundingBox()
        return max(abs(bb.xmin), abs(bb.xmax))
    except Exception:       # nothing at this height
        return 0.0


def beam_geometry(hole, zb, L=None):
    """Side mount (tablet kits). The Adafruit 2167 housings stand beside the duct, one each side, front face flat
    on a pad, the beam crossing the duct BEAM_ABOVE_FLOOR above its lower surface (the wall nearest the disc
    axis: with the disc tilted 50°, gravity across the duct points toward −y). Housings point DOWN, toward the
    shaft (lens 5 mm from the top end; the Ø2.4 through hole 10 mm below it and the leads at the bottom end):
    pointing up they hit the neighbouring modules' sensors. A wood dowel through the hole goes into a socket in
    the pad and a printed cap on it holds the housing. GrabCAD model: body 20 × 10 × 8, Ø8 ring 1.02 proud,
    Ø3 LED 2.15 beyond it."""
    zbm = zb - BEAM_Z_IN
    floor = _duct_span(hole, "floor", z=zbm)
    yb = floor + BEAM_ABOVE_FLOOR
    hw = max(_duct_span(hole, "half", y, zbm)
             for y in [yb - LENS_POCKET_R + 0.25 * k for k in range(int(8 * LENS_POCKET_R) + 1)])
    hw_led = max(_duct_span(hole, "half", y, zbm) for y in [yb - LED_POCKET_R + 0.3 * k for k in range(13)])
    # housing front face = pad face, as close to the duct as the lens allows (the closer, the further from the
    # neighbouring modules): the Ø8 ring pocket keeps 1.0 mm of wall to the duct; the LED looks into the duct
    # through its own Ø3.6 pocket, its tip 0.3 mm short of the duct wall
    xs = max(hw + 1.0 + LENS_RING_DEPTH, hw_led + LENS_DEPTH + 0.3)
    if SIDE_ORIENT == "z_plate":
        # housing along the duct, body toward the plate: lens 5 mm from the far end, hole 10 mm nearer the plate
        # at beam height (socket beside the duct), leads at the plate end. Clear of the gear and further from the
        # neighbouring modules than any housing reaching toward the shaft or past the duct end
        hw_s = max(_duct_span(hole, "half", y, zbm) for y in [yb - 2.6 + 0.4 * k for k in range(14)])
        xs = max(xs, hw_s + 1.2 + DOWEL_DEPTH)
        zd = zbm + SENS_LENS_TO_HOLE
        stand = dict(bodies=[(min(sx * xs, sx * (xs + 8)), max(sx * xs, sx * (xs + 8)), yb - SENS_W / 2, yb + SENS_W / 2,
                              zbm - SENS_L / 4, zbm + 3 * SENS_L / 4) for sx in (-1, 1)],
                     lenses=[("x", sx * xs, yb, zbm, -sx) for sx in (-1, 1)],
                     dowels=[("x", sx * xs, yb, zd, sx) for sx in (-1, 1)])
        return dict(mode="side", orient="z_plate", z=zbm, floor=floor, y=yb, xs=xs, hw_lens=hw, yd=yb, zd=zd,
                    y0=yb - SENS_W / 2, y1=yb + SENS_W / 2, stand=stand)
    y0, y1 = yb - 3 * SENS_L / 4, yb + SENS_L / 4
    if L is not None and zbm + SENS_W / 2 > L["gear_rear"] - 0.5:
        # the housings' lower corners reach the shaft gear's height: keep them 0.6 mm outside its tips
        rg = GEAR_M * (GEAR_Z + 2) / 2 + 0.6
        if y0 < rg:
            xs = max(xs, math.sqrt(rg * rg - y0 * y0))
    yd = yb - SENS_LENS_TO_HOLE                                     # dowel / through hole
    stand = dict(bodies=[(min(sx * xs, sx * (xs + 8)), max(sx * xs, sx * (xs + 8)), y0, y1,
                          zbm - SENS_W / 2, zbm + SENS_W / 2) for sx in (-1, 1)],
                 lenses=[("x", sx * xs, yb, zbm, -sx) for sx in (-1, 1)],
                 dowels=[("x", sx * xs, yd, zbm, sx) for sx in (-1, 1)])
    return dict(mode="side", orient="down", z=zbm, floor=floor, y=yb, xs=xs, hw_lens=hw, yd=yd, zd=zbm, y0=y0, y1=y1,
                stand=stand)


def _lens_pocket(axis, face, a, c, d):
    """Stepped pocket for the 2167 lens: Ø8.6 × 1.3 for the Ø8 ring, Ø3.6 × 2.4 for the Ø3 LED. `face` is the
    housing front face position along `axis`; d = direction from the face into the part (toward the duct)."""
    lo, hi = sorted((face, face + d * LENS_RING_DEPTH))
    lo2, hi2 = sorted((face, face + d * LENS_DEPTH))
    if axis == "x":
        return (b._teardrop_x(lo - 0.05, hi, a, c, LENS_POCKET_R)
                .union(b._teardrop_x(lo2 - 0.05, hi2 + 0.05, a, c, LED_POCKET_R)))
    return (_teardrop_y(lo - 0.05, hi, a, c, LENS_POCKET_R)
            .union(_teardrop_y(lo2 - 0.05, hi2 + 0.05, a, c, LED_POCKET_R)))


def beam_mount(plate, hole, zb, L=None):
    """Pads for the tablet kits' Adafruit 2167 pair, facing each other across the duct (see beam_geometry)."""
    g = beam_geometry(hole, zb, L)
    global LAST_BEAM
    LAST_BEAM = g
    xs, yb, zbm, yd, zd = g["xs"], g["y"], g["z"], g["yd"], g["zd"]
    if g["orient"] == "z_plate":
        z_lo = zbm - SENS_L / 4
        pad = _box(-xs, xs, yb - SENS_W / 2, yb + SENS_W / 2, z_lo, zb + 0.5)
    else:
        z_lo = zbm - SENS_W / 2
        # one block across the duct, from below the dowel sockets to above the lens pockets, from the housings'
        # far edge to the plate
        pad = _box(-xs, xs, yd - DOWEL_SOCKET_D / 2 - 1.6, yb + LENS_POCKET_R + 1.6, z_lo, zb + 0.5)
    if L is not None and g["orient"] != "z_plate":
        # behind the bearing tube: room for the shaft gear (r 12) and its hub (r 9), 0.6 mm clear; one straight
        # cut (a step to the hub's smaller radius would leave an overhanging ledge)
        gr = GEAR_M * (GEAR_Z + 2) / 2 + 0.6
        pad = pad.cut(cq.Workplane("XY").workplane(offset=z_lo - 1).circle(gr).extrude(L["tube_rear"] - (z_lo - 1)))
    plate = plate.union(pad).cut(hole)
    for sx in (-1, 1):
        plate = plate.cut(_lens_pocket("x", sx * xs, yb, zbm, -sx))
        xl = sx * (xs - LENS_DEPTH + 0.1)                         # the LED pocket runs on into the duct
        plate = plate.cut(b._teardrop_x(min(0.0, xl), max(0.0, xl), yb, zbm, LED_POCKET_R))
        plate = plate.cut(b._teardrop_x(min(sx * (xs - DOWEL_DEPTH), sx * (xs + 0.1)), max(sx * (xs - DOWEL_DEPTH), sx * (xs + 0.1)),
                                        yd, zd, DOWEL_SOCKET_D / 2))
    return plate


def make_dowel_cap() -> cq.Workplane:
    """Push-on cap for the wood dowel that holds a 2167 housing: Ø6 × 4, blind bore 3 deep at the dowel's nominal
    size (a printed Ø2-3 hole comes out 0.1-0.2 small, so this is a press fit). Printed closed end down."""
    cap = cq.Workplane("XY").circle(3.0).extrude(4.0).faces(">Z").edges().chamfer(0.6)
    return cap.cut(cq.Workplane("XY").circle(DOWEL_D / 2).extrude(3.0))


def beam_mount_vertical(plate, hole, zb, L, pp):
    """Capsule kit: the Adafruit 2167 pair above and below the duct, beam straight up through it on its centre
    line (x = 0). A capsule always lies across x = 0 (21.75 long in a ~26 mm duct), so it breaks the beam
    wherever it slides. Emitter under the floor (lens up), receiver over the ceiling (lens down); housings
    lie across the duct with the hole and leads at the +x end. The lower pad sits behind the shaft-gear hub,
    and both pads stand on 45° corbels, so the plate still prints front face down without supports."""
    global LAST_BEAM
    dl = duct_len(pp)
    de = zb - dl                                                   # duct end
    z_probe = de + 8.0
    floor = _duct_span(hole, "floor", z=z_probe)
    ceil = _duct_span(hole, "ceil", z=z_probe)
    y_face_lo = floor - BEAM_WALL - LENS_DEPTH                     # emitter face (lens up)
    y_bot = y_face_lo - SENS_RECESS                                # emitter back = pad face
    y_face_hi = ceil + BEAM_WALL + LENS_DEPTH
    y_top = y_face_hi + SENS_RECESS
    gear_r = GEAR_M * (GEAR_Z + 2) / 2
    r_o = (b.BRG_OD + b.BRG_FIT) / 2 + b.BRG_WALL
    # plate-side face of the lower pad: its 45° corbel (rising 1:1 toward the floor) must clear the hub,
    # the gear and the bearing tube, each by 0.6 mm
    z_p = min(L["hub_rear"] - 0.6 - max(0.0, HUB_R - y_bot),
              L["gear_rear"] - 0.6 - max(0.0, gear_r - y_bot),
              L["tube_rear"] - 0.6 - max(0.0, r_o - y_bot))
    zbm = z_p - 1.2 - SENS_W / 2 - SENS_CLR                        # beam / housing centre
    if zbm - SENS_W / 2 - SENS_CLR < de:
        raise ValueError(f"{pp['pill']}: duct too short for the beam break; needs >= "
                         f"{zb - (zbm - SENS_W / 2 - SENS_CLR) + 0.3:.1f} mm (DUCT_LEN_KIT)")
    x0, x1 = -SENS_L / 4, 3 * SENS_L / 4                          # lens at x = 0, 5 mm from the -x end
    xc = x0 - SENS_CLR - CLAMP_OFF                                 # clip insert beyond the lens end
    xa, xb = xc - 2.0 - 1.6, x1 + SENS_CLR + 1.6
    # receiver over the ceiling lies ALONG the duct (10 mm across, not 20), body toward the plate: it sits where
    # neighbouring modules converge (pointing past the duct end it met the next module's receiver). Lens 5 mm
    # from its far end; hole and leads toward the plate. The pocket is open at both ends (no ceiling when
    # printed; the lens in its round pocket locates the housing) and the clip, on the housing's back beside
    # the lead end, holds it.
    zr0, zr1 = zbm - SENS_L / 4, zbm + 3 * SENS_L / 4
    zrc = zr1 + SENS_CLR + CLAMP_OFF
    xr = SENS_W / 2 + SENS_CLR + 1.6
    z_up = zrc + 2.0 + 1.6                                         # plate-side face of the upper pad
    lo = _box(xa, xb, y_bot, floor, de, z_p)
    lo = lo.union(cq.Workplane("YZ").workplane(offset=xa)
                  .polyline([(y_bot, z_p - 0.01), (floor + 1.0, z_p + (floor + 1.0 - y_bot)), (floor + 1.0, z_p - 0.01)])
                  .close().extrude(xb - xa))
    hi = _box(-xr, xr, ceil, y_top, zr0 - SENS_CLR, z_up)
    hi = hi.union(cq.Workplane("YZ").workplane(offset=-xr)
                  .polyline([(y_top, z_up - 0.01), (ceil - 1.0, z_up + (y_top - ceil + 1.0)), (ceil - 1.0, z_up - 0.01)])
                  .close().extrude(2 * xr))
    plate = plate.union(lo).union(hi).cut(hole)
    zc0, zc1 = zbm - SENS_W / 2 - SENS_CLR - 30, zbm + SENS_W / 2 + SENS_CLR       # pockets open beyond the duct end
    plate = plate.cut(_box(x0 - SENS_CLR, x1 + 40, y_bot - 30, y_face_lo, zc0, zc1))  # emitter, from below
    plate = plate.cut(_box(-SENS_W / 2 - SENS_CLR, SENS_W / 2 + SENS_CLR, y_face_hi, y_top + 30,
                           zr0 - SENS_CLR - 30, zr1 + SENS_CLR))                       # receiver, open at the far end
    plate = plate.cut(_teardrop_y(y_face_lo - 0.1, floor - BEAM_WALL, 0.0, zbm, LENS_POCKET_R))
    plate = plate.cut(_teardrop_y(ceil + BEAM_WALL, y_face_hi + 0.1, 0.0, zbm, LENS_POCKET_R))
    plate = plate.cut(_teardrop_y(floor - BEAM_WALL - 0.1, ceil + BEAM_WALL + 0.1, 0.0, zbm, 1.6))
    plate = plate.cut(_teardrop_y(y_bot - 0.1, y_bot + 6.5, xc, zbm, 2.0))      # clip inserts
    plate = plate.cut(_teardrop_y(y_top - 6.5, y_top + 0.1, 0.0, zrc, 2.0))
    c = CLIP
    stand = dict(bodies=[(x0, x1, y_bot, y_face_lo, zbm - SENS_W / 2, zbm + SENS_W / 2),
                         (-SENS_W / 2, SENS_W / 2, y_face_hi, y_top, zr0, zr1)],
                 lenses=[("y", y_face_lo, 0.0, zbm, +1), ("y", y_face_hi, 0.0, zbm, -1)],
                 clips=[(xc - c["end"], x0 + c["over"], y_bot - c["t"], y_bot, zbm - c["w"] / 2, zbm + c["w"] / 2),
                        (-c["w"] / 2, c["w"] / 2, y_top, y_top + c["t"], zr1 - c["over"], zrc + c["end"])],
                 screws=[("y", y_bot - c["t"], xc, zbm, -1), ("y", y_top + c["t"], 0.0, zrc, +1)])
    LAST_BEAM = dict(mode="vertical", z=zbm, floor=floor, ceil=ceil, y=None, xf=None, duct_end=de,
                     y_bot=y_bot, y_top=y_top, stand=stand)
    return plate


def make_beam_clip() -> cq.Workplane:
    """Retainer for one Adafruit 2167 housing: a 2 mm strip, one M3 hole; lies 3 mm over the housing's
    back. Local frame of the clip: x = thickness (print flat), hole at the origin."""
    c = CLIP
    ln = c["end"] + (CLAMP_OFF + SENS_CLR) + c["over"]
    clip = (cq.Workplane("XY").center(ln / 2 - c["end"], 0).rect(ln, c["w"]).extrude(c["t"])
            .edges("|Z").fillet(1.0).faces(">Z").edges().chamfer(0.4))
    return clip.cut(cq.Workplane("XY").circle(1.7).extrude(c["t"] + 1).translate((0, 0, -0.5)))


def make_backplate(pp: dict) -> cq.Workplane:
    L = frames(pp)
    zf, zb = L["z_front"], L["zb"]
    pp_open = dict(pp, closed=False)
    trim = _box(-PLATE_TRIM, PLATE_TRIM, -b.FLANGE_R - 1, b.FLANGE_R + 1, zb - 200, zf + 1)
    plate = cq.Workplane("XY").workplane(offset=zb).circle(b.FLANGE_R).extrude(b.BP_T).intersect(trim)
    # exit hole and short duct (same section as V2)
    em = b.EXIT_MARGIN + b.undercut_at_back(pp_open)
    dl = duct_len(pp)
    hole = (b._extruded_notch(pp_open, zb - dl - 1, b.BP_T + dl + 2, grow=em, outer=b.R_WALL)
            .rotate((0, 0, 0), (0, 0, 1), b.EXIT_ANGLE)
            .union(b._relief_prism(pp_open, zb - RELIEF_DUCT, RELIEF_DUCT + b.BP_T + 1)))
    # 45° taper at the end of the relief section: a cone round the disc axis closes the
    # relief band outward-in, so the hole has no flat ceiling when the plate prints front
    # face down
    ze = zb - RELIEF_DUCT
    r_out = b.R_WALL + b.RELIEF + 1.0
    r_c0 = RELIEF_CONE_R0.get(pp["pill"], 28.0)
    h_c = 1.25 * (r_out - r_c0)                 # 51° from horizontal
    cone = (cq.Workplane("XY").workplane(offset=ze - h_c).circle(r_c0)
            .workplane(offset=h_c).circle(r_out).loft())
    hole = hole.union(b._relief_prism(pp_open, ze - h_c, h_c + 0.01).intersect(cone))
    dw = DUCT_WALL.get(pp["pill"], 1.6)
    duct = (b._extruded_notch(pp_open, zb - dl, dl, grow=em + dw, outer=b.R_WALL + dw)
            .rotate((0, 0, 0), (0, 0, 1), b.EXIT_ANGLE)
            .union(b._relief_prism(pp_open, zb - RELIEF_DUCT - (h_c if pp["pill"] in RELIEF_CONE_R0 else 0.0),
                                   RELIEF_DUCT + b.BP_T + (h_c if pp["pill"] in RELIEF_CONE_R0 else 0.0), grow=dw)))
    plate = plate.union(duct).cut(hole)
    if BEAM_BREAK:   # old: two Ø3.2 LED holes across the duct centre
        hw = (pp["length"] if pp["shape"] == "oblong" else pp["width"]) / 2 + b.EXIT_MARGIN + dw
        plate = plate.cut(b._teardrop_x(-hw - 2, hw + 2, pp["r_center"], zb - b.BEAM_Z, 1.6))
    elif BEAM_MODE == "mount":
        if pp["pill"] in BEAM_VERTICAL_KIT:
            plate = beam_mount_vertical(plate, hole, zb, L, pp)
        else:
            plate = beam_mount(plate, hole, zb, L)
    # bearing tube
    r_p = (b.BRG_OD + b.BRG_FIT) / 2
    r_o = r_p + b.BRG_WALL
    plate = plate.union(cq.Workplane("XY").workplane(offset=L["tube_rear"]).circle(r_o).extrude(TUBE - b.BP_T))
    # two posts for the motor mount, either side of the motor gear; heat-set inserts in
    # their ends (blind holes open at the top when printed front face down)
    for sx in (-1, 1):
        px, py = sx * POST_XY[0], -CD
        plate = plate.union(cq.Workplane("XY").workplane(offset=L["mount_front"]).center(px, py)
                            .circle(POST_R).extrude(zb - L["mount_front"]))
        # 9 mm deep: the 6 mm insert sits flush with the post end and the M3 × 10 through the
        # 4 mm mount ear ends 6 mm in, so the hole runs 3 mm past the screw tip
        plate = plate.cut(cq.Workplane("XY").workplane(offset=L["mount_front"] - 1).center(px, py)
                          .circle(2.0).extrude(10.0))
        plate = plate.cut(_insert_lead_in(px, py, L["mount_front"], +1))
    # stand tabs
    for sx in (-1, 1):
        for y in TAB_Y:
            x0, x1 = sorted((sx * TAB_X[0], sx * TAB_X[1]))
            plate = plate.union(_box(x0, x1, y - 5, y + 5, tab_hole_z() - TAB_DEPTH / 2, zb))
    for (x, y, z) in tab_holes_local(pp):
        plate = plate.cut(b._teardrop_x(x - 6, x + 6, y, z, 1.7))
    # bearing pockets, cone, shaft bore
    z_p = zf - b.BRG_RECESS - b.BRG_W
    plate = plate.cut(cq.Workplane("XY").workplane(offset=z_p).circle(r_p).extrude(b.BRG_RECESS + b.BRG_W + 1))
    # the front bearing goes in from the front: its flange seats on a FLAT, square shoulder at
    # z_seat (counterbore Ø BRG_FL_RECESS_D, then the Ø r_p bore). It was a 50° cone (to avoid a
    # ceiling when printed front face down), but the flange then sank 0.42 mm down the cone and
    # the disc touched the plate (team, 1 Dec). The flat ring prints as a 1.8 mm-wide ledge.
    r_fl = b.BRG_FL_RECESS_D / 2
    z_seat = zf - b.BRG_RECESS - b.BRG_FL_T
    plate = plate.cut(cq.Workplane("XY").workplane(offset=z_seat).circle(r_fl)
                      .extrude(b.BRG_RECESS + b.BRG_FL_T + 1))
    # Flanged BOM bearings locate on their flanges (front: the counterbore seat; rear: the tube's
    # end face), so the tube needs no shoulder between them: it is bored straight through at the
    # pocket diameter. (A shoulder with a 50° cone under it no longer fitted between the 1/4"-wide
    # bearings and left a knife edge.)
    plate = plate.cut(cq.Workplane("XY").workplane(offset=L["tube_rear"] - 1).circle(r_p)
                      .extrude(z_p - L["tube_rear"] + 1.01))
    plate = plate.cut(cq.Workplane("XY").workplane(offset=L["tube_rear"] - 1).circle(5.5).extrude(TUBE))
    plate = plate.cut(cq.Workplane("XY").workplane(offset=L["tube_rear"] - 1).circle(r_p).extrude(b.BRG_W + 1))
    # hopper bolt holes: heat-set inserts pressed in from the back, flush with the boss end.
    # The V2 plate is only 3 mm thick, shorter than the insert, so each hole gets a boss
    # (kept 0.5 mm inside the cheeks)
    bosses = (cq.Workplane("XY").workplane(offset=zb - HOPPER_BOSS_H)
              .polarArray(b.BOLT_R, 45, 360, 4).circle(HOPPER_BOSS_R).extrude(HOPPER_BOSS_H + 1.0))
    plate = plate.union(bosses.intersect(_box(-CHEEK_X + 0.5, CHEEK_X - 0.5, -60, 60, zb - 10, zb + 1)))
    holes = (cq.Workplane("XY").workplane(offset=zb - HOPPER_BOSS_H - 1)
             .polarArray(b.BOLT_R, 45, 360, 4).circle(2.0).extrude(HOPPER_BOSS_H + b.BP_T + 2))
    plate = plate.cut(holes)
    for k in range(4):
        a = math.radians(45 + 90 * k)
        plate = plate.cut(_insert_lead_in(b.BOLT_R * math.cos(a), b.BOLT_R * math.sin(a), zb - HOPPER_BOSS_H, +1))
    return plate.intersect(from_module(wedge_module()))


INSERT_LEAD_IN = 0.6   # 45° countersink at the mouth of each heat-set insert hole: the plastic the
                       # insert displaces collects there instead of standing proud (the team had to
                       # file the surface flush after pressing)


def _insert_lead_in(x, y, z_face, into):
    """Cone at a Ø4 insert hole's mouth on the face at z_face; `into` = +1 if the hole runs
    toward +z from that face."""
    r0, c = 2.0, INSERT_LEAD_IN
    if into > 0:
        return cq.Workplane(obj=cq.Solid.makeCone(r0 + c + 0.01, r0 - 0.01, c + 0.02, cq.Vector(x, y, z_face - 0.01)))
    return cq.Workplane(obj=cq.Solid.makeCone(r0 + c + 0.01, r0 - 0.01, c + 0.02, cq.Vector(x, y, z_face + 0.01), cq.Vector(0, 0, -1)))


def _label(text: str, plane: cq.Plane) -> cq.Workplane:
    return cq.Workplane(plane).text(text, LABEL_H, -LABEL_DEPTH, combine=False, halign="center", valign="center")


def label_backplate(plate: cq.Workplane, pp: dict, kit: str) -> cq.Workplane:
    """Kit name debossed in the plate's rear face (up when printed), below the gears."""
    zb = frames(pp)["zb"]
    pl = cq.Plane(origin=(0, -34.0, zb), xDir=(-1, 0, 0), normal=(0, 0, -1))
    return plate.cut(_label(kit.upper(), pl))


def label_hopper(hop: cq.Workplane, pp: dict, kit: str) -> cq.Workplane:
    """Kit name debossed in the top of the hopper flange, on the low side."""
    z0 = -pp["depth"] - b.RUN
    pl = cq.Plane(origin=(0, -36.0, z0 + 3.0), xDir=(1, 0, 0), normal=(0, 0, 1))
    return hop.cut(_label(kit.upper(), pl))


def make_hopper(pp: dict) -> cq.Workplane:
    """V2 hopper with its flange trimmed to the module width."""
    h = b.make_hopper(pp)
    return h.intersect(_box(-PLATE_TRIM, PLATE_TRIM, -200, 200, -200, 200)).intersect(from_module(wedge_module()))


def make_motor_mount() -> cq.Workplane:
    """Holds the gearmotor behind the gear plane. Modelled in the local frame with its
    front wall at z=0 and the body toward −z; printed front wall down. The gearbox face
    rests on the front wall and is screwed to it (2 × M1.6 × 3 from the gear side, heads in a
    slot pocket); the U-channel is open toward −y for the strap; two ears screw to the posts
    on the back plate (M3 × 10 into heat-set inserts)."""
    gw, gh = b.GEARBOX
    xh, yh = gw / 2 + b.RUN, gh / 2 + b.RUN
    x_o, y_top = xh + SLEEVE_WALL, yh + SLEEVE_WALL
    blk = _box(-x_o, x_o, -yh, y_top, -MOUNT_L, 0)
    blk = blk.cut(_box(-xh, xh, -yh - 1, yh, -MOUNT_L - 1, -MOUNT_WALL))
    blk = blk.cut(cq.Workplane("XY").workplane(offset=-MOUNT_WALL - 1).circle(BOSS_HOLE_R).extrude(MOUNT_WALL + 2))
    # 7 Dec: 2 × M1.6 from the gear side into the gearbox face's tapped holes (Pololu drawing), so the
    # motor cannot slide back out of the channel. Heads sit in one slot pocket, below the face.
    blk = blk.cut(cq.Workplane("XY").workplane(offset=-MOUNT_WALL - 1)
                  .pushPoints([(-FACE_SCREW_X, 0), (FACE_SCREW_X, 0)]).circle(FACE_SCREW_CLEAR_R).extrude(MOUNT_WALL + 2))
    blk = blk.cut(cq.Workplane("XY").workplane(offset=-FACE_POCKET_D)
                  .slot2D(2 * (FACE_SCREW_X + FACE_POCKET_R), 2 * FACE_POCKET_R).extrude(FACE_POCKET_D + 1))
    # mounting ears to the posts
    for sx in (-1, 1):
        blk = blk.union(_box(sx * x_o if sx > 0 else -POST_XY[0] - 4, POST_XY[0] + 4 if sx > 0 else -x_o,
                             -4, 4, -4, 0))
        blk = blk.cut(cq.Workplane("XY").workplane(offset=-5).center(sx * POST_XY[0], 0).circle(1.7).extrude(6))
    # strap ears on the open side, M3 pilot holes along y (teardrop roof toward −z, which
    # is up when printed front wall down)
    ear_x = xh + SLEEVE_WALL + EAR / 2
    for sx in (-1, 1):
        blk = blk.union(_box(sx * ear_x - EAR / 2, sx * ear_x + EAR / 2, -yh, -yh + 6, -MOUNT_L, 0))
        xc, zc, r = sx * ear_x, STRAP_Z, STRAP_CLEAR_R
        blk = blk.cut(cq.Workplane("XZ").workplane(offset=yh + 1).center(xc, zc).circle(r).extrude(-8))
        blk = blk.cut(cq.Workplane("XZ").workplane(offset=yh + 1)
                      .polyline([(xc - r * 0.7071, zc - r * 0.7071), (xc, zc - r * 1.5),
                                 (xc + r * 0.7071, zc - r * 0.7071)]).close().extrude(-8))
    # soften: 0.5 fillets on the outer vertical corners (the motor channel's corners stay sharp
    # for the square gearbox). No bed chamfer: a 45° chamfer on the bed edge is itself an
    # overhang at the limit; the slicer's elephant-foot compensation handles the first layer
    return soften(blk, keep=lambda e: all(abs(v.X) <= xh + 0.1 for v in e.Vertices()), vert_r=0.5)


def soften(part: cq.Workplane, keep=None, bed_z=None, bed_c=0.4, vert_r=0.0) -> cq.Workplane:
    """Edge treatment for printed parts: a bed_c chamfer on the outer edges lying in the plane
    z = bed_z (the face on the print bed: no elephant-foot lip), and a vert_r fillet on edges
    parallel to z (outer corners). `keep(edge)` returns True for edges to leave sharp (pill
    path). Each edge set falls back to leaving the edges as they are if OpenCASCADE refuses."""
    solid = part.val()
    def pick(test):
        out = []
        for e in solid.Edges():
            if keep is not None and keep(e):
                continue
            if test(e):
                out.append(e)
        return out
    if bed_z is not None and bed_c > 0:
        es = pick(lambda e: all(abs(v.Z - bed_z) < 1e-3 for v in e.Vertices()) and e.geomType() == "LINE")
        try:
            if es:
                solid = solid.chamfer(bed_c, None, es)
        except Exception:
            pass
    if vert_r > 0:
        es = pick(lambda e: e.geomType() == "LINE" and abs(abs(e.tangentAt(0).z) - 1) < 1e-6)
        try:
            if es:
                solid = solid.fillet(vert_r, es)
        except Exception:
            pass
    return cq.Workplane(obj=solid)


NUT_AF, NUT_T = 5.5 + 0.3, 2.4 + 0.3   # M3 hex nut pocket (across flats, depth) with print clearance


def nut_pocket(axis: str, c: tuple, start: float, depth: float) -> cq.Workplane:
    """Hex pocket for an M3 nut, axis along 'x' or 'y', starting at that coordinate and running
    `depth` toward +axis (negative depth: toward −axis). A vertex points along local −z, which
    is up as these parts print, so the pocket has a 60° roof instead of a flat ceiling."""
    r = NUT_AF / math.sqrt(3)                               # centre to vertex
    pts = [(r * math.sin(math.radians(60 * k)), -r * math.cos(math.radians(60 * k))) for k in range(6)]
    if axis == "x":                                         # YZ plane: local (y, z)
        wp = cq.Workplane("YZ").workplane(offset=min(start, start + depth))
        pts = [(c[0] + u, c[1] + v) for u, v in pts]
    else:                                                   # XZ plane: (x, z), normal −y in cadquery
        wp = cq.Workplane("XZ").workplane(offset=-max(start, start + depth))
        pts = [(c[0] + u, c[1] + v) for u, v in pts]
    return wp.polyline(pts).close().extrude(abs(depth))


STRAP_SQUEEZE = 0.6               # clamp interference: the rib stops the strap this far off the ears


def make_strap() -> cq.Workplane:
    """Plate over the open side of the motor mount, modelled with the motor-side face at
    z=0. A rib on that face reaches RUN + STRAP_SQUEEZE below it, so it presses on the
    motor before the plate reaches the ears: tightening the two M3 screws clamps the motor
    against the channel floor and the friction holds it along its axis (the spur gears put
    no axial load on it; its own weight along the axis is about 0.1 N)."""
    gw, gh = b.GEARBOX
    xe = gw / 2 + b.RUN + SLEEVE_WALL + EAR / 2
    plate = (cq.Workplane("XY").rect(2 * xe + 6, 6).extrude(3.0)
             .cut(cq.Workplane("XY").workplane(offset=-1).pushPoints([(-xe, 0), (xe, 0)]).circle(STRAP_CLEAR_R).extrude(5)))
    rib = cq.Workplane("XY").rect(gw - 2.0, 6).extrude(-(b.RUN + STRAP_SQUEEZE))
    return soften(plate.union(rib), vert_r=1.0)


# ----------------------------------------------------------------- stand
def _cheek_x():
    return CHEEK_X


def make_cheek(pp_ref: dict) -> cq.Workplane:
    """Right cheek (module +x side), printed flat. Bolts to two back-plate tabs and
    stands in a slot in the base plate. Its foot stays inside the module's deck slice."""
    pts = [pt_module(h) for h in tab_holes_local(pp_ref) if h[0] < 0]     # local −x → module +x
    ys, zs = [p[1] for p in pts], [p[2] for p in pts]
    x0 = _cheek_x()
    y_min_foot = max(min(ys) - 8, (x0 + CHEEK_T + 1.0) / math.tan(math.radians(30)) - MOD_R + 2.0)
    lo = min(pts, key=lambda p: p[1])
    hi = max(pts, key=lambda p: p[1])
    outline = [(y_min_foot, BASE_T - 3.0), (max(ys) + 9, BASE_T - 3.0), (hi[1] + 7, hi[2] + 6),
               (lo[1] - 6, lo[2] + 7), (lo[1] - 7, lo[2] - 3)]
    cheek = cq.Workplane("YZ").workplane(offset=x0).polyline(outline).close().extrude(CHEEK_T)
    for (y, z) in [(p[1], p[2]) for p in pts]:
        cheek = cheek.cut(cq.Workplane("YZ").workplane(offset=x0 - 1).center(y, z).circle(1.7).extrude(CHEEK_T + 2))
    # stay behind the back plate (0.5 mm) and inside this module's deck slice
    zb = frames(pp_ref)["zb"]
    behind = to_module(_box(-200, 200, -200, 200, -300, zb - 0.5))
    return cheek.intersect(behind).intersect(wedge_module())


def cheek_y_span(pp_ref):
    bb = make_cheek(pp_ref).val().BoundingBox()
    return bb.ymin, bb.ymax


def make_base(pp_ref: dict) -> cq.Workplane:
    """Base plate on the V7 deck. Two heat-set inserts where a V7 module's are, slots for
    the cheeks, and a hole over the deck's motor lobe for the wires."""
    cy0, cy1 = cheek_y_span(pp_ref)
    y0 = DECK_OPEN_R - MOD_R + 1.0                  # stay on the deck: y ≥ −23
    y1 = max(cy1 + 4, 30.0)
    xo = _cheek_x() + CHEEK_T + 3.0
    base = _box(-xo, xo, y0, y1, 0, BASE_T).intersect(wedge_module())
    base = base.edges("|Z").fillet(2.0)
    for (x, y) in INSERTS:
        base = base.union(cq.Workplane("XY").center(x, y).circle(5.0).extrude(BOSS_H))
        base = base.cut(cq.Workplane("XY").workplane(offset=-1).center(x, y).circle(INSERT_HOLE / 2)
                        .extrude(BOSS_H + 2))
    for sx in (-1, 1):
        xc = sx * (_cheek_x() + CHEEK_T / 2)
        base = base.cut(_box(xc - CHEEK_T / 2 - 0.2, xc + CHEEK_T / 2 + 0.2, cy0 - 0.2, cy1 + 0.2,
                             BASE_T - 3.0, BASE_T + 1))
    base = base.cut(cq.Workplane("XY").workplane(offset=-1).center(0, -6).slot2D(18, 10, 90).extrude(BASE_T + 2))
    return base


# ----------------------------------------------------------------- export
def module_parts(kit: str) -> list[tuple[str, cq.Workplane, list, float]]:
    """(name, solid in the module frame, print rotation, overhang allowance)."""
    pp = b.pocket_params(kit)
    return [
        ("disc", to_module(b.make_disc(pp)), None, 4.0),
        ("backplate", to_module(make_backplate(pp)), None, 4.0),
        ("hopper", to_module(make_hopper(pp)), None, 4.0),
    ]


def print_rot_local(front_down: bool):
    """Euler (deg) that lays a part saved in the module frame on its local face."""
    # module = Rz(180)·Rx(β)·local; lay local −z (front face) or +z down
    return None


def _export(shape, out: Path, name: str):
    cq.exporters.export(shape, str(out / f"{name}.step"))
    cq.exporters.export(shape, str(out / f"{name}.stl"), tolerance=0.02, angularTolerance=0.08)


def build(kit: str) -> dict:
    pp = b.pocket_params(kit)
    out = HERE / kit
    out.mkdir(parents=True, exist_ok=True)
    # parts are saved in their local (print) orientation, like V2's print rotation applied:
    # disc back face down, back plate front face down, hopper flange down
    parts = {
        "disc": (b.make_disc(pp), "back face down (as saved)"),
        "backplate": (label_backplate(make_backplate(pp), pp, kit).rotate((0, 0, 0), (1, 0, 0), 180),
                      "front face down (as saved)"),
        "hopper": (label_hopper(make_hopper(pp), pp, kit), "flange down (as saved)"),
    }
    man = dict(variant="v2_v7_module", pill=kit, params=dict(pp, y0=Y0, z0=Z0, duct_len=duct_len(pp),
                                                             tube=TUBE, gear_cd=CD), parts=[],
               clearances=[])
    for name, (shape, how) in parts.items():
        _export(shape, out, name)
        man["parts"].append(dict(name=name, stl=f"{name}.stl", step=f"{name}.step",
                                 print_rotation=[0, 0, 0], bed=how))
    # the same back plate and hopper in the V2 world frame, for the simulator
    for name, shape in (("backplate", make_backplate(pp)), ("hopper", make_hopper(pp))):
        cq.exporters.export(b._rot_world(shape), str(out / f"sim_{name}.stl"), tolerance=0.02,
                            angularTolerance=0.08)
    (out / "manifest.json").write_text(json.dumps(man, indent=2))
    return man


def build_common():
    ref = max((b.pocket_params(p) for p in KITS), key=lambda q: q["depth"])
    out = HERE / "common"
    out.mkdir(parents=True, exist_ok=True)
    cheek = make_cheek(ref)
    bb = cheek.val().BoundingBox()
    parts = [
        ("cover", b.make_cover(), [180, 0, 0], "outer face down"),
        *([("spacer", b.make_spacer(), [0, 0, 0], "flat")] if b.spacer_needed() > 0.05 else []),
        ("shaft_gear", make_shaft_gear(), [180, 0, 0], "gear face down, hub up", 12.0),
        ("motor_gear", make_motor_gear(), [0, 0, 0], "flat"),
        ("strap", make_strap(), [180, 0, 0], "rib up"),
        ("motor_mount", make_motor_mount(), [180, 0, 0], "front wall down"),
        ("cheek_right", cheek, [0, -90, 0], "flat"),
        ("cheek_left", cheek.mirror("YZ"), [0, 90, 0], "flat"),
        ("base", make_base(ref), [0, 0, 0], "bottom face down"),
    ]
    man = dict(variant="v2_v7_module", pill="common", parts=[], clearances=[])
    for name, shape, rot, how, *ov in parts:
        _export(shape, out, name)
        man["parts"].append(dict(name=name, stl=f"{name}.stl", step=f"{name}.step",
                                 print_rotation=rot, bed=how, max_overhang_mm2=(ov or [4.0])[0]))
    (out / "manifest.json").write_text(json.dumps(man, indent=2))


if __name__ == "__main__":
    kits = sys.argv[1:] or KITS
    for k in kits:
        build(k)
        print("built", k)
    if not sys.argv[1:]:
        build_common()
        print("built common")
