#!/usr/bin/env python3
"""Replacement pill chute for the V7 enclosure: from the six modules to the weighing station.

    python cad/variants/v2_v7_module/chute.py

Why: `python -m sim.v7_drop` dropped pills from the V2 modules into the V7 funnel
(cad/onshape/V7_Pill_Dispenser_Heat_Inserts.step, part "Funnel"). 17 of 200 iron and 21 of
200 small tablets stopped on its floor, all with part friction 0.35 or more. The funnel floor
falls about 23° (tan 0.42), so a pill whose friction is above ~0.4 stops on it, and the
simulation (like the campaign) draws friction from 0.2 to 0.6.

This chute:
  * a flat floor at FLOOR_DEG (37°, tan 0.75 > 0.6), from just under the deck at the back
    (s = L) to a lip over the weighing plate (y = LIP_Y), narrowing from W_BACK to W_LIP
    (the six duct ends land within 31 mm of the axis);
  * side walls perpendicular to the floor, trimmed below the deck and clear of the front
    panel bay; the front end is open, so pills slide off the lip onto the plate;
  * three brackets that bolt onto the enclosure's existing funnel posts (same M3 screws
    from above as the V7 funnel), each joined to a rib on the trough by a countersunk
    M3 screw that sits flush inside the trough.
Print: trough floor down (every wall is then vertical, no supports); brackets flat.

Frame: the V7 enclosure frame (mm): deck top z = 0, +y to the back, front panel at −y.
"""
from __future__ import annotations

import json
import math
from pathlib import Path

import cadquery as cq

HERE = Path(__file__).resolve().parent
import os
CATCH = os.environ.get("CHUTE_CATCH", "0") == "1"     # catch box at the lip: tried, off (see catch_box)
BEAM = os.environ.get("CHUTE_BEAM", "0") == "1"       # v5 (explored 2 Dec, not adopted): one Adafruit 2167 pair across the chute near the lip
OUT = HERE / os.environ.get("CHUTE_OUT", "chute_catchbox" if CATCH else ("chute_v5_beam" if BEAM else "chute_v4"))   # v4 (2 Dec): cup front raised, cup deeper, chute trimmed at the lip

FLOOR_DEG = 37.0
FRONT_TRIM = os.environ.get("CHUTE_FRONT_TRIM", "1") == "1"
LIP_Y, LIP_Z = -116.0, -119.0      # floor top at the lip (station plate below at about z −131)
DECK_UNDERSIDE = -5.0
TOP_Z = -6.5                       # trim every part 1.5 mm below the deck
W_BACK, W_LIP = 78.0, 26.0         # inside width at the back and at the lip
T = 2.4                            # wall and floor
H = 70.0                           # wall height (perpendicular to the floor) before trimming
# keep out (y below, z above): the front panel bay and its controls, and enclosure ribs
# under the deck near the front (found by the clash check against the V7 STEP)
KEEPOUT = [(-112.0, -102.0), (-100.0, -98.0), (-80.0, -40.0)]
# 5 Dec: a front-panel part (|x| < 3, y <= -96.9, z >= -79.6) sits over the 12.5 mm hood's ramp
KEEPOUT_BOX = (-5.0, 5.0, -200.0, -95.8, -80.6, 0.0)

# enclosure funnel posts (from the V7 STEP: insert tops), screws M3 from above
# kind "arm": a plate in the plane y = post y that reaches in to the end face of a rib.
# kind "face": a plate flat against the outer face of a shallow rib (the front post is
# almost under the trough wall), joined at y = joint_y.
# h: joint height above the floor (the side joints sit low: at y = 16 the floor is only
# 13 mm under the deck).
POSTS = [dict(name="bracket_right", kind="arm", x=72.0, y=16.0, z=-59.0, side=1, h=4.0, rib_out=8.0),
         dict(name="bracket_left", kind="arm", x=-72.0, y=16.0, z=-59.0, side=-1, h=4.0, rib_out=8.0),
         dict(name="bracket_front", kind="face", x=34.0, y=-74.0, z=-101.0, side=1, h=10.0, rib_out=3.6,
              joint_y=-64.0)]
FOOT = 8.0          # bracket foot height above the post top
BR_T = 10.0         # bracket plate thickness (y)
RIB_W = 14.0        # rib width along the slope
M3_CLEAR, INSERT_HOLE, CSK_D = 3.4, 4.2, 6.6

