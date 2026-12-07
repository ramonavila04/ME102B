"""Motor gear, PETG, bore +0.21 mm (from the 7 Dec coupon), 3 copies on one plate.
"21" is debossed on the top face so it can't be mixed up with the earlier gear sets.

    python print/motor_gear_021_petg_2026-12-07/make_set.py
"""
import os, sys
import cadquery as cq
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "cad", "variants", "v2_v7_module"))
import build as m

CLEAR = 0.21
g = m.make_motor_gear(CLEAR).translate((0, 0, m.GEAR_W))          # z 0..6, gear face down at z 0
label = (cq.Workplane("XY").workplane(offset=m.GEAR_W).center(-5.4, 0)
         .text(f"{round(CLEAR * 100)}", 2.8, -0.5, combine=False, halign="center", valign="center"))
g = g.cut(label)
name = f"07_motor_gear_PETG_bore_{round(CLEAR * 100):03d}"
cq.exporters.export(g, os.path.join(HERE, "step", name + ".step"))
cq.exporters.export(g, os.path.join(HERE, name + ".stl"), tolerance=0.01, angularTolerance=0.1)
solid = g.val()
plate = cq.Workplane(obj=cq.Compound.makeCompound([solid.translate(cq.Vector(30 * i, 0, 0)) for i in range(3)]))
cq.exporters.export(plate, os.path.join(HERE, name + "_x3.stl"), tolerance=0.01, angularTolerance=0.1)
print(name, round(g.val().Volume(), 1))
