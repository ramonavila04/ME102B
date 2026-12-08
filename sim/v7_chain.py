#!/usr/bin/env python3
"""Three V7 modules dispensing a dose: each module's sim chained into the funnel drop.

    python -m sim.v7_chain                 # back-three deck (modules 1, 2, 6), writes the viewer trial
    python -m sim.v7_chain --layout 120    # modules 1, 3, 5, 120° apart

Two sims, joined where the pill leaves the module:

1. **Module** (`sim.engine.run_trial`, the campaign code, variant `v2_v7_vertical`: the vertical
   canister the dispenser is built with). The canister is filled, then the module runs its
   dispense commands as the firmware does: index one pocket, wait, index again until the exit
   test sees a pill. The exit test counts a pill once it has slid out of the end of the duct.
   With record=True the engine saves that pill's full state at that moment (position,
   orientation, linear and angular velocity).
2. **Funnel** (`sim.v7_drop`, the dose sim's scene and physics): funnel v6, the fenced scale
   tray, the V7 enclosure, and the exit regions (disc, back plate with duct, canister; cropped
   as in the dose results) of only the three modules on the deck. Each pill starts there with
   its saved state, mapped from the module frame to the enclosure frame, at the dose time its
   module sim counted it.

The dose runs module by module, as the firmware dispenses one: a module's commands back to
back (the campaign's timing), and the next module starts once every pill so far is at rest on
the tray. Before its first command a module stands still with its canister settled.

What the replay leaves out: the module sims don't see the funnel (nothing comes back up the
duct), and the funnel sim's module discs are fixed at their index position. A pill is handed
over below the disc, at the end of the duct.

Outputs: viewer/trials/chain_<layout>.json (+ index.json entry) and results/v7_chain_<layout>.json.
"""
from __future__ import annotations

import argparse
import importlib
import json
import multiprocessing as mp
import os
import pickle
import sys
import time
from pathlib import Path

os.environ.setdefault("CHUTE_DIR", "funnel_v6")
os.environ.setdefault("CHUTE_PARTS", "funnel")
os.environ["V7_CUP"] = "0"

import mujoco  # noqa: E402
import numpy as np  # noqa: E402
import trimesh  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from sim import v7_drop as D  # noqa: E402
from sim import record_dose_viewer as RV  # noqa: E402
from sim.engine import MM, run_trial  # noqa: E402

D.USE_CHUTE = True
VARIANT = "v2_v7_vertical"
LAYOUTS = {"back3": (0, 1, 5), "120": (0, 2, 4)}     # 0-based positions in D.M.MOD_ANGLES
LAYOUT_NAME = {"back3": "back three (modules 1, 2, 6)", "120": "120° apart (modules 1, 3, 5)"}
KITS = ("sjw_nh", "iron_nm70", "sambucol_s70")        # one pill type per module, in dispensing order
SHORT = {"sjw_nh": "St John's Wort", "iron_nm70": "Nature Made Iron", "sambucol_s70": "Sambucol"}
FILL = 10            # pills in each canister at the start
CMDS = 2             # dispense commands per module
LEAD = 0.4           # s of stillness before the first command
TAIL = 0.6           # s kept after the last pill is at rest
OUT_RESULTS = ROOT / "results"
CACHE = ROOT / "sim" / ".cache"                       # the sims' output, so --recompose redraws without rerunning
X2D = ROOT / "cad" / "variants" / "v2_v7_x2d"
DECKS = {"back3": X2D / "parts" / "deck_x2d_back3.stl", "120": X2D / "laser" / "deck_120_acrylic.step"}