th = math.radians(FLOOR_DEG)
S, C = math.sin(th), math.cos(th)
E_B = cq.Vector(0, C, S)           # up the slope (toward the back)
N = cq.Vector(0, -S, C)            # floor normal, into the trough
O = cq.Vector(0, LIP_Y, LIP_Z)     # floor top surface, at the lip centre
L = (TOP_Z - LIP_Z) / S + 4.0      # floor length (runs past the deck trim; trimmed below)


def plane_at(s=0.0):
    """Chute-frame workplane: origin on the floor top at slope distance s, x across,
    y' up the slope, normal into the trough."""
    return cq.Plane(origin=O + E_B * s, xDir=cq.Vector(1, 0, 0), normal=N)


def width(s):
    return W_LIP + (W_BACK - W_LIP) * min(max(s / L, 0.0), 1.0)


def _keepout():
    big = 1000
    above_deck = cq.Workplane("XY").workplane(offset=TOP_Z).rect(big, big).extrude(200)
    x0, x1, y0, y1, z0, z1 = KEEPOUT_BOX
    above_deck = above_deck.union(cq.Workplane("XY").workplane(offset=z0).center((x0 + x1) / 2, (y0 + y1) / 2)
                                  .rect(x1 - x0, y1 - y0).extrude(z1 - z0))
    for y_max, z_min in KEEPOUT:
        above_deck = above_deck.union(cq.Workplane("XY").workplane(offset=z_min).center(0, y_max - 100)
                                      .rect(big, 200).extrude(300))
    return above_deck


def wall_x(s):
    """Outer face of the +x wall at slope distance s."""
    return width(s) / 2 + T


def slope_of_y(y_target, h):
    """Slope distance s of the point at height h (along N) above the floor that has y."""
    # y = LIP_Y + s*C - h*S
    return (y_target - LIP_Y + h * S) / C


def trough():
    pl = plane_at(0)
    inner = [(-W_LIP / 2, 0), (W_LIP / 2, 0), (W_BACK / 2, L), (-W_BACK / 2, L)]
    outer = [(-W_LIP / 2 - T, 0), (W_LIP / 2 + T, 0), (W_BACK / 2 + T, L + T), (-W_BACK / 2 - T, L + T)]
    body = cq.Workplane(pl).workplane(offset=-T).polyline(outer).close().extrude(H + T)
    cav = cq.Workplane(pl).polyline(inner).close().extrude(H + 1)
    # open front: extend the cavity past the lip
    cav = cav.union(cq.Workplane(pl).center(0, -10).rect(W_LIP + 0.01, 20).extrude(H + 1))
    body = body.cut(cav)
    body = body.cut(cq.Workplane(pl).workplane(offset=-T - 1).center(0, -50).rect(400, 100).extrude(H + 10))
    return body.union(catch_box()) if CATCH else body


# Catch box at the lip (sim.v7_drop --chute, seed 5074: an iron tablet left the 37° floor at
# ~1 m/s, slid across the plate and bounced over the tray's front lip). Pills leaving the lip
# hit BAFFLE_Y's wall and drop onto the plate between two cheeks. Its open bottom is cut at
# CATCH_TILT (bottom face leans forward, so it prints without support floor-down) and stays
# 4 mm or more above the plate: nothing touches the weighed tray.
BAFFLE_Y = -127.0
CATCH_BOTTOM = (-127.0, -124.0)    # (y, z) a point on the bottom cut
CATCH_TILT = 15.0


def catch_box():
    xo = W_LIP / 2 + T
    box = (cq.Workplane("XY").box(2 * xo, LIP_Y - BAFFLE_Y + T, 40, centered=(True, False, False))
           .translate((0, BAFFLE_Y - T, -135)))
    inner = (cq.Workplane("XY").box(W_LIP, LIP_Y - BAFFLE_Y + 5, 60, centered=(True, False, False))
             .translate((0, BAFFLE_Y, -150)))
    box = box.cut(inner)
    a = math.radians(CATCH_TILT)
    cut_pl = cq.Plane(origin=(0, CATCH_BOTTOM[0], CATCH_BOTTOM[1]), xDir=(1, 0, 0),
                      normal=(0, math.sin(a), math.cos(a)))
    below = cq.Workplane(cut_pl).rect(200, 200).extrude(-60)
    # and nothing below the floor's underside plane (the print bed)
    under_floor = cq.Workplane(plane_at(0)).workplane(offset=-T).rect(400, 600).extrude(-80)
    return box.cut(below).cut(under_floor)


