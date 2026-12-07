#!/usr/bin/env python3
"""Drops through the round funnel (cad/variants/v2_v7_module/funnel_v6.py) and where to put its beam break.

    python -m sim.v7_funnel_beam record results/v7_funnel_beam iron_nm70,sambucol_s70,sjw_nh 80
    python -m sim.v7_funnel_beam score  results/v7_funnel_beam [s list] [h list]

record: sim.v7_drop's scene with the funnel and the pill cup in place of the V7 funnel. Each trial
(seeded as sim.v7_drop: module, pill size, friction, tilt, spin, disc speed) saves the pill's pose
every step once it is in the front half (y < −40), and its hull.
score: a beam across the 26 mm tube, s up the floor from the lip and h above the floor, is blocked
while it crosses the pill's hull. Each drop is scored with the prototype firmware's rules
(Beam.h: a passage is blocked 1..350 ms then clear >= 5 ms; a gap < 5 ms inside = glitch) and with
the recommended change (150 ms hold-off, 1 s max block), and checked to end in the cup.
"""
from __future__ import annotations

import glob
import math
import multiprocessing as mp
import os
import sys

import numpy as np

os.environ.setdefault("CHUTE_DIR", "funnel_v6")
os.environ.setdefault("CHUTE_PARTS", "funnel")
FL = math.radians(37.0)
LIP_Y, LIP_Z, W = -116.0, -119.0, 26.0


def _one(a):
    import mujoco
    import sim.v7_drop as D
    from sim import engine as E
    out, kit, seed = a
    rng = np.random.default_rng(seed)
    k = int(rng.integers(0, 6))
    pill = D.PILLS[kit].sample(rng)
    mu_part, mu_pill = rng.uniform(0.2, 0.6), rng.uniform(0.2, 0.6)
    tilt, spin, az = rng.uniform(0, 20), rng.uniform(0, 360), rng.uniform(0, 360)
    v_tan = rng.uniform(0, 65)
    model = D.build(kit, pill, mu_part, mu_pill)
    data = mujoco.MjData(model)
    pos, R_p, v = D.release_state(kit, k, pill, tilt, spin, az, v_tan)
    jq = model.jnt_qposadr[model.joint("pill").id]
    jd = model.jnt_dofadr[model.joint("pill").id]
    pid = model.body("pill").id
    data.qpos[jq:jq + 3] = pos * E.MM
    data.qpos[jq + 3:jq + 7] = D._quat_from_matrix(R_p)
    data.qvel[jd:jd + 3] = v * E.MM
    mujoco.mj_forward(model, data)
    T, P, Rm, rest = [], [], [], None
    t_max = 2.5 if D.USE_CUP else 4.0     # no cup: allow the pill to settle on the bare tray
    at_rest = False
    while data.time < t_max:
        mujoco.mj_step(model, data)
        p = data.xpos[pid] / E.MM
        if p[1] < -40:
            T.append(data.time); P.append(p.copy()); Rm.append(data.xmat[pid].reshape(3, 3).copy())
        sp = np.linalg.norm(data.qvel[jd:jd + 3]) / E.MM
        if sp < D.REST_SPEED and data.time > 0.2:
            rest = data.time if rest is None else rest
            if data.time - rest > 0.3:
                at_rest = True
                break
        else:
            rest = None
    touch = sorted({(mujoco.mj_id2name(model, mujoco.mjtObj.mjOBJ_GEOM,
                                       c.geom2 if model.geom_bodyid[c.geom1] == pid else c.geom1) or "?").split("__")[0]
                    for c in data.contact[:data.ncon]})
    np.savez_compressed(f"{out}/{kit}_{seed}.npz", t=np.array(T), p=np.array(P), R=np.array(Rm),
                        dims=[pill.length, pill.width, pill.thickness], module=k + 1, mu=[mu_part, mu_pill],
                        at_rest=at_rest, touch=np.array(touch), cup=D.USE_CUP)
    np.save(f"{out}/{kit}_{seed}_mesh.npy", np.asarray(pill.mesh(16).vertices))
    return kit, seed, len(T)


def record(out, kits, n, workers=4):
    import sim.v7_drop as D
    D.USE_CHUTE = True
    os.makedirs(out, exist_ok=True)
    for kit in kits:
        D.scene_pieces(kit)          # build the decomposition cache once, before forking
    jobs = [(out, k, 7000 + i) for k in kits for i in range(n)]
    with mp.get_context("fork").Pool(workers) as pool:
        for i, r in enumerate(pool.imap_unordered(_one, jobs), 1):
            if i % 20 == 0:
                print(i, r, flush=True)


def beam(s, h):
    y = LIP_Y + s * math.cos(FL) - h * math.sin(FL)
    z = LIP_Z + s * math.sin(FL) + h * math.cos(FL)
    return np.array([-W / 2, y, z]), np.array([W / 2, y, z])


