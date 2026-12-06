#!/usr/bin/env python3
"""Write an SVG next to each laser DXF, in true mm (Illustrator opens SVG at 1:1, unlike DXF).

    python cad/variants/v2_v7_x2d/laser/dxf_to_svg.py

Cut lines: 0.01 mm red (RGB 255, 0, 0) hairlines, no fill. y is flipped to SVG's y-down.
"""
from pathlib import Path
import ezdxf

HERE = Path(__file__).resolve().parent
PAD = 2.0


def convert(dxf):
    ms = ezdxf.readfile(dxf).modelspace()
    shapes, xs, ys = [], [], []
    for e in ms:
        if e.dxftype() == "CIRCLE":
            (x, y, _), r = e.dxf.center, e.dxf.radius
            shapes.append(("c", x, y, r)); xs += [x - r, x + r]; ys += [y - r, y + r]
        elif e.dxftype() == "LWPOLYLINE":
            pts = [(p[0], p[1]) for p in e.get_points("xy")]
            shapes.append(("p", pts)); xs += [p[0] for p in pts]; ys += [p[1] for p in pts]
    x0, y1 = min(xs) - PAD, max(ys) + PAD
    w, h = max(xs) + PAD - x0, y1 - (min(ys) - PAD)
    st = 'fill="none" stroke="#FF0000" stroke-width="0.01"'
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w:.3f}mm" height="{h:.3f}mm" viewBox="0 0 {w:.3f} {h:.3f}">']
    for s in shapes:
        if s[0] == "c":
            out.append(f'<circle cx="{s[1] - x0:.4f}" cy="{y1 - s[2]:.4f}" r="{s[3]:.4f}" {st}/>')
        else:
            d = " ".join(f"{px - x0:.4f},{y1 - py:.4f}" for px, py in s[1])
            out.append(f'<polygon points="{d}" {st}/>')
    out.append("</svg>")
    dxf.with_suffix(".svg").write_text("\n".join(out) + "\n")
    print(dxf.with_suffix(".svg").name, f"{w:.1f} x {h:.1f} mm")


if __name__ == "__main__":
    for f in sorted(HERE.glob("*.dxf")):
        convert(f)
