# Pill dispenser firmware · December 1, 2026

These two Arduino sketches work together. Download the folder and keep every tab and header beside its main sketch. Select the board and USB port separately for each upload. Leave the external 12 V motor supply off while uploading and during the hand-drop check.

| Board and role | Open in Arduino IDE | Select in the ESP32 board package |
| --- | --- | --- |
| Micro-USB HUZZAH32 · screen, buttons, knob, RTC, HX711 and shared beam sensor | [Display_HUZZAH32.ino](Display_HUZZAH32/Display_HUZZAH32.ino) | Adafruit ESP32 Feather (`esp32:esp32:featheresp32`) |
| USB-C Feather ESP32 V2 · motor drivers and motion control | [Motor_Feather_V2.ino](Motor_Feather_V2/Motor_Feather_V2.ino) | Adafruit Feather ESP32 V2 (`esp32:esp32:adafruit_feather_esp32_v2`) |

Use the ESP32 Arduino core 3.3.11. In Library Manager install Adafruit GFX Library, Adafruit ILI9341, RTClib and Adafruit BusIO. Each sketch includes its own matching copy of the board-to-board protocol, version 11.

## First bench check

1. Connect both boards over USB. Open the micro-USB display board’s Serial Monitor at 115200 baud with Newline selected. Send `STATUS` to check the connection.
2. In idle Calibration, send `BEAM` **with no number**. It starts a sensor check with the motor off. Wait for the prompt, pass one inert test piece by hand and check that the passage count increases by exactly one.
3. Leave motor power off if the count skips or increments more than once. An earlier hand-drop registered multiple passages from a single piece. Validate the optical setup on the bench before relying on the count. The load cell is available for diagnostics. The beam is the input used for drop detection in this version.

Only motor 1 is enabled in this snapshot. Commands such as `STEP`, `BEAM 1` and `DISPENSE` are motor tests or dispense requests. Use `HELP` to read the current command list.

## Software tests

From this folder, run `python3 tests/run.py` with a C++17 compiler and the Adafruit GFX library installed. If your Arduino libraries live outside the default location, run `python3 tests/run.py Display_HUZZAH32 /path/to/Adafruit_GFX_Library`. The tests simulate the firmware. Optical alignment and single-piece counting still need a physical check.