# ------------------------------------------------------------------ 1. module sims
def module_trial(args):
    kit, seed0 = args
    mod = importlib.import_module(f"sim.variants.{VARIANT}")
    for seed in range(seed0, seed0 + 20):
        t = time.time()
        r = run_trial(mod.spec, kit, seed, cycles=CMDS, record=True, fill=FILL)
        ok = r.passed and len(r.exits) == CMDS
        print(f"  module {kit} seed {seed}: {[(c.outcome, c.steps) for c in r.cycles]} "
              f"({time.time() - t:.0f} s){'' if ok else ', next seed'}", flush=True)
        if ok:
            spec = mod.spec(kit)
            return dict(kit=kit, seed=seed, frames=r.frames, exits=r.exits, cmd_t0=r.cmd_t0,
                        samples=r.pill_samples, mu_part=r.mu_part, mu_pill=r.mu_pill,
                        cycles=[dict(outcome=c.outcome, steps=c.steps, duration_s=c.duration_s) for c in r.cycles],
                        parts=[dict(name=p["name"], stl=str(p["stl"]), body=p["body"], tol=p.get("tol", 0.1))
                               for p in spec["parts"]],
                        joint=dict(axis=list(spec["joint"]["axis"]), pos=list(spec["joint"]["pos"])))
    raise RuntimeError(f"no passing module trial for {kit} in 20 seeds from {seed0}")


# ------------------------------------------------------------------ frames
def _rot(k):
    R = D.world_rot_to_enclosure(k)
    q = np.zeros(4)
    mujoco.mju_mat2Quat(q, R.reshape(-1))
    return R, q


def to_enclosure(k, pos_mm, quat=None):
    p = D.module_to_enclosure(D.world_to_module(np.asarray(pos_mm, float)), k)
    if quat is None:
        return p
    q = np.zeros(4)
    mujoco.mju_mulQuat(q, _rot(k)[1], np.asarray(quat, float))
    return p, q


