"""V7 vertical canister (v2_v7_vertical) with the firmware rocking the disc after every 4 empty
pockets (MECH_ROCK_AFTER = 4) for every kit. Geometry is identical to v2_v7_vertical; only the
drive changes.

Why: with the no-hub capsule disc (sjw_nh), 7 capsules can interlock in the pool at the disc so
that no capsule seats for 16 indexes (seed 1038: a miss on the first dose). The default rock
after 8 empty pockets did not break the lock; rocking after 4 did (dose at index 12)."""
from __future__ import annotations

import importlib.util
from pathlib import Path

_s = importlib.util.spec_from_file_location("v2_v7_vertical_base_r4", Path(__file__).with_name("v2_v7_vertical.py"))
BASE = importlib.util.module_from_spec(_s)
_s.loader.exec_module(BASE)

C = BASE.C
RPM = BASE.RPM
site_namer = getattr(BASE, "site_namer", None)


def spec(pill_id: str) -> dict:
    s = BASE.spec(pill_id)
    s["drive"] = dict(s["drive"], rock_after=4)
    s["name"] = s.get("name", "") + " (rock after 4)"
    return s
