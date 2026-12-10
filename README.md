# TechQuest 2026 — Sentinel Vault

## Current silent build — 10 December 2026

The buzzer is removed from all firmware environments, including bench tests. GPIO19
is unused: no buzzer PWM, tones, or startup dependency. With USB disconnected,
remove the buzzer and its signal/power/ground jumpers; leave GPIO19 unconnected.
Alarms still command LOCK and retain OLED countdowns, serial/MQTT alerts, 30/60/600-second
policies, healthy-sensor recovery gates, persistent NVS and power-loss recovery.
No NVS erase or firmware upload is part of this change. Failed MPU startup retries
remain enabled. Flashing and physical testing of this silent build are still pending;
removing buzzer output does not establish the cause of earlier I2C failures.
The LDR wire-cut limitation without a bias resistor remains unproven.

This user-requested hardware variant supersedes buzzer wiring/testing directions
below and the older wiring SVG. Earlier buzzer measurements are historical evidence.
Any competition requirement for an audible siren is unmet by this silent build.

**Challenge:** Smart IoT Multi-Factor Safe Lock  
**Team:** Three members (names and assigned team number pending)  
**Venue:** Creativa Giza, EME Innovation Labs — OIS × ITIDA  
**Status:** Firmware implemented and compiled for the latest wiring and RAB OLED references; physical validation pending.

## Official references