# ------------------------------------------------------------------ 2. funnel sim
def run_drop(mods, seed):
    rng = np.random.default_rng(seed)
    mu_part, mu_pill = rng.uniform(0.2, 0.6), rng.uniform(0.2, 0.6)
    rel = [dict(m=m, e=e, pill=md["samples"][e["pill"]]) for m, md in enumerate(mods) for e in md["exits"]]
    n = len(rel)
    modules = {md["k"]: [(p["name"], Path(p["stl"]), p["tol"]) for p in md["parts"]] for md in mods}
    model = D.build_multi(mods[0]["kit"], [r["pill"] for r in rel], mu_part, mu_pill, modules=modules)
    data = mujoco.MjData(model)
    jq = [model.jnt_qposadr[model.joint(f"pill{i}").id] for i in range(n)]
    jd = [model.jnt_dofadr[model.joint(f"pill{i}").id] for i in range(n)]
    pid = [model.body(f"pill{i}").id for i in range(n)]
    station = {i for i in range(model.ngeom)
               if (mujoco.mj_id2name(model, mujoco.mjtObj.mjOBJ_GEOM, i) or "").startswith("Weighing")}
    pill_geoms = {model.body_geomadr[b_] for b_ in pid}

    def park(i):
        data.qpos[jq[i]:jq[i] + 3] = [0.4 + 0.03 * i, 0, 0.3]
        data.qpos[jq[i] + 3:jq[i] + 7] = [1, 0, 0, 0]
        data.qvel[jd[i]:jd[i] + 6] = 0

    def release(i):
        r, k = rel[i], mods[rel[i]["m"]]["k"]
        p, q = to_enclosure(k, r["e"]["pos_mm"], r["e"]["quat"])
        R = _rot(k)[0]
        data.qpos[jq[i]:jq[i] + 3] = p * MM
        data.qpos[jq[i] + 3:jq[i] + 7] = q
        data.qvel[jd[i]:jd[i] + 3] = R @ np.asarray(r["e"]["v_mm_s"]) * MM
        data.qvel[jd[i] + 3:jd[i] + 6] = r["e"]["w_local"]      # free joint: angular velocity in the body frame

    for i in range(n):
        park(i)
    mujoco.mj_forward(model, data)
    start = [None] * len(mods)
    start[0] = LEAD
    t_rel, t_land = [None] * n, [None] * n
    released = []
    frames, next_frame = [], 0.0
    outcome, where = "ok", None
    m_now, rest_since, t_last = 0, None, None

    def snap():
        nonlocal next_frame
        if data.time >= next_frame:
            frames.append([round(data.time, 4), [
                [round(float(x), 3) for x in data.xpos[pid[j]] / MM] + [round(float(x), 4) for x in data.xquat[pid[j]]]
                if j in released else None for j in range(n)]])
            while next_frame <= data.time:
                next_frame += 1 / 60

    k_step = 0
    while True:
        md = mods[m_now]
        for i in range(n):
            if rel[i]["m"] == m_now and t_rel[i] is None and \
                    data.time >= start[m_now] + rel[i]["e"]["t"] - md["cmd_t0"][0]:
                release(i)
                t_rel[i] = data.time
                released.append(i)
        for j in range(n):
            if j not in released:
                park(j)
        mujoco.mj_step(model, data)
        k_step += 1
        if not np.isfinite(data.qpos).all():
            outcome = "unstable"
            break
        snap()
        if k_step % 10:
            continue
        for c in data.contact[:data.ncon]:
            for a_, b2 in ((c.geom1, c.geom2), (c.geom2, c.geom1)):
                if b2 in station and model.geom_bodyid[a_] in pid:
                    j = pid.index(model.geom_bodyid[a_])
                    if t_land[j] is None:
                        t_land[j] = data.time
        for j in released:
            p = data.xpos[pid[j]] / MM
            if p[2] < -170 or abs(p[0]) > 130 or abs(p[1]) > 180:
                outcome, where = "escaped", f"pill {j + 1}"
        if outcome == "escaped":
            break
        mine = [i for i in range(n) if rel[i]["m"] == m_now]
        mod_end = start[m_now] + md["frames"][-1][0] - md["cmd_t0"][0]
        if any(t_rel[i] is None for i in mine) or data.time < mod_end:
            continue
        t_last = max(t_rel[i] for i in mine)
        sp = max(np.linalg.norm(data.qvel[jd[j]:jd[j] + 3]) / MM for j in released)
        if sp < D.REST_SPEED and data.time - t_last > 0.2:
            rest_since = rest_since if rest_since is not None else data.time
            done = data.time - rest_since >= D.REST_TIME
        else:
            rest_since, done = None, False
        if done or data.time - t_last > D.DOSE_GAP_MAX:
            if m_now + 1 < len(mods):
                m_now += 1
                start[m_now] = data.time
                rest_since = None
            elif data.time - (rest_since or data.time) >= D.REST_TIME + TAIL or data.time - t_last > D.DOSE_GAP_MAX:
                break
    mujoco.mj_forward(model, data)
    touch = [set() for _ in range(n)]
    for c in data.contact[:data.ncon]:
        for a_, b2 in ((c.geom1, c.geom2), (c.geom2, c.geom1)):
            if model.geom_bodyid[a_] in pid and b2 not in station and b2 not in pill_geoms:
                touch[pid.index(model.geom_bodyid[a_])].add(
                    (mujoco.mj_id2name(model, mujoco.mjtObj.mjOBJ_GEOM, b2) or "?").split("__")[0])
    moving = max(np.linalg.norm(data.qvel[jd[j]:jd[j] + 3]) / MM for j in range(n)) >= D.REST_SPEED
    if outcome == "ok" and any(touch):
        outcome, where = "touching", ", ".join(sorted(set().union(*touch)))
    elif outcome == "ok" and (moving or None in t_rel):
        outcome = "moving"
    return dict(outcome=outcome, where=where, mu_part=round(mu_part, 3), mu_pill=round(mu_pill, 3),
                start=start, t_rel=t_rel, t_land=t_land, touching=[sorted(s) for s in touch], rel=rel,
                frames=frames, t_end=round(data.time, 3),
                rest_pos=[[round(float(x), 1) for x in data.xpos[b_] / MM] for b_ in pid])