def blocked(tr, hull_eq, a, b):
    """Per step: does segment a-b cross the pill's convex hull?"""
    P, R = tr["p"], tr["R"]
    A = np.einsum("nji,nj->ni", R, a - P)
    B = np.einsum("nji,nj->ni", R, b - P)
    n, d = hull_eq[:, :3], hull_eq[:, 3]
    na, nb = A @ n.T + d, B @ n.T + d
    den = nb - na
    with np.errstate(divide="ignore", invalid="ignore"):
        t = -na / den
    lo = np.maximum(0.0, np.where(den < 0, t, -np.inf).max(1))
    hi = np.minimum(1.0, np.where(den > 0, t, np.inf).min(1))
    return (lo < hi) & ~((den == 0) & (na > 0)).any(1)


def judge(t, blk, max_b, rearm, merge):
    if not blk.any():
        return "miss"
    idx = np.flatnonzero(np.diff(np.r_[0, blk.astype(int), 0]))
    iv = [(t[idx[i]], t[min(idx[i + 1], len(t) - 1)]) for i in range(0, len(idx), 2)]
    gaps = [iv[i + 1][0] - iv[i][1] for i in range(len(iv) - 1)]
    if merge:
        iv = [(iv[0][0], iv[-1][1])] if all(g < rearm for g in gaps) else iv
    elif any(g < rearm for g in gaps):
        return "glitch"
    if len(iv) > 1:
        return "double"
    dur = iv[0][1] - iv[0][0]
    return "short" if dur < 1e-3 else ("stuck" if dur >= max_b else "ok")


def score(d, s_list, h_list):
    from scipy.spatial import ConvexHull
    res, end, rest_xy, nocup = {}, {}, {}, False
    for f in sorted(glob.glob(f"{d}/*.npz")):
        kit = os.path.basename(f).rsplit("_", 1)[0]
        tr = np.load(f)
        pe = tr["p"][-1] if len(tr["t"]) else np.zeros(3)
        if "cup" in tr and not bool(tr["cup"]):
            nocup = True
            if len(tr["t"]):
                rest_xy.setdefault(kit, []).append(pe[:2])
            # 7 Dec, no cup: at rest on the scale's tray and touching nothing else (a pill leaning on
            # the funnel would take weight off the load cell)
            touch = [str(x) for x in tr["touch"]]
            ok_end = bool(len(tr["t"]) and tr["at_rest"] and touch and all(x.startswith("Weighing") for x in touch))
            why = f"at rest {bool(tr['at_rest'])}, touching {touch}"
        else:
            ok_end = bool(len(tr["t"]) and -143 < pe[1] < -114.5 and pe[2] < -110 and abs(pe[0]) < 25)
            why = ""
        end.setdefault(kit, []).append(ok_end or f"{os.path.basename(f)} ends at {np.round(pe, 1).tolist()} {why}")
        if not len(tr["t"]):
            continue
        eq = ConvexHull(np.load(f[:-4] + "_mesh.npy")).equations
        for s in s_list:
            for h in h_list:
                bl = blocked(tr, eq, *beam(s, h))
                r = res.setdefault((s, h, kit), {"as is": {}, "hold-off": {}})
                for key, args in (("as is", (0.35, 5e-3, False)), ("hold-off", (1.0, 0.15, True))):
                    o = judge(tr["t"], bl, *args)
                    r[key][o] = r[key].get(o, 0) + 1
    kits = sorted(end)
    print("ends at rest on the scale only:" if nocup else "ends in the cup:", ", ".join(f"{k} {sum(v is True for v in end[k])}/{len(end[k])}" for k in kits))
    for k in kits:
        for v in end[k]:
            if v is not True:
                print("  ", v)
    for k in sorted(rest_xy):
        a = np.array(rest_xy[k])
        print(f"   {k} rests at x {a[:, 0].min():.0f}..{a[:, 0].max():.0f}, y {a[:, 1].min():.0f}..{a[:, 1].max():.0f}"
              f" (median {np.median(a[:, 0]):.0f}, {np.median(a[:, 1]):.0f})")
    print("beam | " + " | ".join(f"{k} (as is / hold-off)" for k in kits))
    for s in s_list:
        for h in h_list:
            row = []
            for k in kits:
                r = res[(s, h, k)]
                n = sum(r["as is"].values())
                fmt = lambda c: f"{c.get('ok', 0)}/{n}" + "".join(f" {o} {m}" for o, m in c.items() if o != "ok")
                row.append(f"{fmt(r['as is'])} / {fmt(r['hold-off'])}")
            print(f"s {s:g} h {h:g} | " + " | ".join(row))


if __name__ == "__main__":
    if sys.argv[1] == "record":
        record(sys.argv[2], sys.argv[3].split(","), int(sys.argv[4]), int(os.environ.get("WORKERS", "4")))
    else:
        sl = [float(v) for v in (sys.argv[3] if len(sys.argv) > 3 else "32,34,36,38,40,44").split(",")]
        hl = [float(v) for v in (sys.argv[4] if len(sys.argv) > 4 else "2.5,3,3.5").split(",")]
        score(sys.argv[2], sl, hl)