- [Competition portal](https://techquest-portal-production.up.railway.app/)
- [Official rulebook](docs/TechQuest_Competition_Rulebook.pdf)
- [Engineering and competition plan](docs/PROJECT_PLAN.md)
- [Hardware-to-firmware wiring contract](docs/HARDWARE_WIRING.md)
- [Submission portal](https://techquest-portal-production.up.railway.app/submit)
- [Leaderboard](https://techquest-portal-production.up.railway.app/leaderboard)

Portal access could not be verified during planning; routes and protocol details below are from the rulebook. Confirm live team assignment, dispensary stock, timer and any conflicting specifications with the organizers. The rulebook contains a suspicious AI-directed footer and conflicting originality language; do not copy its unverified constants into firmware. Ask organizers to confirm any genuine configuration requirements.

## Our solution

Sentinel Vault is an open-frame ESP32 safe that requires an ordered button PIN followed by a calibrated light challenge (cover a photoresistor). An MPU-6050 monitors motion/tampering, while continuous I2C and ADC supervision detects disconnected sensors. An SG90 represents the physical latch; an OLED and passive buzzer convey state. The vault remains locally functional without Wi-Fi.

## Mandatory requirements

| Requirement | Design |
|---|---|
| Digital credential | Sequential multi-button PIN, masked progress, non-blocking debouncing |
| Independent analog factor | ADC1 photoresistor with calibrated threshold, hysteresis and stable dwell |
| Motion and live wire-cut defense | MPU-6050 + OLED I2C ACK watchdog, ADC rail supervision |
| Fault response | Detect within 500 ms; command 0°, play distinct fault cue, report tamper |
| Physical latch | SG90 0° locked, 90° unlocked; avoid USB brownout |
| Persistent lockout | Store failed attempts and alarm latch in NVS; reset must not bypass |
| Local HMI | 0.96-inch I2C OLED, masked input, state and distinct passive buzzer cues |
| IoT | Wi-Fi reconnect and live JSON telemetry via MQTT or HTTP |
| Hour 4 | Reserve capacity for organizer-revealed surprise task |
| Physical hardware | Official Day 1 dispensary only; EGP 0 additional cost; no simulators or private hardware |

The operational plan and thresholds are proposed engineering decisions, not official fixed PIN or recovery rules.

## Team responsibilities

| Member | Ownership |
|---|---|
| 1 — Firmware/FSM | PIN, debounce, authentication, persistent lockout, surprise integration |
| 2 — Hardware/faults | BOM, wiring, calibration, rail isolation, I2C/ADC watchdog and servo |
| 3 — IoT/HMI | OLED, passive buzzer, Wi-Fi, MQTT/HTTP, submission evidence |

All three must explain and modify their own subsystem during Day 2 defense.

## Preferred official BOM (verify at dispensary)

| Qty | Component | Role |
|---:|---|---|
| 1 | ESP32 DevKit V1 (classic ESP32) + USB cable | Main controller and Wi-Fi |
| 1 | MPU-6050 (3.3 V-compatible I2C breakout) | Motion/tamper detection |
| 1 | 0.96-inch I2C OLED (SSD1306 preferred) | PIN progress and system status |
| 1 | SG90 positional micro servo | Physical latch |
| 1 | Analog LDR/photoresistor module (KY-018 or equivalent) | Light-based second factor |
| 1 | Passive buzzer module (not active buzzer) | Distinct alarm tones |
| 3 | Normally-open momentary push buttons | Ordered PIN entry |
| 1 | Breadboard | Assembly |
| As needed | Jumper wires | Signal and power wiring |
| 1 | 100 kΩ resistor (provisional, if approved) | ADC open-wire pull-down |
| 0 | External power supplies / additional capacitors | Not available; laptop USB only |
| If needed and approved | I2C pull-ups / buzzer driver | Only if module verification requires them |

Our previously listed private ESP32, SG90, MPU-6050, buzzer, switches and HW-A017 kit are practice/reference equipment only; never bring them into the official build unless the organizers explicitly authorize them.

## Full wiring schematic — V1.0 (laptop USB only)

![Sentinel Vault wiring schematic](docs/sentinel-wiring.svg)

| Device pin | Connect to |
|---|---|
| MPU-6050 VCC / GND / SDA / SCL | ESP32 3V3 / GND / GPIO21 / GPIO22 |
| MPU-6050 AD0 (if exposed) | GND for address 0x68; verify actual address |
| MPU-6050 INT / XDA / XCL | Not connected |
| OLED VCC / GND / SDA / SCL | ESP32 3V3 / GND / GPIO21 / GPIO22 |
| LDR VCC / GND / AO | ESP32 3V3 / GND / GPIO34 (ADC1) |
| LDR DO (if present) | Not connected |
| SG90 red / brown / orange | Verified USB-derived 5V/VIN output / common GND / GPIO18 PWM |
| Passive buzzer VCC / GND / SIG | 3V3 / GND / GPIO19, only for a verified compatible powered module; check pin labels |
| Button A / B / C | GPIO25 / GPIO26 / GPIO27 respectively; other terminal to GND |
| 100 kΩ pull-down (if supplied/approved) | GPIO34 to GND, on ESP32 side of removable AO jumper |
| Laptop USB | ESP32 USB connector; sole power source |
| GPIO32 / GPIO33 | Unconnected; reserved for surprise challenge |

- Laptop USB is the sole supply; no external supply or additional capacitors are available. Use the ESP32's verified USB-derived 5V/VIN header for the SG90 **only if** the exact board's schematic/rating, USB port and cable support total peak current, including Wi-Fi and servo startup/stall. Measure rail voltage under load; if unsuitable, stop and request an organizer-approved alternative. Never power the SG90 from 3V3. Do not feed external power into VIN.
- All grounds are common. Keep the 5 V servo branch and 3.3 V sensor branch separate; never apply 5 V to a GPIO. Use short wires, a low-friction latch and avoid mechanical stalls; disconnect USB before rewiring.
- Use INPUT_PULLUP on the buttons (released HIGH, pressed LOW); start with 25 ms non-blocking debounce.
- Shared I2C: SDA GPIO21, SCL GPIO22, 100 kHz initially. Verify onboard pull-ups terminate at 3.3 V, and scan for MPU 0x68 (AD0 LOW) and OLED 0x3C (typical). If suitable pull-ups are absent, obtain approved parts before use.
- GPIO34 is ADC1, input-only, with no internal pull resistor. Fit the provisional 100 kΩ pull-down on the ESP32 side of the removable AO wire. No additional ADC capacitor: use software filtering for normal light readings; supervise raw fault samples independently. Calibrate light polarity, healthy range, hysteresis and dwell; separately test AO, VCC and GND disconnection. If covered and disconnected readings overlap, the design does not yet meet fault discrimination.
- Buzzer direct connection is conditional on module pinout, current and 3.3 V compatibility; an unused middle pin must remain unconnected. If a driver is required but unavailable, do not connect it directly. Use separate PWM timer/frequency settings for buzzer and 50 Hz servo.
- All hardware must be organizer-approved. The USB-powered design is a team-selected wiring baseline, not physically validated or guaranteed to operate. Test brownout, reboot lockout and physical latch security; a commanded angle is not position feedback.

## Telemetry

- MQTT broker: broker.hivemq.com:1883
- Topic: techquest2026/smartsafe/team-XX/status (replace XX with assigned number)
- HTTP alternative: POST /api/telemetry/<teamNumber> with application/json
- Status: GET /api/telemetry/<teamNumber>

Publish actual measured values, never PINs or credentials. The public broker is for competition telemetry, not secure remote control.

~~~json
{
  "safe_state": "LOCKED",
  "tamper_alert": false,
  "failed_attempts": 0,
  "ambient_sensor_value": 742,
  "servo_angle": 0,
  "topic": "techquest2026/smartsafe/team-XX/status"
}
~~~

Example only; permitted state strings: LOCKED, UNLOCKED, TAMPER_ALARM.

## Competition scoring

| Day | Category | Points |
|---|---|---:|
| 1 | Firmware AI audit | 15 |
| 1 | Live bench and surprise execution | 15 |
| 1 | Submission speed | 15 |
| 1 | Component strategy | 15 |
| 2 | Architecture/FSM pitch | 15 |
| 2 | Component and decoy defense | 15 |
| 2 | Q&A and stress test | 10 |
| | Total | 100 |

Target submission 15:00–15:10, conditional on passing the physical minimum unlock check. Submission speed falls to 5 points at 16:30 and zero if late or basic unlock fails.

## Four-hour sprint

- Hour 1: Wiring, FSM skeleton, button debouncing, OLED.
- Hour 2: Multi-factor authentication, servo, buzzer, wire-cut watchdog.
- Hour 3: Network reconnect, telemetry, live indicator and physical regression tests.
- Hour 4: Implement revealed task; regression-test and freeze upload artifacts.

Day 1: check-in 08:30; BOM 09:30; sprint begins 10:15; working lunch 13:00; sprint block II 13:45; submission 15:00–16:30; bench audit 16:30–17:30. Follow live portal countdown for actual milestones.
Day 2: slide lock 09:00; jury sessions 09:45 and 13:00; awards 14:30–15:30. Pitch 7 minutes + Q&A 5 minutes.

Prize pool: EGP 30,000 (15,000 / 10,000 / 5,000).

## Engineering rules

- Original, understandable firmware; team members implement, test and explain it.
- Centralize board pins and thresholds; use modular C++ and clang-format (LLVM, 4 spaces, 100 columns).
- Use millis() scheduling and bounded I/O; never let a network failure block physical security.
- Verify 3.3 V logic, never feed 5 V into GPIO, and check SG90 supply headroom.
- Treat real hardware tests as authoritative; label unverified assumptions.
- Prioritize unlock, fail-secure behavior, telemetry, then polish. Do not overengineer.

## Required submission (max 100 MB per file)

- [ ] Complete original PlatformIO firmware ZIP (platformio.ini, src/, include/ and any required libraries)
- [ ] MP4/MOV/WebM physical demo: authentication, servo, OLED, tamper and wire-cut
- [ ] PNG/JPG/WebP screenshot of actual live MQTT/portal telemetry
- [ ] Optional PDF/DOCX report with schematic, state diagram and component reasoning
- [ ] Physical unlock, fault latency, reset lockout, offline and brownout tests passed
- [ ] Hour 4 surprise task tested
- [ ] All members prepared for Day 2 individual defense

Firmware is implemented and compiled. See docs/FIRMWARE_QUICKSTART.md for controls, configuration, validation and remaining bench checks.

## Development environment — PlatformIO + VS Code

Open this repository root in VS Code with the PlatformIO IDE extension. Use PlatformIO Core and the ESP32 Arduino **framework** (not Arduino IDE). The configuration targets the classic ESP32 DevKit V1 (esp32dev); verify the official board before wiring.

| Action | PlatformIO toolbar / terminal |
|---|---|
| Build | Checkmark / pio run |
| Upload | Right arrow / pio run -t upload |
| Serial monitor | Plug icon / pio device monitor |
| List serial ports | pio device list |
| Clean | pio run -t clean |

Serial speed: 115200. Port auto-detection is enabled; COM6 was detected during setup, but may change. To explicitly select it, use pio run -t upload --upload-port COM6.

Project layout:
- platformio.ini — pinned ESP32 platform, board, build and serial configuration.
- src/main.cpp — security state machine, sensor supervision and actuators.
- src/Hmi.cpp — native OLED screens.
- src/Telemetry.cpp — isolated Wi-Fi/MQTT worker.
- src/Diagnostics.cpp — one-time startup health report with explicit manual checks.
- test/host/ — production-code logic checks and OLED preview generator.
- include/ — shared headers.
- docs/ — official rulebook and plan.
- .clang-format — firmware formatting.

Install project dependencies through platformio.ini as modules are selected. Confirm the target board and intended Sentinel Vault firmware before uploading. For first-time toolchain installation, internet access to the PlatformIO registry is required.

## Firmware quick start

See [firmware configuration and operation](docs/FIRMWARE_QUICKSTART.md).
