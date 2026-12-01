"""Pill set used by every variant (PLAN.md section 1, ASSUMPTIONS A2/A3).

All lengths in millimetres, masses in grams. Edit the nominal values here after
measuring real pills; CAD and sim both read this file.
"""
from __future__ import annotations

from dataclasses import dataclass, replace

import numpy as np
import trimesh


@dataclass(frozen=True)
class Pill:
    id: str
    label: str
    kind: str          # "tablet" | "caplet" | "capsule"
    length: float      # longest dimension (diameter for round tablets)
    width: float       # second dimension (diameter for round tablets and capsules)
    thickness: float   # smallest dimension
    band: float        # straight side-wall height for tablets/caplets (0 for capsules)
    tol: float         # ± tolerance applied to length/width/thickness
    tol_length: float  # ± tolerance on length (capsules differ)
    mass_g: float

    @property
    def bounding_radius(self) -> float:
        return 0.5 * float(np.linalg.norm([self.length, self.width, self.thickness]))

    def sample(self, rng: np.random.Generator) -> "Pill":
        """Draw one pill with every dimension uniform inside its tolerance."""
        d = lambda t: rng.uniform(-t, t)
        if self.kind == "tablet":
            dia = self.length + d(self.tol)
            th = self.thickness + d(self.tol)
            return replace(self, length=dia, width=dia, thickness=th,
                           band=self.band * th / self.thickness)
        if self.kind == "capsule":
            dia = self.width + d(self.tol)
            return replace(self, length=self.length + d(self.tol_length), width=dia, thickness=dia)
        th = self.thickness + d(self.tol)
        return replace(self, length=self.length + d(self.tol_length), width=self.width + d(self.tol),
                       thickness=th, band=self.band * th / self.thickness)

    def mesh(self, segments: int = 32) -> trimesh.Trimesh:
        """Convex surface mesh of the pill, centred, thickness along z, length along x."""
        if self.kind == "capsule":
            m = trimesh.creation.capsule(height=self.length - self.width, radius=self.width / 2,
                                         count=[segments, segments // 2])
            m.apply_transform(trimesh.transformations.rotation_matrix(np.pi / 2, [0, 1, 0]))
            return m
        # Tablet / caplet: plan outline (circle or stadium) with a straight band
        # and domed faces. Each face is an elliptical dome over the outline.
        cap = (self.thickness - self.band) / 2
        a, b = self.length / 2, self.width / 2
        straight = a - b  # half-length of the straight part of a stadium (0 for a circle)
        pts = []
        rings = 4
        for k in range(rings):  # dome rings from rim (k=0) toward the top
            s = 1 - (k / rings) * 0.999
            h = self.band / 2 + cap * np.sqrt(max(0.0, 1 - s * s))
            for t in np.linspace(0, 2 * np.pi, segments, endpoint=False):
                x, y = b * s * np.cos(t), b * s * np.sin(t)
                x += np.sign(np.cos(t)) * straight * s if straight > 0 else 0.0
                pts += [(x, y, h), (x, y, -h)]
        pts += [(0, 0, self.thickness / 2), (0, 0, -self.thickness / 2)]
        return trimesh.convex.convex_hull(np.array(pts))


PILLS = {
    "iron": Pill("iron", "Nature Made Iron 65 mg (team test pill, ESTIMATED size)", "tablet",
                 length=9.5, width=9.5, thickness=5.0, band=2.6, tol=0.15, tol_length=0.15,
                 mass_g=0.40),
    # Team measured 1 Dec (calipers): Nature Made Iron 65 mg, Ø8.1 × 5.0. Straight-side (band)
    # height not measured: 3.0 assumed (ASSUMPTIONS.md I1); mass kept at the iron kit's 0.40 g
    "iron_nm": Pill("iron_nm", "Nature Made Iron 65 mg (team measured 8.1 x 5.0)", "tablet",
                    length=8.1, width=8.1, thickness=5.0, band=3.0, tol=0.15, tol_length=0.15,
                    mass_g=0.40),
    "iron_nm70": Pill("iron_nm70", "Nature Made Iron 8.1 x 5.0, open notch 70% deep", "tablet",
                    length=8.1, width=8.1, thickness=5.0, band=3.0, tol=0.15, tol_length=0.15, mass_g=0.40),
    "iron_nm70r": Pill("iron_nm70r", "Nature Made Iron 8.1 x 5.0, 70% notch, rock every 4 empty pockets", "tablet",
                    length=8.1, width=8.1, thickness=5.0, band=3.0, tol=0.15, tol_length=0.15, mass_g=0.40),
    "iron_nm70u": Pill("iron_nm70u", "Nature Made Iron 8.1 x 5.0, 70% notch, 20 deg undercut", "tablet",
                    length=8.1, width=8.1, thickness=5.0, band=3.0, tol=0.15, tol_length=0.15, mass_g=0.40),
    "iron_nm80": Pill("iron_nm80", "Nature Made Iron 8.1 x 5.0, open notch 80% deep", "tablet",
                    length=8.1, width=8.1, thickness=5.0, band=3.0, tol=0.15, tol_length=0.15, mass_g=0.40),
    "iron_nm55": Pill("iron_nm55", "Nature Made Iron 8.1 x 5.0, open notch 55% deep", "tablet",
                    length=8.1, width=8.1, thickness=5.0, band=3.0, tol=0.15, tol_length=0.15, mass_g=0.40),
    "small": Pill("small", "Small round tablet (81 mg aspirin class)", "tablet",
                  length=6.0, width=6.0, thickness=2.8, band=1.6, tol=0.10, tol_length=0.10,
                  mass_g=0.10),
    "caplet": Pill("caplet", "Large oblong caplet (multivitamin class)", "caplet",
                   length=19.0, width=8.5, thickness=6.5, band=3.5, tol=0.20, tol_length=0.20,
                   mass_g=1.20),
    "cap0": Pill("cap0", "Size-0 hard capsule", "capsule",
                 length=21.7, width=7.65, thickness=7.65, band=0.0, tol=0.08, tol_length=0.30,
                 mass_g=0.50),
    # Team test pill from 29 Nov (replaces the capsule for testing): Sambucol Black Elderberry
    # Cold & Flu Relief tablets, 10 mm diameter x 4.2 mm thick (team measurement). Band height,
    # tolerances and mass are ASSUMED (ASSUMPTIONS.md, P2).
    "sambucol": Pill("sambucol", "Sambucol Black Elderberry Cold & Flu tablet (team test pill, 10 x 4.2)", "tablet",
                     length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15,
                     mass_g=0.40),
    "sambucol_open": Pill("sambucol_open", "Sambucol tablet, open-notch disc (10 x 4.2)", "tablet",
                          length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15,
                          mass_g=0.40),
    "sambucol_s55": Pill("sambucol_s55", "Sambucol tablet, open notch 55% deep (10 x 4.2)", "tablet",
                 length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15,
                 mass_g=0.40),
    "sambucol_s70": Pill("sambucol_s70", "Sambucol tablet, open notch 70% deep (10 x 4.2)", "tablet",
                 length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15,
                 mass_g=0.40),
    "sambucol_s70n": Pill("sambucol_s70n", "Sambucol tablet, 70% open notch, snug 10.55 (10 x 4.2)", "tablet",
                 length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15, mass_g=0.40),
    "sambucol_s70nb": Pill("sambucol_s70nb", "Sambucol tablet, snug 10.55 disc on the current (s70) back plate (10 x 4.2)", "tablet",
                 length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15, mass_g=0.40),
    "sambucol_s70w": Pill("sambucol_s70w", "Sambucol tablet, 70% open notch + wiper 2.4 mm (10 x 4.2)", "tablet",
                 length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15, mass_g=0.40),
    "sambucol_step70": Pill("sambucol_step70", "Sambucol tablet, stepped notch 70% inboard (10 x 4.2)", "tablet",
                 length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15,
                 mass_g=0.40),
    "sambucol_step55": Pill("sambucol_step55", "Sambucol tablet, stepped notch 55% inboard (10 x 4.2)", "tablet",
                 length=10.0, width=10.0, thickness=4.2, band=2.2, tol=0.15, tol_length=0.15,
                 mass_g=0.40),
    # Team test pill from 29 Nov: St John's Wort capsules, measured with calipers at 21.75 mm long
    # x 7.75 mm diameter. Tolerances and mass are ASSUMED (see ASSUMPTIONS.md, P1).
    "sjw": Pill("sjw", "St John's Wort capsule (team test pill, measured 21.75 x 7.75)", "capsule",
                length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30,
                mass_g=0.50),
    # same capsule; the kit name selects the canister with a skimmer over the upper half
    "sjw_long": Pill("sjw_long", "St John's Wort capsule, canister with a 35 mm stub (21.75 x 7.75)", "capsule",
                     length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30,
                     mass_g=0.50),
    "sjw_m12": Pill("sjw_m12", "St John's Wort capsule, canister mouth edge at y -12 (21.75 x 7.75)", "capsule",
                    length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_m18": Pill("sjw_m18", "St John's Wort capsule, canister mouth edge at y -18 (21.75 x 7.75)", "capsule",
                    length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_m0": Pill("sjw_m0", "St John's Wort capsule, canister mouth edge at y 0 (21.75 x 7.75)", "capsule",
                   length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_m6": Pill("sjw_m6", "St John's Wort capsule, canister mouth edge at y +6 (21.75 x 7.75)", "capsule",
                   length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_h45": Pill("sjw_h45", "St John's Wort capsule, leaning hopper 45 mm (21.75 x 7.75)", "capsule",
                    length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_h55": Pill("sjw_h55", "St John's Wort capsule, leaning hopper 55 mm (21.75 x 7.75)", "capsule",
                    length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_oldbp": Pill("sjw_oldbp", "St John's Wort capsule, leaning hopper, pre-1-Dec back plate (A/B)", "capsule",
                      length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_nc": Pill("sjw_nc", "St John's Wort capsule, leaning hopper, hub without cone", "capsule",
                   length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_nh": Pill("sjw_nh", "St John's Wort capsule, leaning hopper, no hub", "capsule",
                   length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30, mass_g=0.50),
    "sjw_skim": Pill("sjw_skim", "St John's Wort capsule, canister with skimmer (21.75 x 7.75)", "capsule",
                     length=21.75, width=7.75, thickness=7.75, band=0.0, tol=0.10, tol_length=0.30,
                     mass_g=0.50),
}

if __name__ == "__main__":
    for p in PILLS.values():
        m = p.mesh()
        ext = m.extents
        print(f"{p.id:7s} extents {ext.round(2)} vol {m.volume:7.1f} mm3 "
              f"density {p.mass_g / m.volume * 1000:.2f} g/cc watertight={m.is_watertight}")
