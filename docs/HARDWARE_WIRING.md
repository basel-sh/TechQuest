# Hardware wiring contract — Sentinel Vault V1.0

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

Status: team-selected GPIO mapping; physical validation pending. Laptop USB only. No external supply or additional capacitors. This document is the firmware handoff for the root-level PlatformIO project (`esp32dev`, Arduino framework).

![USB-only electrical net schematic](sentinel-wiring.svg)

## Connections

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

## Electrical constraints

- Laptop USB is the sole supply; no external supply or additional capacitors are available. Use the ESP32's verified USB-derived 5V/VIN header for the SG90 **only if** the exact board's schematic/rating, USB port and cable support total peak current, including Wi-Fi and servo startup/stall. Measure rail voltage under load; if unsuitable, stop and request an organizer-approved alternative. Never power the SG90 from 3V3. Do not feed external power into VIN.
- All grounds are common. Keep the 5 V servo branch and 3.3 V sensor branch separate; never apply 5 V to a GPIO. Use short wires, a low-friction latch and avoid mechanical stalls; disconnect USB before rewiring.
- Use INPUT_PULLUP on the buttons (released HIGH, pressed LOW); start with 25 ms non-blocking debounce.
- Shared I2C: SDA GPIO21, SCL GPIO22, 100 kHz initially. Verify onboard pull-ups terminate at 3.3 V, and scan for MPU 0x68 (AD0 LOW) and OLED 0x3C (typical). If suitable pull-ups are absent, obtain approved parts before use.
- GPIO34 is ADC1, input-only, with no internal pull resistor. Fit the provisional 100 kΩ pull-down on the ESP32 side of the removable AO wire. No additional ADC capacitor: use software filtering for normal light readings; supervise raw fault samples independently. Calibrate light polarity, healthy range, hysteresis and dwell; separately test AO, VCC and GND disconnection. If covered and disconnected readings overlap, the design does not yet meet fault discrimination.
- Buzzer direct connection is conditional on module pinout, current and 3.3 V compatibility; an unused middle pin must remain unconnected. If a driver is required but unavailable, do not connect it directly. Use separate PWM timer/frequency settings for buzzer and 50 Hz servo.
- All hardware must be organizer-approved. The USB-powered design is a team-selected wiring baseline, not physically validated or guaranteed to operate. Test brownout, reboot lockout and physical latch security; a commanded angle is not position feedback.

## Firmware handoff

Centralize GPIO assignments in a shared header under `include/` and keep source files under `src/`; do not introduce a nested PlatformIO project or root Arduino sketch.

| Interface | GPIO / setting | Expected behavior |
|---|---|---|
| Button A/B/C | 25/26/27, INPUT_PULLUP | Active LOW, 25 ms debounce, one event per press |
| LDR | 34, ADC1, 12-bit | Calibrate attenuation and polarity; raw fault check independent of filtered factor |
| I2C | SDA 21 / SCL 22, 100 kHz | Scan and verify addresses; check MPU and OLED separately |
| MPU6050 | 0x68 expected | Validate fresh motion data; continuous fault supervision |
| OLED | 0x3C typical | Mask PIN and show states; missing display must not block alarm |
| SG90 | 18, 50 Hz | 0° lock / 90° unlock as proposed; verify safe pulse limits and actual travel |
| Passive buzzer | 19 | Independent PWM timer/frequency; non-blocking patterns |
| Spare | 32, 33 | Reserve, leave unconnected |

Timing targets (engineering starting points, not measured): ADC every ~20 ms, confirm a calibrated fault within two consecutive samples; I2C health check every ~50 ms with bounded ~20 ms per transaction; confirm aggregate fault response within 500 ms. Authentication requires fresh healthy light transition after valid PIN; calibrate separate thresholds and dwell, reset dwell on fault, prioritize faults over unlock. Raw ADC limits are provisional; normal extremes and ADC saturation must not be mistaken for valid authentication or proven wire-cut coverage. On fault, issue lock command first, latch alarm, schedule buzzer and report telemetry without waiting for OLED/network. Preserve persistent lockout on reset. Do not use network reconnection or buzzer delays that block the control loop.

## Assembly and verification gates

1. With USB disconnected, inspect board and module labels; confirm authorized BOM and available resistor.
2. Boot ESP32 alone; verify 3V3 and USB-derived 5V/VIN voltage and board current path. Verify port/cable current budget before servo connection.
3. Test each button and LDR; record bright/covered and each disconnected-wire reading; do not approve overlapping fault/normal ranges.
4. Test MPU and OLED individually, then together. Verify pull-ups and addresses; simulate each missing device and stuck bus with safe approved test methods.
5. Verify buzzer compatibility, test patterns separately. Connect unloaded servo only if USB power path is suitable; verify safe angles before attaching a lightweight latch.
6. Stress-test servo travel while Wi-Fi and OLED are active. Stop on overload, heating, voltage collapse or repeated resets. Verify power-loss mechanical behavior and NVS lockout.
7. Measure fault detection, lock command and physical movement separately; record actual results. No hardware validation has been performed yet.

If the available hardware cannot meet current, signal or fault-detection requirements, flag the limitation to the team/organizer rather than claiming a pass.


## Bench-confirmed motion-sensor variant

The user's hardware test and serial trace identify WHO_AM_I=0x70 at bus address
0x68, consistent with MPU-6500 rather than MPU-6050. Firmware now supports both
known variants using the same GPIO21/GPIO22 wiring, separate identity-specific
filter setup and verified range/clock/filter readback. Address 0x70 alone is not
accepted as a supported motion-sensor bus address. The originally proposed BOM
remains an MPU-6050; confirm the supplied variant against the official component
requisition. This compatibility note does not claim the remaining hardware tests
or the USB power/current gates have passed.
