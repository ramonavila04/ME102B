#!/usr/bin/env python3
"""Laser-cut version of the three-module deck (deck_back3.py), as flat 2D DXFs (7 Dec).

    python cad/variants/v2_v7_x2d/deck_back3_laser.py

The printed deck has counterbores and heat-set insert pockets, which a laser cannot make. These
DXFs keep the outline and the central opening exactly, and give every hole a size for a flat plate:

  A  shell screws (6, r 100)       Ø3.4  M3 clearance, down into the shell top ring's inserts
  B  module ear screws (2/module)  Ø2.5  tap M3 (deck_back3_laser_tap.dxf)
                                   Ø3.4  M3 clearance + nut below (deck_back3_laser_clear.dxf)
  C  V7 stand holes (2/module)     Ø3.4  optional: M3 from below into the stand's V7 inserts

The front three module positions get no holes. Outputs to laser/ (mm, 1:1) with a labelled PNG.
"""
import importlib.util, math, sys
from pathlib import Path
import cadquery as cq

HERE = Path(__file__).resolve().parent
s = importlib.util.spec_from_file_location("db", HERE / "deck_back3.py"); D = importlib.util.module_from_spec(s); s.loader.exec_module(D)
X = D.X
OUT = HERE / "laser"
CLEAR, TAP = 3.4, 2.5
SHELL_R = 100.0


def to_deck(k, x, y):
    t = math.radians(X.m.MOD_ANGLES[k] - 90)
    yy = y + X.m.MOD_R
    return (x * math.cos(t) - yy * math.sin(t), x * math.sin(t) + yy * math.cos(t))


def holes(ear_d):
    h = [("A", SHELL_R * math.cos(math.radians(a)), SHELL_R * math.sin(math.radians(a)), CLEAR) for a in range(0, 360, 60)]
    for k in D.KEEP:
        for sx in (-1, 1):
            h.append(("B", *to_deck(k, sx * X.EAR_X, X.EAR_Y), ear_d))
        for ix, iy in X.m.INSERTS:
            h.append(("C", *to_deck(k, ix, iy), CLEAR))
    return h


def plate(ear_d):
    sec = D.deck_back3().section(-4.5).faces().val()
    opening = [w for w in sec.innerWires() if w.BoundingBox().xlen > 20][0]
    face = cq.Face.makeFromWires(sec.outerWire(), [opening])
    p = cq.Workplane(obj=cq.Solid.extrudeLinear(face, cq.Vector(0, 0, 1)))
    for _, x, y, d in holes(ear_d):
        p = p.cut(cq.Workplane("XY").workplane(offset=-10).center(x, y).circle(d / 2).extrude(20))
    return p, opening


def picture(opening, path):
    import matplotlib; matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    fig, ax = plt.subplots(figsize=(9, 9))
    ax.add_patch(plt.Circle((0, 0), 113, fill=False, lw=1.5))
    pl = [(v.x, v.y) for v in opening.positions([i / 400 for i in range(401)])]
    ax.plot([p[0] for p in pl], [p[1] for p in pl], "k-", lw=1.2)
    col = {"A": "tab:red", "B": "tab:blue", "C": "tab:green"}
    for lab, x, y, d in holes(TAP):
        ax.add_patch(plt.Circle((x, y), max(d, 3.4) / 2 + 1.2, color=col[lab]))
        ax.annotate(f"{lab}\n({x:.1f}, {y:.1f})", (x, y), textcoords="offset points", xytext=(0, 9), ha="center", fontsize=7)
    names = {0: "module 1 (back)", 1: "module 2 (back-left)", 5: "module 6 (back-right)"}
    for k, n in names.items():
        x, y = to_deck(k, 0, 0); ax.text(x * 0.78, y * 0.78, n, ha="center", fontsize=8, style="italic")
    ax.text(0, 0, "central opening:\npills fall through\nto the chute", ha="center", va="center", fontsize=9)
    ax.text(0, -95, "FRONT (screen panel)", ha="center", fontsize=9, weight="bold")
    ax.legend(handles=[plt.Line2D([], [], marker="o", ls="", color=col[k], label=t) for k, t in
                       [("A", "A  Ø3.4  shell screws (M3 into shell ring inserts)"),
                        ("B", "B  Ø2.5 tap M3 (or Ø3.4 + nut)  module ear screws"),
                        ("C", "C  Ø3.4  optional: M3 from below into the stand")]],
              loc="upper center", bbox_to_anchor=(0.5, -0.02), fontsize=8, ncol=1, frameon=False)
    ax.set_aspect("equal"); ax.set_xlim(-120, 120); ax.set_ylim(-120, 120); ax.grid(alpha=0.2)
    ax.set_title("deck_back3 laser plate, top view (mm, origin = deck centre, +y = back)")
    fig.savefig(path, dpi=150, bbox_inches="tight")


def main():
    OUT.mkdir(exist_ok=True)
    for name, ear in (("tap", TAP), ("clear", CLEAR)):
        p, opening = plate(ear)
        cq.exporters.exportDXF(cq.Workplane("XY").add(p.faces("<Z").val()), str(OUT / f"deck_back3_laser_{name}.dxf"))
        print(name, "holes", len(holes(ear)), "area", round(p.faces("<Z").val().Area()))
    picture(opening, OUT / "deck_back3_laser.png")
    for lab, x, y, d in holes(TAP):
        print(lab, round(x, 1), round(y, 1), d)


if __name__ == "__main__":
    main()
