"""Simulate the active display firmware on a host. No serial or GPIO hardware is accessed.
Usage: python3 run.py [sketch_directory] [Adafruit_GFX_library_directory]
Needs a C++17 compiler, Python 3 and the regular Adafruit GFX Arduino library.
GPIO, clock, switches, display, NVS and motor status are fixtures. The application, ISR
state transitions and physical Select sequences are real code under simulation.
These tests do not measure fall speed, sensor polarity, optical coverage, UART framing,
the actual response of a capsule, or motor motion on the physical unit.
"""
from pathlib import Path
import os, subprocess, sys, tempfile
base=Path(__file__).resolve().parent
default_src=base.parent.parent/'2026-11-24-integrated-calibration/Display_HUZZAH32'
if (base.parent/'Display_HUZZAH32').is_dir(): default_src=base.parent/'Display_HUZZAH32'
src=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else default_src
gfx=Path(sys.argv[2]).resolve() if len(sys.argv)>2 else Path.home()/'Documents/Arduino/libraries/Adafruit_GFX_Library'
cases="""pulse-serial pulse-boundaries pulse-proof pulse-interleaved pulse-boot-blocked pulse-in-motion live-idle live-short live-backpressure passive no-proof proof-blocked proof-glitch proof-timeout proof-stop proof before-arm no-link inspection held-back blocked-before unconfigured before-select cancel-prompt back-prompt lost jam stale stop-moving back-moving stuck glitch extra-during abort-wait lost-wait no-drop after-deadline one us-wrap extra-check extra-review extra-pickup two late-review-block dwell bad-input dispense-alias delta-alias proof-pause bowl-expired held-before-bowl storage-fail normal-preflight-no-scale six restore-at-deadline restore-before restore-just-late late-pending fw-version schedule-single schedule-back schedule-unarmed schedule-armed schedule-arm-passage schedule-arm-glitch schedule-arm-occupied schedule-multi same-minute-group same-minute-group-back same-minute-group-extra schedule-reboot-marker multi-no-scale multi-noisy-baseline multi-flat multi-negative multi-noisy multi-disconnected multi-gap multi-before-weight-stop multi-extra-weighing multi-weight-no-beam""".split()
cases += "ui-one ui-two ui-no-proof ui-back ui-menu ui-two-no-scale ui-active-proof".split()
cases += "ui-calibration-round-trip ui-calibration-proof-busy ui-calibration-offline ui-calibration-inspection".split()
cases += """retry-on-second retry-multi retry-stale retry-jam retry-guard-back
retry-guard-stop retry-guard-late retry-guard-raw retry-guard-extra retry-guard-link retry-guard-race
retry-normal-manual retry-normal-scheduled retry-normal-unverified
retry-demo-schedule retry-demo-manual retry-demo-cancel retry-demo-unchanged-knob retry-demo-disable
retry-weight-veto retry-weight-per-item-veto""".split()
cases += "ui-tare-success ui-tare-unstable ui-tare-timeout ui-tare-repeat ui-tare-recover ui-tare-repeat-fails".split()
cases += "ui-tare-double-tap ui-tare-interrupted".split()
cases += "menu-tare-complete menu-tare-timeout menu-tare-back menu-tare-cancel".split()
cases += """eight-calibration-fifth eight-calibration-eighth eight-manual-pass eight-manual-miss
eight-scheduled-pass eight-two-budgets eight-fifth-jam eight-watch-moving eight-watch-checking eight-watch-wrap""".split()
scale_required=set("""two six multi-no-scale multi-noisy-baseline multi-flat multi-negative
multi-noisy multi-disconnected multi-gap multi-before-weight-stop multi-extra-weighing
multi-weight-no-beam ui-two ui-two-no-scale retry-multi retry-weight-veto retry-weight-per-item-veto""".split())
bypass="""inert-single-missing inert-two-missing inert-two-unstable inert-two-unplugged
inert-retry-gain inert-manual-occupied inert-schedule-armed inert-schedule-zero
inert-pickup-held inert-duplicate inert-missed-limit inert-three-in-one-step
inert-stop inert-fault inert-missing-proof normal-multi-missing normal-multi-occupied""".split()
bypass += """auto-menu-saved-two auto-unarmed auto-arm-default-cancel auto-stale-passage
auto-stale-glitch auto-stale-block auto-stale-link auto-back-due auto-miss-limit auto-reboot-pending
auto-extra auto-queued-after-pickup beam-setup-skip-tare beam-setup-stuck-hint beam-setup-timeout-hint""".split()
# The legacy variants stay covered deliberately: older commissioning builds let
# an operator opt in; the shipping inert prototype always uses its beam path.
prototype = """proto-manual proto-manual-noisy proto-manual-cancel proto-manual-miss
proto-clock proto-main proto-view proto-detail proto-after-save proto-edit proto-back
proto-no-proof proto-blocked proto-disabled proto-link-lost proto-wrong-day proto-reboot-pending
proto-unset-clock proto-extra proto-pickup-hold proto-schedule-miss
proto-group-good proto-group-disabled proto-group-late proto-group-back proto-group-noack""".split()
prototype += '''double-cal3 double-manual2 double-setup-over double-manual-over4
double-scheduled6 double-scheduled-last double-repeat-miss double-on-eighth double-group-fit
double-group-over double-pair-glitch double-three double-pair-late double-merged
double-pair-back double-pair-jam double-pair-delayed-loop double-pair-counter-wrap'''.split()
prototype += [f'proto-grid-{day}-{qty}' for day in range(7) for qty in range(1,7)]
# Re-run calibration, motion/beam, timing and watchdog regressions that are
# independent of the changed normal-menu policy on the actual default build.
prototype += [c for c in cases if c not in scale_required and
              (c.startswith(('pulse-', 'live-', 'retry-guard-', 'eight-calibration-', 'eight-watch-')) or
               c in """passive no-proof proof-blocked proof-glitch proof-timeout proof-stop proof before-arm
               no-link inspection held-back blocked-before unconfigured before-select cancel-prompt back-prompt
               lost jam stale stop-moving back-moving stuck glitch extra-during abort-wait lost-wait no-drop
               after-deadline one us-wrap extra-check extra-review extra-pickup late-review-block dwell bad-input
               dispense-alias delta-alias proof-pause bowl-expired held-before-bowl storage-fail restore-at-deadline
               restore-before restore-just-late late-pending fw-version ui-one ui-no-proof ui-back ui-active-proof
               eight-two-budgets eight-fifth-jam""".split())]
with tempfile.TemporaryDirectory(prefix='beam-bench-') as tmp:
    total=0
    for label, flags, scenarios in [
            ('default beam-only prototype',[],prototype),
            ('opt-in demo compatibility',['-DME102B_BEAM_DEMO_DEFAULT=0'],[c for c in cases if c not in scale_required]+bypass),
            ('inert scale restored',['-DME102B_BEAM_DEMO_DEFAULT=0','-DME102B_INERT_USE_SCALE=1'],cases)]:
        exe=Path(tmp)/'beam_tests'
        cmd=[os.environ.get('CXX','c++'),'-std=c++17','-Wno-deprecated-declarations','-DARDUINO=10800',
            *flags,'-O0','-I'+str(base/'stubs'),'-I'+str(gfx),'-I'+str(src),
            str(base/'beam_integration.cpp'),str(gfx/'Adafruit_GFX.cpp'),'-o',str(exe)]
        subprocess.run(cmd,check=True)
        for case in scenarios:
            subprocess.run([str(exe),case],check=True,timeout=15)
        print(f"{label}: {len(scenarios)}/{len(scenarios)} passed",flush=True)
        total+=len(scenarios)
print(f"{total} scenario runs passed across all three build settings.")
