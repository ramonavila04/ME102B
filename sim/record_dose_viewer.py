#!/usr/bin/env python3
"""Record 4-pill doses through funnel v6 and the fenced tray for the three.js viewer (viewer/).

    python -m sim.record_dose_viewer sjw_nh:5000 iron_nm70:5000 sambucol_s70:5000 sjw_nh:5025

Each entry runs `sim.v7_drop.run_dose(..., record=True)`, the same code path and seeds as the
dose results in results/v7_drop_funnel_v6_fence_ramp_dose4/, with the same set-up:
CHUTE_DIR=funnel_v6, CHUTE_PARTS=funnel, no cup, and the weighed_tray_*.stl fence and ramp.
It writes viewer/trials/dose_<pill>_<seed>.json (display meshes in the enclosure frame, mm; the
recorded poses at 60 fps; one entry per pill) and adds it to viewer/trials/index.json. It also
writes viewer/trials/doses.json, the pass counts from the 40-dose results, for the page's table.
Nothing in the replay is animated by hand.
"""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path

os.environ.setdefault("CHUTE_DIR", "funnel_v6")
os.environ.setdefault("CHUTE_PARTS", "funnel")
os.environ["V7_CUP"] = "0"

import numpy as np  # noqa: E402
import trimesh  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from sim import v7_drop as D  # noqa: E402

D.USE_CHUTE = True
OUT = ROOT / "viewer" / "trials"
RESULTS = ROOT / "results" / "v7_drop_funnel_v6_fence_ramp_dose4"
VARIANT = "Funnel v6 + fenced tray (4-pill dose)"
VARIANT_NAME = "Funnel v6 + fenced tray: 4-pill dose"
PLACE = {"Chute_funnel": "the funnel", "Enclosure": "the enclosure", "Funnel_mounts": "the funnel mounts"}


def _crop(m, box):
    lo, hi = np.asarray(box[0], float), np.asarray(box[1], float)
    for ax in range(3):
        n = np.zeros(3)
        n[ax] = 1
        m = m.slice_plane(lo, n)
        m = m.slice_plane(hi, -n)
    return m


def _mesh_json(m, cell):
    """Display mesh, lightened by vertex clustering on a `cell` mm grid. (Quadric decimation stalls
    on these CAD tessellations: the enclosure keeps half its faces.)"""
    q = np.floor(m.vertices / cell).astype(np.int64)
    uq, inv = np.unique(q, axis=0, return_inverse=True)
    inv = inv.reshape(-1)
    v = np.zeros((len(uq), 3))
    np.add.at(v, inv, m.vertices)
    v /= np.bincount(inv)[:, None]
    f = inv[m.faces]
    f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    _, first = np.unique(np.sort(f, 1), axis=0, return_index=True)
    f = f[np.sort(first)]
    used = np.unique(f)
    remap = np.full(len(v), -1)
    remap[used] = np.arange(len(used))
    return dict(v=np.round(v[used], 1).reshape(-1).tolist(), f=remap[f].reshape(-1).tolist())


def display_parts(kit, with_modules=True):
    """The parts the dose simulates, as display meshes. body: fixed, ghost (context, drawn
    fainter), station (weighed) or rotor (the module discs, drawn in the moving-part colour;
    they are stopped in a dose). with_modules=False leaves out the six modules' exit regions
    (sim/v7_chain.py draws its own modules)."""
    D.export_v7_parts()
    parts = []
    for n, (_tol, _cell, crop) in D.V7_PARTS.items():
        if n == "Funnel":
            continue
        m = trimesh.load(D.V7_CACHE / f"{n}.stl", force="mesh")
        if crop is not None:
            m = _crop(m, crop)
        body = "station" if n.startswith("Weighing") else ("fixed" if n == "Funnel_mounts" else "ghost")
        parts.append((n, m, body, 1.0 if n == "Funnel_mounts" else 2.0))
    for n in D.CHUTE_PARTS:
        parts.append((f"Chute_{n}", trimesh.load(D.CHUTE_DIR / f"{n}.stl", force="mesh"), "fixed", 0.8))
    for f in sorted(D.CHUTE_DIR.glob("weighed_*.stl")):
        parts.append((f"Weighing_{f.stem[len('weighed_'):]}", trimesh.load(f, force="mesh"), "station", 0.8))
    if not with_modules:
        return [dict(name=n, body=b, **_mesh_json(m, cell)) for n, m, b, cell in parts if len(m.faces)]
    d = D.MOD_DIR / kit
    if not (d / "sim_backplate.stl").exists():
        D.M.build(kit)
    mods = [("disc", ROOT / "cad" / "variants" / "v2_inclined_disc" / kit / "disc.stl", "rotor", 0.6),
            ("backplate", d / "sim_backplate.stl", "ghost", 1.0), ("hopper", d / "sim_hopper.stl", "ghost", 1.0)]
    for name, stl, body, cell in mods:
        base = _crop(trimesh.load(stl, force="mesh"), D.MODULE_CROP)
        for k in range(6):
            m = base.copy()
            m.vertices = D.module_to_enclosure(D.world_to_module(m.vertices), k)
            parts.append((f"m{k + 1}_{name}", m, body, cell))
    return [dict(name=n, body=b, **_mesh_json(m, cell)) for n, m, b, cell in parts if len(m.faces)]


