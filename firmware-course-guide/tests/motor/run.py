"""Compile and run the real motor sketch with a simulated encoder, UART and timer."""
from pathlib import Path
import subprocess, sys, tempfile
here=Path(__file__).resolve().parent
firmware=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else here.parent.parent/'Motor_Feather_V2'
if not (firmware/'Motor_Feather_V2.ino').is_file():
    sys.exit('Pass the Motor_Feather_V2 sketch directory as the first argument.')
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/'motor'
    subprocess.run(['c++','-std=c++17','-I'+str(here),'-I'+str(firmware),str(here/'check.cpp'),'-o',str(exe)],check=True)
    cases='oldpeer powersupply badfirst bench jog stall loss stop overshoot regress partial-second replay-after-stop skip wrong-wheel skipjob repeated four wrap fifth late fresh coast'.split()
    cases += ('demo-eight demo-ninth demo-next-piece demo-coast demo-skipped demo-switch demo-badfirst '
              'demo-disabled demo-time-wrap demo-park demo-timer-moving demo-isr-cutoff demo-link demo-stop '
              'demo-stall demo-replay').split()
    for case in cases:
        subprocess.run([str(exe),case],check=True)
    print(f'{len(cases)} motor cases passed')