def _teardrop(origin, axis, roof, r, length):
    """Hole along `axis` from `origin`, with a 45° roof pointing `roof` (print up)."""
    axis, roof = axis.normalized(), roof.normalized()
    if axis.cross(roof).Length < 1e-6:        # hole points straight up when printed: no roof
        return cq.Workplane(cq.Plane(origin=origin, xDir=_any_perp(axis), normal=axis)).circle(r).extrude(length)
    side = axis.cross(roof).normalized()
    roof = side.cross(axis).normalized()     # roof ⟂ axis
    pl = cq.Plane(origin=origin, xDir=side, normal=axis)
    cyl = cq.Workplane(pl).circle(r).extrude(length)
    # roof from 42° up the circle to an apex, edges 50° from the bed (clear of the 45° rule)
    a = math.radians(42)
    bx, by = r * math.cos(a), r * math.sin(a)
    apex = by + bx * math.tan(math.radians(50))
    sg = _dot(roof, pl.yDir)
    tri = cq.Workplane(cq.Plane(origin=origin, xDir=side, normal=axis)).polyline(
        [(-bx, by * sg), (bx, by * sg), (0, apex * sg)]).close().extrude(length)
    return cyl.union(tri)


# ------------------------------------------------------------------ beam break at the lip (v5)
# One Adafruit 2167 pair counts every pill from all six modules: the beam crosses the 26-29 mm
# wide chute BEAM_S up the slope from the lip, BEAM_H above the floor, where every pill slides
# (or skips) down the 37° floor. Placement from sim.v7_drop trajectories scored with the
# prototype firmware's rules (Beam.h: blocked 1-350 ms, then clear >= 5 ms).
# Each housing (GrabCAD: 20 × 10 × 8, Ø8 lens ring 1.02 proud, Ø3 LED 2.15 beyond, Ø2.4 hole
# 10 mm from the lens) lies flat against a pad on the outside of a side wall, lens toward the
# chute, its long side up the slope (hole end up the slope, leads out toward the back). A wood
# dowel through its hole into a blind socket in the pad, and a push-on cap, hold it; the lens
# ring in its pocket stops it turning (same as the back-plate mount).
BEAM_S = float(os.environ.get("BEAM_S", "24.0"))   # 1 mm clear of the enclosure's front lobe, front bracket, cup
BEAM_H = float(os.environ.get("BEAM_H", "3.0"))    # below the thinnest pill (Sambucol 4.2) sliding flat
# Hood: pills reach the beam skipping (iron: 2/3 off the floor at s 24, 1 in 6 more than 3 mm up),
# so a beam just over the floor misses them. A roof HOOD_G over the floor around the beam limits
# how high a pill can pass: any pill thicker than HOOD_G - BEAM_H then covers the beam.
HOOD_G = float(os.environ.get("HOOD_G", "12.5"))    # 9.5 (2 Dec) wedged a Sambucol tilted on edge (diagonal 10.85); 12.5 clears every pill diagonal
HOOD = os.environ.get("CHUTE_HOOD", "1") == "1"
HOOD_BEFORE, HOOD_AFTER = 8.0, 10.0                # flat roof from s_b - 8 to s_b + 10
HOOD_RAMP = float(os.environ.get("HOOD_RAMP", "5.0"))  # 45° lead-in above; 8 hit the front panel, 5 clears it
SENS_LEN, SENS_W, SENS_T, LENS_TO_END, LENS_TO_HOLE = 20.0, 10.0, 8.0, 5.0, 10.0
LENS_POCKET_D, LENS_RING_DEPTH, LED_POCKET_D, LENS_DEPTH = 8.6, 1.3, 3.6, 3.3
DOWEL_D = float(os.environ.get("DOWEL_D", "2.3"))
DOWEL_SOCKET_D, DOWEL_DEPTH = DOWEL_D + 0.1, 2.5
PAD_MARGIN = 1.5


