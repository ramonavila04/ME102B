# St John's Wort, vertical canister (fits the V7 body)

Print these two with the no-hub disc and the back plate from the folder above
(`01_disc_sjw_NO_HUB_back_face_down.stl`, `02_backplate_sjw_6383K213_OPAQUE_front_face_down.stl`).

| File | On the bed | Notes |
| --- | --- | --- |
| `03v_stub_sjw_insert_columns_flange_down.stl` | as saved | 2 × M3 × 12 into the back plate; heat-set inserts in its 2 columns |
| `04v_canister_sjw_FLIP_open_top_down.stl` | **turn over**: open top on the bed | 2 × M3 × 10 through the ears into the stub's inserts |

Assembly as for the Sambucol module (`print/overnight_2026-11-30/ASSEMBLY.md`). Check: the disc face is
about **4.6 mm** above the back plate. Module check (`verify_module.py sjw_nh`): passes.

Simulated: 12 capsules 51 / 51 doses, 30 capsules 36 / 36, 200-trial campaign 567 / 570 (no doubles, no
jams; 3 misses with the last 2 capsules left). Firmware: `PLATFORMIO_BUILD_FLAGS=-DMECH_PILL_SJW pio run -e motion`.
STEP files in `step/`.
