"""Motor gear fit set centred on +0.35 mm (5 Dec). Marks: 1-4 square pits on the top face."""
import math, os, sys
import cadquery as cq
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "cad", "variants", "v2_v7_module"))
import build as m

SET = [(0.31, 1), (0.33, 2), (0.35, 3), (0.37, 4)]
for clear, n in SET:
    g = m.make_motor_gear(clear).translate((0, 0, m.GEAR_W))      # z 0..6, face down at z 0
    for i in range(n):
        a = math.radians(90 + i * 40)
        x, y = 5.4 * math.cos(a), 5.4 * math.sin(a)
        g = g.cut(cq.Workplane("XY").workplane(offset=m.GEAR_W - 0.5).center(x, y)
                  .rect(1.4, 1.4).extrude(1).rotate((x, y, 0), (x, y, 1), math.degrees(a)))
    name = f"07_motor_gear_PETG_bore_{int(round(clear*100)):03d}_{n}sq"
    cq.exporters.export(g, os.path.join(HERE, name + ".stl"), tolerance=0.01, angularTolerance=0.1)
    cq.exporters.export(g, os.path.join(HERE, "step", name + ".step"))
    print(name, g.val().Volume())