def beam_geometry():
    """Pad face |x| (flat, ⟂ x, so the two lenses look straight at each other) and the points."""
    s0, s1 = BEAM_S - LENS_TO_END - PAD_MARGIN, BEAM_S - LENS_TO_END + SENS_LEN + PAD_MARGIN
    xs = max(width(s1) / 2 + T,                                    # covers the (tapered) wall
             width(BEAM_S) / 2 + LENS_DEPTH + 1.2,                 # 1.2 mm in front of the LED pocket
             width(BEAM_S + LENS_TO_HOLE) / 2 + DOWEL_DEPTH + 1.2) # blind socket, 1.2 mm to the inside
    lens = O + E_B * BEAM_S + N * BEAM_H
    hole = O + E_B * (BEAM_S + LENS_TO_HOLE) + N * BEAM_H
    return dict(xs=xs, s0=s0, s1=s1, lens=lens, hole=hole)


def _chute_box(x0, x1, s0, s1, n0, n1):
    pl = cq.Plane(origin=O + E_B * s0 + N * n0 + cq.Vector(x0, 0, 0), xDir=cq.Vector(1, 0, 0), normal=N)
    return cq.Workplane(pl).center((x1 - x0) / 2, (s1 - s0) / 2).rect(x1 - x0, s1 - s0).extrude(n1 - n0)


def beam_pads(body):
    g = beam_geometry()
    xs = g["xs"]
    n_top = BEAM_H + SENS_W / 2 + PAD_MARGIN
    for sd in (-1, 1):
        x0, x1 = sorted((sd * (width(g["s0"]) / 2 - 0.5), sd * xs))   # from inside the wall (re-opened below) to the face
        body = body.union(_chute_box(x0, x1, g["s0"], g["s1"], -T, n_top))
    # re-open the chute between the pads (the pads were boxes that reached in to the narrowest wall)
    inner = [(-W_LIP / 2, 0), (W_LIP / 2, 0), (W_BACK / 2, L), (-W_BACK / 2, L)]
    body = body.cut(cq.Workplane(plane_at(0)).polyline(inner).close().extrude(H + 1))
    for sd in (-1, 1):
        ax = cq.Vector(-sd, 0, 0)                                  # from the pad face inward
        face = lambda p: cq.Vector(sd * xs, p.y, p.z)
        lens, hole = g["lens"], g["hole"]
        body = body.cut(_teardrop(face(lens) + cq.Vector(sd * 0.05, 0, 0), ax, N, LENS_POCKET_D / 2, LENS_RING_DEPTH + 0.05))
        body = body.cut(_teardrop(face(lens) + cq.Vector(sd * 0.05, 0, 0), ax, N, LED_POCKET_D / 2, xs + 1))   # into the chute
        body = body.cut(_teardrop(face(hole) + cq.Vector(sd * 0.05, 0, 0), ax, N, DOWEL_SOCKET_D / 2, DOWEL_DEPTH + 0.05))
    return body


def hood():
    """Roof over the chute at the beam: flat underside HOOD_G above the floor, a 45° lead-in up the slope
    (a pill meeting it is pushed down, not caught). Printed floor down it is a bridge between the two
    walls (≤ 32 mm) plus a 45° face."""
    s0, s1 = BEAM_S - HOOD_BEFORE, BEAM_S + HOOD_AFTER
    xo = width(s1 + HOOD_RAMP) / 2 + T
    prof = [(s0, HOOD_G), (s1, HOOD_G), (s1 + HOOD_RAMP, HOOD_G + HOOD_RAMP),
            (s1 + HOOD_RAMP, HOOD_G + HOOD_RAMP + T * 1.4), (s1, HOOD_G + T * 1.4), (s0, HOOD_G + T)]
    pl = cq.Plane(origin=O + cq.Vector(-xo, 0, 0), xDir=E_B, normal=cq.Vector(1, 0, 0))
    roof = cq.Workplane(pl).polyline(prof).close().extrude(2 * xo)
    # trim to the trough's outside (the walls taper)
    outer = [(-W_LIP / 2 - T, 0), (W_LIP / 2 + T, 0), (W_BACK / 2 + T, L + T), (-W_BACK / 2 - T, L + T)]
    return roof.intersect(cq.Workplane(plane_at(0)).workplane(offset=-T).polyline(outer).close().extrude(H + T))