# ------------------------------------------------------------------ 3. viewer trial
def compose(mods, drop, layout, seed):
    """One replay: module frames (rotor angle, canister pills) on the dose clock, each dispensed
    pill's track continuing with the funnel sim from its hand-over."""
    tracks, meshes = [], []
    for m, md in enumerate(mods):
        for i, s in enumerate(md["samples"]):
            tracks.append((m, i))
            pm = s.mesh(16)
            meshes.append(dict(v=np.round(pm.vertices, 3).reshape(-1).tolist(), f=pm.faces.reshape(-1).tolist()))
    handed = {(r["m"], r["e"]["pill"]): j for j, r in enumerate(drop["rel"])}
    # module sims are sampled at 60 fps on their own clock: interpolate them to the dose clock.
    # A dispensed pill's series ends with its exact state at the hand-over, so the module part of
    # its track runs right up to where the funnel sim takes it.
    mod_t = [np.array([f[0] for f in md["frames"]]) for md in mods]
    mod_q = [np.array([f[1] for f in md["frames"]]) for md in mods]
    series = {}
    for m, md in enumerate(mods):
        ex = {e["pill"]: e for e in md["exits"]}
        for i in range(len(md["samples"])):
            ts, P, Q = [], [], []
            for f in md["frames"]:
                if f[2][i] is not None and (i not in ex or f[0] < ex[i]["t"]):
                    ts.append(f[0]); P.append(f[2][i][:3]); Q.append(f[2][i][3:])
            if i in ex:
                ts.append(ex[i]["t"]); P.append(ex[i]["pos_mm"]); Q.append(ex[i]["quat"])
            series[(m, i)] = (np.array(ts), np.array(P, float), np.array(Q, float))

    def module_pose(m, i, tm):
        ts, P, Q = series[(m, i)]
        if not len(ts):
            return None
        a_ = int(np.clip(np.searchsorted(ts, tm, side="right") - 1, 0, len(ts) - 1))
        b_ = min(a_ + 1, len(ts) - 1)
        w = 0.0 if b_ == a_ else float(np.clip((tm - ts[a_]) / (ts[b_] - ts[a_]), 0, 1))
        q1 = Q[b_] if Q[a_] @ Q[b_] >= 0 else -Q[b_]
        q = (1 - w) * Q[a_] + w * q1
        pe, qe = to_enclosure(mods[m]["k"], (1 - w) * P[a_] + w * P[b_], q / np.linalg.norm(q))
        return [round(float(x), 3) for x in pe] + [round(float(x), 4) for x in qe]

    out = []
    for f in drop["frames"]:
        t = f[0]
        angles, tms = [], []
        for m, md in enumerate(mods):
            t0 = md["cmd_t0"][0]
            tm = t0 if drop["start"][m] is None else min(max(t - drop["start"][m] + t0, t0), mod_t[m][-1])
            tms.append(tm)
            angles.append(round(float(np.interp(tm, mod_t[m], mod_q[m])), 5))
        poses = []
        for m, i in tracks:
            j = handed.get((m, i))
            if j is not None and drop["t_rel"][j] is not None and t >= drop["t_rel"][j]:
                poses.append(f[1][j])
            else:
                poses.append(module_pose(m, i, tms[m]))
        out.append([t, angles, poses])
    # hand-over check: in the frame where a dispensed pill changes sim, its step should match its
    # neighbours' (it is falling, so steps grow steadily); a frame of lag would add up to 10 mm
    T = np.array([f[0] for f in out])
    jumps = []
    for (m, i), j in handed.items():
        tr = tracks.index((m, i))
        kh = int(np.searchsorted(T, drop["t_rel"][j]))
        a3 = np.array([out[k][2][tr][:3] for k in range(kh - 2, kh + 2)])
        st = np.linalg.norm(np.diff(a3, axis=0), axis=1)       # steps into kh-1, kh (the hand-over), kh+1
        jumps.append(float(st[1] - (st[0] + st[2]) / 2))
    parts = RV.display_parts(mods[0]["kit"], with_modules=False)
    parts.append(dict(name="deck", body="ghost", **RV._mesh_json(deck_mesh(layout), 1.5)))
    joints = []
    for m, md in enumerate(mods):
        k = md["k"]
        R = _rot(k)[0]
        joints.append(dict(type="hinge", axis=np.round(R @ np.asarray(md["joint"]["axis"]), 6).tolist(),
                           pos=np.round(to_enclosure(k, md["joint"]["pos"]), 3).tolist(), crank_r=None))
        disc = trimesh.load(next(p["stl"] for p in md["parts"] if p["body"] == "rotor"), force="mesh")
        dv = D.world_to_module(disc.vertices)
        db = np.array([dv.min(0), dv.max(0)])          # the disc's box in the module frame
        disc.vertices = D.module_to_enclosure(dv, k)
        parts.append(dict(name=f"m{k + 1}_disc", body="rotor", joint=m, **RV._mesh_json(disc, 0.6)))
        # the rest of the module as built (stand, motor, gears, back plate, canister): the
        # assembly STL, module frame, less its disc (the same solid as the sim's, drawn turning)
        comps = trimesh.load(X2D / "assembly" / f"module_{md['kit']}.stl", force="mesh").split(only_watertight=False)
        keep = [c for c in comps if np.abs(c.bounds - db).max() > 0.05]
        assert len(keep) == len(comps) - 1, "assembly disc not found"
        rest = trimesh.util.concatenate(keep)
        rest.vertices = D.module_to_enclosure(rest.vertices, k)
        parts.append(dict(name=f"m{k + 1}_module", body="ghost", **RV._mesh_json(rest, 1.2)))
    cycles = []
    for j, r in enumerate(drop["rel"]):
        md = mods[r["m"]]
        c = [ci for ci, t0 in enumerate(md["cmd_t0"]) if t0 <= r["e"]["t"]][-1]
        st = drop["start"][r["m"]] + md["cmd_t0"][c] - md["cmd_t0"][0]
        steps = md["cycles"][c]["steps"]
        touch = drop["touching"][j]
        land = drop["t_land"][j]
        det = (f"{steps} index step{'s' if steps > 1 else ''}; out of the duct {drop['t_rel'][j] - st:.2f} s after the command"
               + (f", on the tray {land - drop['t_rel'][j]:.2f} s later" if land else ""))
        if touch:
            det += "; at rest touching " + ", ".join(RV.PLACE.get(x, x) for x in touch)
        oc = "touching" if touch else ("ok" if drop["outcome"] in ("ok", "touching") else drop["outcome"])
        cycles.append(dict(outcome=oc, count=1, steps=steps, start_s=round(st, 4), duration_s=round(drop["t_rel"][j] - st, 3),
                           label=f"Module {md['k'] + 1}, {SHORT[md['kit']]}, pill {c + 1}", detail=det,
                           jam_site=None, jam_pos_mm=None))
    # frame the modules (to the canister tops) and the tray, seen from the front: the back
    # modules' discs face the middle
    pts = np.concatenate([np.asarray(p["v"]).reshape(-1, 3) for p in parts
                          if p["name"].startswith("m") or p["name"].startswith("Weighing")])
    lo, hi = pts.min(0), pts.max(0)
    c = (lo + hi) / 2
    s = float(np.linalg.norm(hi - lo))
    view = dict(target=np.round(c, 1).tolist(), eye=np.round(c + np.array([0.45, -1.45, 0.6]) * s * 0.86, 1).tolist())
    mods_txt = "; ".join(f"{md['k'] + 1}: {SHORT[md['kit']]}" for md in mods)
    data = dict(
        variant=f"chain_{layout}", variant_name="Three modules dispensing a dose",
        index_variant=f"3 modules dispensing ({LAYOUT_NAME[layout]})",
        pill=" + ".join(SHORT[md["kit"]] for md in mods), pill_label=mods_txt, seed=seed,
        fill=FILL, mu_part=drop["mu_part"], mu_pill=drop["mu_pill"], passed=drop["outcome"] == "ok",
        leak=0, sim_unstable=int(drop["outcome"] == "unstable"),
        meta=[["Deck", LAYOUT_NAME[layout]], ["Modules", mods_txt],
              ["Canisters", f"{FILL} pills each at the start"], ["Dose", f"{CMDS} pills from each module, module by module"],
              ["Module sims", ", ".join(f"{SHORT[md['kit']]} seed {md['seed']}" for md in mods)],
              ["Funnel sim", f"seed {seed}, friction pill–part {drop['mu_part']}, pill–pill {drop['mu_pill']}"],
              ["Dose result", "pass" if drop["outcome"] == "ok" else f"fail: {drop['outcome']} {drop['where'] or ''}"]],
        cycles=cycles, joint=joints[0], joints=joints, parts=parts, pill_mesh=meshes[0], pill_meshes=meshes,
        view=view, frames=out)
    return data, max((abs(x) for x in jumps), default=0.0)


