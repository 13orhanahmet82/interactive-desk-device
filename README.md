# DeskBuddy · Interactive Desk Device

A desk indicator for the Arduino Uno R3. Move a book toward the HC-SR04 to change the active LED from green to yellow to red. An optional servo points at the current zone. A passive piezo can signal close range.

**Status** · Software prototype. Host tests use simulated pulses and I/O. Physical measurements and USB communication with an actual Uno still need verification. See [GitHub Actions](https://github.com/13orhanahmet82/interactive-desk-device/actions) for the Uno build status.

[Turkish setup guide and wiring diagram](docs/DeskBuddy_Kurulum.pdf) · [Local dashboard](DeskBuddy.html) · [Test data](tests/jitter.csv)

![Simulated test of a 30 cm boundary with alternating distances. The direct rule switches colour 19 times, the filtered rule stays green.](docs/threshold.png)

## Try it without hardware

Download the project, extract it and open **DeskBuddy.html** locally. Move the slider, select **No echo**, then run **Threshold test**. The test pauses after 20 samples. Export a CSV or drag the slider to resume. No dependencies or network connection are needed for simulation.

## Why two switching points?

A single distance threshold can make a stationary target appear to move between zones. This test begins in green, then alternates 30.5 and 29.5 cm for a total of 20 synthetic readings. We count transitions between successive samples, excluding startup.

| Rule | Colour changes |
| --- | ---: |
| Compare each reading with 30 cm | 19 |
| Median of three, then compare with 30 cm | 17 |
| Median of three with a 1 cm margin on each side | 0 |

The median rejects a single valid spike but still follows this alternating pattern after warm-up. Hysteresis holds the previous zone inside the margin. The margin alone also suffices for this particular sequence. The trade-off is that small movements may leave the LED unchanged. A sustained step across a boundary usually takes two readings to register, adding one sample period compared with direct classification.

## Build the circuit

Use an Uno R3 or compatible **5 V** board, HC-SR04, USB data cable, breadboard, three LEDs, three 330 Ω resistors and jumpers. Disconnect all power before rewiring. The echo pin is a 5 V signal. This wiring is for a 5 V Uno.

| Uno | Connection |
| --- | --- |
| 5V, GND | HC-SR04 VCC, GND respectively |
| D7, D8 | HC-SR04 TRIG, ECHO respectively |
| D2 / D3 / D4 | Each through its own 330 Ω resistor to the green / yellow / red LED anode. Connect each cathode to GND. |
| D6, optional | Low-current passive piezo via 330 Ω, other terminal to GND |
| D9, optional | Position servo signal. Use an appropriately rated external regulated 5 V supply for a 5 V servo. Join grounds. Keep external +5 V off the USB-powered Uno. |

1. Connect the sensor only. Open **SensorTest/SensorTest.ino** in Arduino IDE, choose Arduino Uno and its port, upload, then open Serial Monitor at 9600 baud. A flat book 20 cm away should give a reading near 20 cm.
2. Disconnect power, add LEDs, reconnect and upload **DeskBuddy/DeskBuddy.ino**. Keep **Distance.h** beside it. Hold the book at 40, 20 and 5 cm in turn.
3. For optional outputs change the corresponding define in the sketch to 1 after wiring. Install the Arduino Servo library for USE_SERVO. USE_PIEZO expects a passive piezo element. Do not directly drive an unknown buzzer. Start with the servo unloaded.
4. Close Serial Monitor. In desktop Chrome or Edge, open **DeskBuddy.html**, select **Connect Uno** and choose the serial port. If Web Serial is unavailable on a local file, run the following command in this directory, then open [the local dashboard](http://127.0.0.1:8000/DeskBuddy.html).

```sh
python -m http.server 8000 --bind 127.0.0.1
```

The dashboard reads one-way serial telemetry. It never writes commands to the board. Simulation reimplements the filter in JavaScript. Live mode uses the firmware's decisions directly. The dial shows a target angle, even with no servo attached. Export before starting a new session. The last 6,000 samples fit in the log and only the latest 100 are plotted.

## Decision logic

One 10 µs trigger every 100 ms. The loop can block in pulseIn for up to the configured 30 ms timeout. Distance in cm is approximated by echo duration in µs divided by 58. The filter compares integer pulse widths before rounding the displayed result to millimetres. Display resolution does not establish sensor accuracy.

| First valid sample | LED | Code | Servo target |
| --- | --- | --- | ---: |
| 2 to below 10 cm | Red | N | 150° |
| 10 to below 30 cm | Yellow | M | 90° |
| 30 through 400 cm | Green | F | 30° |
| Timeout or out of range | Onboard L only | X | 90° |

After startup, enter near below 9 cm and leave it at 11 cm or higher. Enter far at 31 cm or higher and leave it below 29 cm. Large jumps may skip the middle zone. An invalid pulse clears the filter immediately and silences the piezo. The next valid sample seeds the median window. The optional piezo emits an 80 ms, 1,800 Hz tone on entering near, repeating about every 400 ms.

Serial example at 9600 baud, one line per sample

```text
DB1,100,1160,200,M
DB1,200,0,0,X
```

Fields in order are protocol, ping timestamp in milliseconds, pulse width in microseconds, filtered distance in millimetres and zone. Zero millimetres is reserved for invalid samples. A CSV export replaces the protocol field with the source, either simulation or serial. Timestamps are relative to startup and may wrap.

## Reproduce the software tests

From the repository root with Bash, g++ (C++11) and Node.js 18 or newer

```sh
bash tests/run.sh
node tests/panel.js
```

The C++ tests compile the actual sketches against small Arduino and Servo test doubles. They cover every valid initial pulse from 116 to 23,200 µs, invalid values, boundary direction, a single spike, recovery, timer rollover, pin commands, piezo cadence and all four optional-output configurations. The script compares a fresh trace with [the committed fixture](tests/jitter.csv). The Node test runs the dashboard script against simulated browser interfaces, checks CSV parity and feeds it fragmented serial messages. Neither test emulates AVR timing, analogue electronics or browser permissions.

For a real board build with Arduino CLI, install the arduino:avr core and compile the two sketches.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr
arduino-cli compile --fqbn arduino:avr:uno SensorTest
arduino-cli compile --fqbn arduino:avr:uno DeskBuddy
```

## Next experiment

Use a ruler and a flat target. Record 10 seconds at each reference distance, then move through 30 cm from each direction. Export the serial CSV. Record the median absolute error, invalid fraction and transitions at rest. Document the sensor orientation and target surface. A wall behind the target can still produce a valid echo. This is a desktop demonstration and should never be used for collision protection.

## Technical references

- [HC-SR04 timing and limits](https://cdn.sparkfun.com/datasheets/Sensors/Proximity/HCSR04.pdf)
- [Arduino Uno R3](https://docs.arduino.cc/hardware/uno-rev3/) and [servo tutorial](https://docs.arduino.cc/tutorials/generic/basic-servo-control/)
- [Web Serial API](https://developer.chrome.com/docs/capabilities/serial)