def beam_parts():
    """Stand-ins for checks and the assembly: housings (with lens ring and LED), dowels, caps."""
    g = beam_geometry()
    xs, out = g["xs"], {}
    for sd, nm in ((-1, "emitter"), (1, "receiver")):
        ax = cq.Vector(sd, 0, 0)
        cyl = lambda p, r, l, d=ax: cq.Workplane(cq.Plane(origin=p, xDir=_any_perp(d), normal=d)).circle(r).extrude(l)
        hb = _chute_box(*sorted((sd * xs, sd * (xs + SENS_T))), BEAM_S - LENS_TO_END, BEAM_S - LENS_TO_END + SENS_LEN,
                        BEAM_H - SENS_W / 2, BEAM_H + SENS_W / 2)
        lens0 = cq.Vector(sd * xs, g["lens"].y, g["lens"].z)
        hb = hb.union(cyl(lens0, 4.0, 1.02, -ax)).union(cyl(lens0 - ax * 1.02, 1.5, 2.15, -ax))
        hole0 = cq.Vector(sd * xs, g["hole"].y, g["hole"].z)
        out[f"ir_{nm}_adafruit2167"] = hb.cut(cyl(hole0 - ax * 0.1, 1.2, SENS_T + 0.2))
        out[f"dowel_{nm}"] = cyl(hole0 - ax * DOWEL_DEPTH, DOWEL_D / 2, DOWEL_DEPTH + SENS_T + 3.0)
        out[f"dowel_cap_{nm}"] = cyl(hole0 + ax * SENS_T, 3.0, 4.0)
    return out


def _any_perp(a):
    t = cq.Vector(1, 0, 0) if abs(a.x) < 0.9 else cq.Vector(0, 1, 0)
    return a.cross(t).normalized()


def _dot(a, b):
    return a.x * b.x + a.y * b.y + a.z * b.z


def joint_point(post):
    """Bolt axis point on the trough wall's outer face, in the bracket's plane y = post y."""
    h = post["h"]                  # height above the floor along N
    s = slope_of_y(post.get("joint_y", post["y"]), h)
    x = post["side"] * wall_x(s)
    p = O + E_B * s + N * h
    return cq.Vector(x, p.y, p.z), s, h


def ribs_and_holes(body):
    for p in POSTS:
        q, s, h = joint_point(p)
        sd = p["side"]
        # the plane's y axis is N × x, which points down the slope on the left (sd = -1): start the rib
        # on whichever side makes it run across the screw (7 Dec fix: the left rib sat 7-21 mm below its screw)
        up = 1.0 if N.cross(cq.Vector(sd, 0, 0)).dot(E_B) > 0 else -1.0
        pl = cq.Plane(origin=O + E_B * (s - up * RIB_W / 2) + cq.Vector(sd * (wall_x(s) - T - 0.5), 0, 0) + N * (-T),
                      xDir=cq.Vector(sd, 0, 0), normal=N)
        ro = p["rib_out"]
        rib = cq.Workplane(pl).polyline([(0, 0), (T + 0.5 + ro, 0), (T + 0.5 + ro, RIB_W), (0, RIB_W)]
                                        ).close().extrude(h + 8 + T)
        body = body.union(rib)
        # countersunk screw from inside the trough: through wall and rib, flush inside
        x_in = sd * (wall_x(s) - T)
        start = cq.Vector(x_in - sd * 1.0, q.y, q.z)
        body = body.cut(_teardrop(start, cq.Vector(sd, 0, 0), N, M3_CLEAR / 2, T + ro + 3))
        csk = cq.Solid.makeCone(CSK_D / 2, M3_CLEAR / 2, (CSK_D - M3_CLEAR) / 2,
                                cq.Vector(x_in, q.y, q.z), cq.Vector(sd, 0, 0))
        body = body.cut(cq.Workplane(obj=csk))
    return body