def record(kit, seed, n=4):
    r = D.run_dose(kit, seed, n, record=True)
    pills = r.pop("pills")
    meshes = []
    for p in pills:
        pm = p.mesh(16)
        meshes.append(dict(v=np.round(pm.vertices, 3).reshape(-1).tolist(), f=pm.faces.reshape(-1).tolist()))
    cycles = []
    esc = r["where"] if r["outcome"] == "escaped" else None
    for i in range(len(r["released_s"])):
        t0 = r["released_s"][i]
        t1 = r["rest_s"][i] if i < len(r["rest_s"]) else r["frames"][-1][0]
        touch = (r.get("touching") or [[]] * n)[i]
        if esc == f"pill {i + 1}":
            oc, det = "escaped", "left the tray"
        elif touch:
            oc = "touching"
            det = "at rest touching " + ", ".join(PLACE.get(t, t) for t in touch) + ", so part of its weight misses the scale"
        elif r["outcome"] in ("ok", "touching", "moving"):
            oc, det = "ok", f"at rest on the scale tray {t1 - t0:.2f} s after release"
        else:
            oc, det = r["outcome"], r["outcome"]
        cycles.append(dict(outcome=oc, count=1, steps=0, start_s=t0, duration_s=round(t1 - t0, 3),
                           label=f"Pill {i + 1}, module {r['modules'][i]}", detail=det, jam_site=None,
                           jam_pos_mm=None))
    # frame the tray and the funnel: everything the pills pass through, plus a margin
    pts = np.array([p[:3] for f in r["frames"] for p in f[2] if p], float)
    lo, hi = pts.min(0) - 25, pts.max(0) + 25
    c = (lo + hi) / 2
    c[2] = lo[2] + 0.4 * (hi[2] - lo[2])   # a little low: the tray is where the dose ends up
    s = float(np.linalg.norm(hi - lo))
    view = dict(target=np.round(c, 1).tolist(),
                eye=np.round(c + np.array([1.05, -1.25, 0.55]) * s * 0.72, 1).tolist())
    label = D.PILLS[kit].label
    data = dict(
        variant="funnel_v6_fence_dose", variant_name=VARIANT_NAME, pill=kit, pill_label=label, seed=seed,
        fill=n, mu_part=r["mu_part"], mu_pill=r["mu_pill"], passed=r["outcome"] == "ok", leak=0,
        sim_unstable=int(r["outcome"] == "unstable"),
        meta=[["Pill", label], ["Seed", seed], ["Pills in the dose", n],
              ["Modules, in order", ", ".join(str(m) for m in r["modules"])],
              ["Friction pill–part", r["mu_part"]], ["Friction pill–pill", r["mu_pill"]],
              ["Dose result", "pass" if r["outcome"] == "ok" else f"fail: {r['outcome']}"]],
        cycles=cycles, joint=dict(type="hinge", axis=[0, 0, 1], pos=[0, 0, 0], crank_r=None),
        parts=display_parts(kit), pill_mesh=meshes[0], pill_meshes=meshes, view=view, frames=r["frames"])
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / f"dose_{kit}_{seed}.json"
    path.write_text(json.dumps(data, separators=(",", ":")))
    print(f"{path.relative_to(ROOT)}: {r['outcome']} {r['where'] or ''} "
          f"({len(r['frames'])} frames, {path.stat().st_size / 1e6:.2f} MB)", flush=True)
    return dict(file=path.name, variant=VARIANT, pill=kit, seed=seed, outcomes=[c["outcome"] for c in cycles],
                jam_site=None)


def dose_table():
    rows = []
    for f in sorted(RESULTS.glob("*.json")):
        d = json.loads(f.read_text())
        s = d["summary"]
        fails = [dict(seed=t["seed"], outcome=t["outcome"],
                      where=t["where"] and ", ".join(PLACE.get(w.strip(), w.strip()) for w in t["where"].split(",")))
                 for t in d["trials"] if t["outcome"] != "ok"]
        rows.append(dict(pill=f.stem, label=D.PILLS[f.stem].label, doses=s["trials"],
                         passed=s["outcomes"].get("ok", 0), failures=fails))
    (OUT / "doses.json").write_text(json.dumps(dict(source=str(RESULTS.relative_to(ROOT)), rows=rows), indent=1))


def main(argv):
    idx_path = OUT / "index.json"
    items = json.loads(idx_path.read_text()) if idx_path.exists() else []
    for a in argv:
        kit, seed = a.split(":")
        it = record(kit, int(seed))
        items = [x for x in items if x["file"] != it["file"]]
        items.insert(sum(1 for x in items if x["file"].startswith("dose_")), it)
    idx_path.write_text(json.dumps(items, indent=1))
    dose_table()


if __name__ == "__main__":
    main(sys.argv[1:] or ["sjw_nh:5000", "iron_nm70:5000", "sambucol_s70:5000", "sjw_nh:5025"])