def deck_mesh(layout):
    """The deck the modules stand on, enclosure frame, top face at z 0."""
    f = DECKS[layout]
    if f.suffix == ".step":
        import cadquery as cq
        stl = CACHE / f"{f.stem}.stl"
        if not stl.exists():
            CACHE.mkdir(parents=True, exist_ok=True)
            cq.exporters.export(cq.importers.importStep(str(f)), str(stl), tolerance=0.1, angularTolerance=0.2)
        m = trimesh.load(stl, force="mesh")
        m.apply_translation([0, 0, -m.bounds[1][2]])
        return m
    return trimesh.load(f, force="mesh")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--layout", choices=sorted(LAYOUTS), default="back3")
    ap.add_argument("--seed", type=int, default=1000, help="first module seed, and the funnel sim's seed")
    ap.add_argument("--recompose", action="store_true", help="redraw the replay from the last run's saved sims")
    a = ap.parse_args()
    ks = LAYOUTS[a.layout]
    cache = CACHE / f"v7_chain_{a.layout}_{a.seed}.pkl"
    if a.recompose:
        mods, drop = pickle.loads(cache.read_bytes())
    else:
        print(f"module sims ({VARIANT}, fill {FILL}, {CMDS} commands each):", flush=True)
        with mp.get_context("fork").Pool(len(KITS)) as pool:
            mods = pool.map(module_trial, [(kit, a.seed) for kit in KITS])
        for md, k in zip(mods, ks):
            md["k"] = k
        drop = run_drop(mods, a.seed)
        CACHE.mkdir(parents=True, exist_ok=True)
        cache.write_bytes(pickle.dumps((mods, drop)))
    print(f"funnel sim: {drop['outcome']} {drop['where'] or ''}, {drop['t_end']} s of dose; "
          f"releases {[round(x, 2) for x in drop['t_rel'] if x is not None]}, touching {drop['touching']}", flush=True)
    data, jump = compose(mods, drop, a.layout, a.seed)
    # the hand-over is continuous: the step in the hand-over frame is the mean of the steps
    # either side (a frame of lag would show as up to 10 mm at the duct exit speed)
    print(f"hand-over: largest step off its neighbours' mean {jump:.2f} mm", flush=True)
    assert jump < 2.0, jump
    RV.OUT.mkdir(parents=True, exist_ok=True)
    path = RV.OUT / f"chain_{a.layout}.json"
    path.write_text(json.dumps(data, separators=(",", ":")))
    print(f"{path.relative_to(ROOT)}: {len(data['frames'])} frames, {path.stat().st_size / 1e6:.2f} MB", flush=True)
    res = dict(layout=a.layout, modules=[dict(k=md["k"] + 1, kit=md["kit"], seed=md["seed"], cycles=md["cycles"],
                                              exits=md["exits"]) for md in mods],
               funnel={k: v for k, v in drop.items() if k not in ("frames", "rel")})
    (OUT_RESULTS / f"v7_chain_{a.layout}.json").write_text(json.dumps(res, indent=1, default=float))
    idx_path = RV.OUT / "index.json"
    items = [x for x in json.loads(idx_path.read_text()) if x["file"] != path.name]
    items.insert(0, dict(file=path.name, variant=data["index_variant"], pill=data["pill"], seed=a.seed,
                         outcomes=[c["outcome"] for c in data["cycles"]], jam_site=None))
    idx_path.write_text(json.dumps(items, indent=1))


if __name__ == "__main__":
    main()