def bracket(p):
    """Flat bracket from an enclosure post to a rib on the trough. "arm": plate in the
    plane y = post y, printed on its −y face. "face": plate in a plane x = const against
    the rib, printed on its outer (+x) face. Neither covers the post screw, so a driver reaches its
    head from above."""
    q, s, h = joint_point(p)
    sd = p["side"]
    x_face = q.x + sd * p["rib_out"]             # rib outer face
    xm, zm = p["x"], p["z"]
    if p["kind"] == "arm":
        pts = [(xm + 7 * sd, zm), (xm + 7 * sd, zm + FOOT), (xm - 4 * sd, zm + FOOT),
               (x_face + 12 * sd, q.z + 7), (x_face, q.z + 7), (x_face, q.z - 7), (xm - 7 * sd, zm)]
        plate = cq.Workplane("XZ", origin=(0, p["y"] + BR_T / 2, 0)).polyline(pts).close().extrude(BR_T)
        up = cq.Vector(0, 1, 0)
        ins_axis = cq.Vector(sd, 0, 0)
    else:
        ym, yj = p["y"], q.y
        pts = [(ym - 7, zm), (ym + 7, zm), (yj + 7, q.z - 7), (yj + 7, q.z + 7), (ym + 4.5, q.z + 7),
               (ym + 4.5, zm + FOOT), (ym - 7, zm + FOOT)]
        plate = cq.Workplane("YZ", origin=(x_face, 0, 0)).polyline(pts).close().extrude(BR_T * sd)
        up = cq.Vector(-sd, 0, 0)    # printed on its outer face, so the insert hole opens upward
        ins_axis = cq.Vector(sd, 0, 0)
    # post screw, vertical, through the foot (head on the foot top)
    plate = plate.cut(_teardrop(cq.Vector(xm, p["y"], zm - 1), cq.Vector(0, 0, 1), up, M3_CLEAR / 2, FOOT + 2))
    # heat-set insert for the countersunk screw from inside the trough
    plate = plate.cut(_teardrop(cq.Vector(x_face - sd * 0.01, q.y, q.z), ins_axis, up, INSERT_HOLE / 2, 6.5))
    return plate


# Pill cup: sits loose on the weighing tray's flat floor (z −135; flat for y −136.8..−114,
# |x| < 25.5 clear of the tray's hold-down bumps) and is
# weighed with it. The V7 tray's own back lip is 5 mm and its front is a low ramp, and in the
# 4-pill dose test (sim.v7_drop --dose 4) pills landing on earlier pills bounced over them.
# The cup's back wall stops 1.5 mm under the chute floor; the other walls are 20 mm (top
# 0.6 mm under enclosure ribs at |x| > 22).
CUP = dict(y0=float(os.environ.get("CUP_Y0", "-143.0")),   # v1/v2: -136.3; v4: 6.7 mm deeper so a capsule lies front to back
           y1=-114.5, half_x=25.0, z0=-135.0, top=-115.0, back_top=-121.5,
           wall=2.0, floor=1.6, r=6.0,
           front_top=float(os.environ.get("CUP_FRONT_TOP", "-95.0")),
           front_chamfer=float(os.environ.get("CUP_FRONT_CHAMFER", "6")))
# front_top (2 Dec): the team's 8.1 x 5.0 iron tablet comes off the 37° chute at ~1 m/s, airborne
# over the lip, hits the cup's front wall near its top (z -115) and bounced out of the window
# (2 of 200 in sim.v7_drop --chute). The front wall now rises to front_top. It sits in front of
# the front panel's controls (they start at y -132.3), where the window is open to z -60, and
# the removal path moves the cup forward before it lifts.


