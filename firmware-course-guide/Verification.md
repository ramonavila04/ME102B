# Verification for the December 2 course handoff

The packaged sources come from the archived two-board double-drop release. A file-by-file comparison confirmed that the only changes in the thirteen production files are explanatory comments. Both copies of the board communication header match byte for byte. No firmware was installed for this handoff and no serial command or motor movement was requested.

| Check run on the annotated package | Result |
| --- | --- |
| Micro-USB display firmware, Arduino-ESP32 3.3.11, `esp32:esp32:featheresp32` | Compiled and linked. Sketch 410,942 bytes. Global variables 66,344 bytes. |
| USB-C motor firmware, Arduino-ESP32 3.3.11, `esp32:esp32:adafruit_feather_esp32_v2` | Compiled and linked. Sketch 319,417 bytes. Global variables 23,796 bytes. |
| Default beam-only prototype | 160/160 simulated scenarios passed |
| Optional demo policy | 150/150 simulated scenarios passed |
| Optional scale-restored mode | 135/135 simulated scenarios passed |
| Motor controller | 38/38 simulated scenarios passed |

The 445 display scenarios include runs of common cases under different build settings. Together with the 38 motor checks, they make 483 scenario runs. The display suite exercises menu navigation, Back, due schedules, retries, two distinct crossings in the same move, overfill, and pickup. The motor suite exercises encoder feedback, finite moves, command replay, stalls, link loss and retry limits. The [archived results](Simulation%20results.txt) describe the earlier installation. The table above records the new build and test runs for this release.

The PDF contains the full project-owned firmware source and a separate course guide. Its source line numbers refer to the annotated release in this folder. All 13 source listings were checked against their code files. External Arduino libraries and the host test harness are outside the PDF listing. The companion tests are available in this folder.

These checks do not measure actual wheel angle, gearbox backlash or coupler slip, pill counts, beam alignment, load-cell accuracy, or physical jam recovery. A motor-side encoder measures shaft movement. It cannot prove that the dispensing wheel followed. The optical beam cannot distinguish touching pieces without a clear interval. The course prototype is for supervised use with inert pieces.
