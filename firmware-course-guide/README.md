# ME 102B pill dispenser · firmware and lab guide

This is the December 2, 2026 course handoff for the two-board prototype. Start with the [illustrated code guide and complete source listing (PDF)](Firmware_and_Lab_Guide.pdf), or open the Arduino sketches below. All 13 project firmware files are included. The project-specific comments added for this handoff leave the executable source unchanged from the archived double-drop release.

| Board | Main Arduino sketch | Responsibility |
| --- | --- | --- |
| Original HUZZAH32 Feather, micro-USB | [Display_HUZZAH32.ino](Display_HUZZAH32/Display_HUZZAH32.ino#L1542) | Buttons, knob, menus, RTC schedules, beam counts, pickup, alarms and optional scale diagnostics |
| Feather ESP32 V2, USB-C | [Motor_Feather_V2.ino](Motor_Feather_V2/Motor_Feather_V2.ino#L982) | Receives motion requests, drives the TB6612, tracks the quadrature encoder, enforces travel limits and reports motor status |

Only canister 1 is enabled in the supplied configuration. The motor reports that a move finished. The display separately decides how many pieces passed the beam. A slipping coupler can let the motor encoder move while the wheel stands still. Two touching pieces can look like a single crossing. Use inert pieces for the class demonstration.

## Where to look during a code review

| Question | Location in the actual firmware | Course connection |
| --- | --- | --- |
| How are states switched? | [Display loop and switch](Display_HUZZAH32/Display_HUZZAH32.ino#L1542) dispatch the current state. [Settled-drop service](Display_HUZZAH32/DispenseCycle.ino#L416) applies a result. The [motor loop](Motor_Feather_V2/Motor_Feather_V2.ino#L982) dispatches its own phases. | Lab 8, Event-Driven Programming II, pp. 3–5 |
| What is an event checker versus a service? | [checkSchedule](Display_HUZZAH32/Display_HUZZAH32.ino#L558) identifies what is due. [serviceSchedule](Display_HUZZAH32/Display_HUZZAH32.ino#L600) handles it, taking Back into account. [checkSettledDrop](Display_HUZZAH32/DispenseCycle.ino#L396) classifies the optical result before the service acts on it. | Lab 7, Event-Driven Programming I, pp. 2–5. P4 Deliverable 4, p. 2 |
| How does the encoder measure motion? | [onEncoder](Motor_Feather_V2/Motor_Feather_V2.ino#L227) reads both channel levels on an edge and compares the new A/B state with the previous state. The transition table gives a signed increment. Shaft counts and gearing determine the target wheel angle. | Lab 2, DC Motor Setup, §2.1 |
| How is motor power controlled? | [startDrive](Motor_Feather_V2/Motor_Feather_V2.ino#L378) sets the direction, motor channel and travel target. [onTimer](Motor_Feather_V2/Motor_Feather_V2.ino#L259) decides whether to enable a PWM slot. [servicePositionState](Motor_Feather_V2/Motor_Feather_V2.ino#L800) handles the progress and stop checks. | Lab 2, §1.3 and §2.2. Lab 5, Motor Feedback Control I, §2.3 |
| Does the project implement PI? | **No.** On a normal canister-1 move, the timer adds desired progress and encoder edges account for actual travel. Positive tracking lag enables bounded PWM slots. There are no separately weighted proportional and integral error terms. The full-speed ROCK2 bench motion has a separate full-drive portion. | Compare Lab 6, Motor Feedback Control II, §§1.2–1.4 |
| Which work is interrupt-driven? | The [beam GPIO interrupt](Display_HUZZAH32/Beam.cpp#L72) timestamps transitions. The [encoder GPIO interrupt](Motor_Feather_V2/Motor_Feather_V2.ino#L227) counts motion. The [periodic motor interrupt](Motor_Feather_V2/Motor_Feather_V2.ino#L259) runs every 125 µs, giving eight slots per 1 kHz PWM cycle. Buttons and schedules are polled. The [display transport task](Display_HUZZAH32/Hardware.cpp#L107) runs independently of the UI and is an ordinary task. | Labs 2 and 7 |

## Follow a three-piece delivery

1. A saved RTC schedule or the **Dispense now** menu requests a canister and quantity. The default class build uses the beam and does not require a tare. Calibration pauses schedules.
2. The display requests one 30° move. The motor board closes its feedback loop on shaft movement. The display continues observing crossings during travel and for about two seconds after settling.
3. If two separate clean crossings occur on the first move, [creditPassages](Display_HUZZAH32/DispenseCycle.ino#L313) credits both to that canister. Only one remains. If two cross with just one remaining, **EXTRA PIECE** holds the delivery for inspection. More than two, a late crossing, or an ambiguous signal also require inspection.
4. A clean miss can cause another move. Each requested piece is limited to eight moves in the default inert demo. A jam, lost board link, timeout, or Back can end the run earlier. The pickup screen follows completion. The scale remains available for separate diagnostics.

## Open, compile and check

Keep each sketch's tabs and headers together. In Arduino IDE, open the main file named after its folder. Select **Adafruit ESP32 Feather** for the micro-USB sketch and **Adafruit Feather ESP32 V2** for the USB-C sketch. Compilation and the simulations run with motor power off and no USB device attached.

The handoff was built with Arduino-ESP32 **3.3.11**, Adafruit GFX Library **1.13.0**, Adafruit ILI9341 **1.7.0**, Adafruit BusIO **1.17.4**, and RTClib **2.1.4**. These external dependencies are separate from the team-authored code. The HX711 is read by the project firmware. No separate HX711 or encoder library is needed for this build.

From this folder, with Python 3, a C++17 compiler and the Adafruit GFX Arduino library installed, run the host checks:

```sh
python3 tests/run.py
python3 tests/motor/run.py
```

If GFX is installed outside the usual Arduino sketchbook location, pass its directory as the second argument, for example `python3 tests/run.py Display_HUZZAH32 "/path/to/Adafruit_GFX_Library"`. The tests exercise the actual firmware with simulated sensors, timers, storage and board messages. See [verification results](Verification.md) for what was and was not tested. The [bench guide](Bench%20guide.txt) covers a separate supervised physical test.

## Where to make changes

- [MotorSettings.h](Motor_Feather_V2/MotorSettings.h) holds wheel geometry, direction, enable flags, speeds and stall settings.
- [DisplaySettings.h](Display_HUZZAH32/DisplaySettings.h) holds menu timing, schedule increments, reminder timing and optional scale modes.
- [Beam.h](Display_HUZZAH32/Beam.h) holds the beam GPIO, accepted pulse widths and clear interval.
- [Transport.h](Motor_Feather_V2/Transport.h) holds shared motion commands and limits, including the 30° dispense increment. The manual STEP is a separate 60° bench command. Keep the two boards' copies of this header identical.
- [Calibration.ino](Display_HUZZAH32/Calibration.ino) holds the physical test menu. [Hardware.cpp](Display_HUZZAH32/Hardware.cpp) handles the RTC, optional HX711 and the board link. [BufferedDisplay.h](Display_HUZZAH32/BufferedDisplay.h) transfers changed portions of the screen.
