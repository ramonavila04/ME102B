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
cases="""passive no-proof proof-blocked proof-glitch proof-timeout proof-stop proof before-arm no-link inspection held-back blocked-before unconfigured before-select cancel-prompt back-prompt lost jam stale stop-moving back-moving stuck glitch extra-during abort-wait lost-wait no-drop after-deadline one us-wrap extra-check extra-review extra-pickup two late-review-block dwell bad-input dispense-alias delta-alias proof-pause bowl-expired held-before-bowl storage-fail normal-preflight-no-scale six restore-at-deadline restore-before restore-just-late late-pending fw-version""".split()
with tempfile.TemporaryDirectory(prefix='beam-bench-') as tmp:
    exe=Path(tmp)/'beam_tests'
    cmd=[os.environ.get('CXX','c++'),'-std=c++17','-Wno-deprecated-declarations','-DARDUINO=10800','-O0',
        '-I'+str(base/'stubs'),'-I'+str(gfx),'-I'+str(src),str(base/'beam_integration.cpp'),str(gfx/'Adafruit_GFX.cpp'),'-o',str(exe)]
    subprocess.run(cmd,check=True)
    for case in cases:
        subprocess.run([str(exe),case],check=True,timeout=15)
print(f"{len(cases)} of {len(cases)} optical dispensing scenarios passed.")