def pill_cup():
    c = CUP
    w, d = 2 * c["half_x"], c["y1"] - c["y0"]
    yc = (c["y0"] + c["y1"]) / 2
    outer = (cq.Workplane("XY").workplane(offset=c["z0"]).center(0, yc).rect(w, d).extrude(c["top"] - c["z0"])
             .edges("|Z").fillet(c["r"]))
    inner = (cq.Workplane("XY").workplane(offset=c["z0"] + c["floor"]).center(0, yc)
             .rect(w - 2 * c["wall"], d - 2 * c["wall"]).extrude(50).edges("|Z").fillet(c["r"] - c["wall"]))
    cup = outer.cut(inner)
    # low back wall (under the chute lip)
    notch = (cq.Workplane("XY").workplane(offset=c["back_top"]).center(0, c["y1"] - 4)
             .rect(w - 2 * c["r"], 10).extrude(30))
    cup = cup.cut(notch)
    if c["front_chamfer"] > 0:
        # 45° chamfer along the bottom front edge: the deeper cup's front edge sits where the
        # tray floor starts to ramp up, and must ride up it while the cup is slid out
        k = c["front_chamfer"]
        ky = 0.93 * k   # 47° from horizontal (not 45°): prints without support and passes the 45° overhang check
        # triangle whose long side is the chamfer line through (y0 + ky, z0) and (y0, z0 + k), extended
        a = (c["y0"] + 1.3 * ky, c["z0"] - 0.3 * k)
        bb = (c["y0"] - 0.3 * ky, c["z0"] + 1.3 * k)
        corner = (c["y0"] - 3.0, c["z0"] - 3.0)
        wedge = (cq.Workplane("YZ").polyline([a, bb, corner]).close()
                 .extrude(w + 2).translate((-w / 2 - 1, 0, 0)))
        leg = k + math.sqrt(2) * c["wall"] - c["wall"] - c["floor"]   # inner face parallel to the outer, one wall in
        inner_wedge = (cq.Workplane("YZ").polyline([(c["y0"] + c["wall"], c["z0"] + c["floor"]),
                                                      (c["y0"] + c["wall"] + leg, c["z0"] + c["floor"]),
                                                      (c["y0"] + c["wall"], c["z0"] + c["floor"] + leg)]).close()
                       .extrude(w - 2 * c["wall"]).translate((-w / 2 + c["wall"], 0, 0)))
        cup = cup.union(inner_wedge.intersect(outer)).cut(wedge)   # cut last, so nothing pokes out past the chamfer
    if c["front_top"] > c["top"]:
        # raised front wall: same plan as the cup's front wall, fillets at the two corners
        fw = (cq.Workplane("XY").workplane(offset=c["top"] - 0.5).center(0, c["y0"] + c["wall"] / 2)
              .rect(w - 2 * c["r"] + 2 * c["wall"], c["wall"]).extrude(c["front_top"] - c["top"] + 0.5))
        cup = cup.union(fw).edges("|Y").edges(">Z").fillet(0.8)
    return cup


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    keep = _keepout()
    body = ribs_and_holes(trough())
    if BEAM:
        body = beam_pads(body)
        if HOOD:
            body = body.union(hood())
    body = body.cut(keep)
    if FRONT_TRIM:
        # vertical cut at the lip: the side walls stand perpendicular to the 37° floor, so their front
        # edges leaned forward over the cup (to y -128.8, down to z -121) and capsules came to rest
        # leaning on them (sim.v7_drop --dose 2: 11 of 100). Nothing of the chute now overhangs the cup.
        body = body.cut(cq.Workplane("XY").box(400, 100, 300, centered=(True, False, True))
                        .translate((0, LIP_Y - 100, -60)))
    parts = {"chute": (body, [-FLOOR_DEG, 0, 0], "floor down"),
             "pill_cup": (pill_cup(), [0, 0, 0], "floor down")}
    for p in POSTS:
        rot = [90, 0, 0] if p["kind"] == "arm" else [0, 90 * p["side"], 0]
        parts[p["name"]] = (bracket(p).cut(keep), rot, "flat")
    man = dict(variant="v2_v7_module", pill="chute", parts=[], clearances=[])
    for n, (shape, rot, how) in parts.items():
        cq.exporters.export(shape, str(OUT / f"{n}.step"))
        cq.exporters.export(shape, str(OUT / f"{n}.stl"), tolerance=0.02, angularTolerance=0.08)
        man["parts"].append(dict(name=n, stl=f"{n}.stl", step=f"{n}.step", print_rotation=rot, bed=how,
                                 max_overhang_mm2=4.0))
    if BEAM:   # stand-ins (not printed): sensors, dowels, caps, for the clash check and the assembly
        for n, shape in beam_parts().items():
            cq.exporters.export(shape, str(OUT / f"{n}.stl"), tolerance=0.02, angularTolerance=0.08)
            cq.exporters.export(shape, str(OUT / f"{n}.step"))
    (OUT / "manifest.json").write_text(json.dumps(man, indent=2))
    return parts


if __name__ == "__main__":
    for n, (s, _, _) in build().items():
        bb = s.val().BoundingBox()
        print(f"{n}: x {bb.xmin:.1f}..{bb.xmax:.1f} y {bb.ymin:.1f}..{bb.ymax:.1f} z {bb.zmin:.1f}..{bb.zmax:.1f}"
              f" vol {s.val().Volume():.0f} mm³")
