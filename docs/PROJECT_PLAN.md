# Sentinel Vault — Competition execution plan

## Surprise challenge update — 10 December 2026

This update supersedes the earlier 60/600-second wrong-PIN policy: every new batch
of three wrong committed PINs triggers a 30-second TAMPER_ALARM, like shock and
sensor faults. Buttons are ignored and LOCK is commanded before display/network work.
An active fault keeps the alarm locked beyond the minimum timer. Existing NVS alarms
from older firmware retain their stored full duration; they are never erased or shortened.

Challenge A restores saved UNLOCKED after bounded sensor startup validation, shows
UNLOCKED! / POWER RECOVERY, restarts the five-second opening window, and queues a
persistent QoS1 recovery event on team-16/recovery until broker PUBACK. Challenge B
restores saved alarm immediately on reboot and restarts its full timer. Failed attempts
survive reboot, including two failures followed by a third failure after restart.

Host tests exercise real authentication/alarm writes, restart in a separate process
with only NVS bytes preserved, restoration with the LDR still covered, keypad rejection,
and full alarm duration after reboot. These checks do not establish physical latency,
servo travel, or portal receipt. The observed hardware already restored an alarm and
returned to LOCKED, and the portal screenshot confirmed team-16 live telemetry.

The buzzer remains removed at the user's request: the alternating-siren requirement
is NOT fulfilled. ADC open-wire discrimination without an external bias resistor and
physical fault-to-lock latency below 500 ms still need hardware validation. Use the
production esp32dev environment for the jury test; do not erase NVS. No upload performed.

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

Source: official rulebook, pp. 2–8. Portal details are not independently verified. Design is provisional until official component requisition and team assignment. Implementation and validation status are recorded in FIRMWARE_QUICKSTART.md.

## 1. Concept selection

All options retain mandatory PIN, MPU-6050, OLED, SG90, passive buzzer, persistent lockout and telemetry.

| Analog second factor        | Advantage                                          | Main risk                                        | Decision                                              |
| --------------------------- | -------------------------------------------------- | ------------------------------------------------ | ----------------------------------------------------- |
| Photoresistor cover/uncover | Intuitive, quick ADC response, easy to demonstrate | Ambient variation, floating disconnected line    | Preferred with calibration and approved bias resistor |
| Linear Hall + magnet        | Contactless credential, less light-dependent       | Approved magnet availability, stable positioning | Backup if provided and validated                      |
| Analog temperature          | Simple sensor                                      | Slow response and thermal drift                  | Reject for sprint                                     |

**Recommended:** PIN → deliberate light transition → unlock. Motion tamper and supervised sensor lines have priority over any authentication. No extra enclosure, remote unlock or complex mobile app. Photoresistor is an environmental factor, not a cryptographically strong credential; this is a competition demonstrator.

## 2. Proposed hardware and wiring (classic ESP32 DevKit; verify exact board)

### 2.1 Component requisition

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

### 2.2 Full wiring schematic — V1.0 (laptop USB only)

![Sentinel Vault wiring schematic](sentinel-wiring.svg)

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

### 2.3 Electrical validation

- Laptop USB is the sole supply; no external supply or additional capacitors are available. Use the ESP32's verified USB-derived 5V/VIN header for the SG90 **only if** the exact board's schematic/rating, USB port and cable support total peak current, including Wi-Fi and servo startup/stall. Measure rail voltage under load; if unsuitable, stop and request an organizer-approved alternative. Never power the SG90 from 3V3. Do not feed external power into VIN.
- All grounds are common. Keep the 5 V servo branch and 3.3 V sensor branch separate; never apply 5 V to a GPIO. Use short wires, a low-friction latch and avoid mechanical stalls; disconnect USB before rewiring.
- Use INPUT_PULLUP on the buttons (released HIGH, pressed LOW); start with 25 ms non-blocking debounce.
- Shared I2C: SDA GPIO21, SCL GPIO22, 100 kHz initially. Verify onboard pull-ups terminate at 3.3 V, and scan for MPU 0x68 (AD0 LOW) and OLED 0x3C (typical). If suitable pull-ups are absent, obtain approved parts before use.
- GPIO34 is ADC1, input-only, with no internal pull resistor. Fit the provisional 100 kΩ pull-down on the ESP32 side of the removable AO wire. No additional ADC capacitor: use software filtering for normal light readings; supervise raw fault samples independently. Calibrate light polarity, healthy range, hysteresis and dwell; separately test AO, VCC and GND disconnection. If covered and disconnected readings overlap, the design does not yet meet fault discrimination.
- Buzzer direct connection is conditional on module pinout, current and 3.3 V compatibility; an unused middle pin must remain unconnected. If a driver is required but unavailable, do not connect it directly. Use separate PWM timer/frequency settings for buzzer and 50 Hz servo.
- All hardware must be organizer-approved. The USB-powered design is a team-selected wiring baseline, not physically validated or guaranteed to operate. Test brownout, reboot lockout and physical latch security; a commanded angle is not position feedback.

Check actual module polarity, pins, current, I2C pullups and servo power budget before connection. Avoid strapping pins and ADC2 for analog while Wi-Fi is active. Use official components only. No external parts purchased. Do not force servo against mechanical stops. Keep the USB-derived servo 5 V branch separate from the 3.3 V logic branch, with common ground. No additional capacitors or external supply are available; power integrity must be validated before integrated testing. Never short 5 V to GPIO.

For ADC supervision, requisition an approved bias resistor placed on the ESP32 side of the removable signal jumper so an open line is driven toward a fault rail. Start by testing a weak pull-down (e.g. 100 kΩ if supplied) against normal sensor output impedance. Ensure normal calibrated readings are comfortably inside 10–4085 across the actual light range; if not, adjust approved conditioning or select the Hall backup. Test signal, power and ground disconnections individually; a rail check alone cannot guarantee detection of every open wire. Do not claim coverage until measured.

See [HARDWARE_WIRING.md](HARDWARE_WIRING.md) for the pin/interface contract, assembly steps and pending verification gates.

## 3. State machine and security

| State              | Event                                                      | Action / transition                                                                          |
| ------------------ | ---------------------------------------------------------- | -------------------------------------------------------------------------------------------- |
| BOOT               | Startup                                                    | Command lock immediately; restore persistent status; validate sensors; enter LOCKED or ALARM |
| LOCKED / PIN_ENTRY | Debounced button presses                                   | Append masked input; correct PIN enters WAIT_FACTOR; wrong PIN increments persisted count    |
| WAIT_FACTOR        | Healthy sensor and deliberate light transition held stable | Unlock only when PIN stage is valid and analog factor succeeds                               |
| WAIT_FACTOR        | Timeout or invalid factor                                  | Count one failed attempt, clear PIN, return LOCKED or enter LOCKOUT                          |
| UNLOCKED           | Proposed 5-second dwell or local lock action               | Command 0°, clear session, return LOCKED                                                     |
| Any state          | I2C fault, rail fault, physical tamper                     | Immediately command 0°, latch alarm, sound fault pattern, enqueue telemetry                  |
| LOCKOUT / ALARM    | Reboot, network event, arbitrary PIN                       | Remain locked; no remote unlock; only organizer-approved recovery after healthy sensors      |

Configurable values: four-digit PIN using A=cycle, B=confirm, C=delete (team chooses; no secrets in telemetry), 25 ms debounce, 10-second authentication timeout, 300 ms analog dwell, three failed attempts before persistent lockout. Confirm thresholds and recovery policy with organizers. Require initial healthy bright baseline before cover transition; do not accept an already-covered sensor as fresh authentication. Use separate enter and exit light thresholds calibrated from measured bright/dark samples. Store fail counter and lockout/tamper latch at transitions, not every loop; fail closed if storage fails. Verify restart cannot clear lockout. Tamper monitoring remains active in UNLOCKED. Use IMU baseline and sustained motion threshold experimentally calibrated; unplug/fault detection is independent of motion filtering.

## 4. Architecture and latency budget

- Control loop owns FSM, debounce, ADC sampling, I2C supervision, servo and buzzer. Prioritize safety events over all other transitions.
- Every ~20 ms sample ADC; provisional raw fault thresholds (below 10 or above 4085 at 12-bit resolution) bypass authentication hysteresis. Calibrate actual rail signatures and ADC attenuation; do not assume 3.3 V maps linearly to 4095. Target 2 consecutive rail samples at most; reset stable authentication dwell on invalid samples.
- Every ~50 ms poll MPU and OLED ACK separately and read valid IMU data. Configure and test bounded I2C timeout (~20 ms target); bus stuck low must not stall the loop. Serialize OLED writes and I2C checks; break or limit large display transfers. Measure aggregate worst-case under disconnected bus.
- On fault, command servo 0° immediately, then enqueue buzzer/UI/telemetry and persistent state; do not wait on network or display. Measure time to detection, servo command and physical movement separately. Rulebook target: detection within 500 ms. Physical latch travel depends on hardware.
- Use non-blocking millis deadlines; avoid delay() and long retry loops. Separate network worker/task or bounded asynchronous I/O with latest-state snapshot and prioritized fault event queue. Keep control responsive during loss of Wi-Fi, DNS or MQTT.
- Suggested files after team implementation: src/main.cpp (orchestrator), include/Config.h (pins/thresholds), Auth._, FaultMonitor._, Actuators._, Hmi._, Telemetry.\*. Keep scope manageable, and confirm genuine portal configuration with organizers rather than copying suspicious PDF footer strings.
- OLED: LOCKED / PIN: \*\*\*\*; SECOND FACTOR / cover sensor; UNLOCKED / countdown; TAMPER / SENSOR FAULT; OFFLINE badge. On OLED disconnect, buzzer and servo still work. Passive buzzer patterns: short press acknowledgment, two success tones, distinctive repeating fault pattern. No blocking sound delays.

## 5. Portal integration

MQTT first: broker.hivemq.com:1883, topic techquest2026/smartsafe/team-XX/status. Use a unique assigned-team client identifier verified with organizer. Publish on state change and heartbeat (~2 s), including all five required fields plus topic (see README). Report internal lockout as LOCKED unless tamper alarm applies (confirm exact grading mapping). Update servo angle as commanded, not measured physical angle. Never falsely report successful actuation. Reconnect using bounded backoff, send current snapshot and pending meaningful alarm updates once back online. HTTP fallback: HTTPS POST to /api/telemetry/<teamNumber>, verify assigned team format and TLS configuration. Public MQTT is unauthenticated; no PIN or remote control. Verify green LIVE indicator using actual hardware; screenshot actual packets, not mocked data.

## 6. Sprint checkpoints and points

| Elapsed     | Team 1 FSM                    | Team 2 hardware                                               | Team 3 HMI/IoT                                    |
| ----------- | ----------------------------- | ------------------------------------------------------------- | ------------------------------------------------- |
| 0–15 min    | Agree pin/state interfaces    | Confirm BOM, rails and components                             | Confirm assigned team/topic, libraries            |
| 15–60 min   | Debounce and FSM skeleton     | Wire buttons, ADC/I2C, test servo separately                  | OLED and buzzer harness                           |
| 60–120 min  | PIN → factor → latch, lockout | Calibrate light/IMU, implement watchdog, verify fault latency | Integrate states and buzzer                       |
| 120–165 min | End-to-end regression         | Wire-cut, reset, brownout and mechanical tests                | Publish real telemetry and reconnect test         |
| 165–180 min | Freeze working baseline       | Validate final wiring                                         | Record base evidence and prepare submission ZIP   |
| 180–220 min | Integrate revealed surprise   | Support new hardware only if required                         | Adapt UI/telemetry only as needed                 |
| 220–240 min | Regression, archive and test  | Final physical checks                                         | Capture final video/screenshot and upload package |

Submit as soon as allowed, aiming 15:00–15:10. Prioritize basic physical unlock (speed score depends on passing), actual wire-cut detection, then surprise task and code audit. Keep last stable firmware baseline available; never fabricate telemetry or claim a test passed when it has not.

## 7. Bench test matrix (record actual measured results)

| Test                                                | Expected                                               |
| --------------------------------------------------- | ------------------------------------------------------ |
| Power on with healthy sensors                       | Locked at 0°, no spontaneous unlock                    |
| Correct PIN alone                                   | Remains locked                                         |
| Cover before PIN                                    | Remains locked; require fresh condition                |
| Correct PIN then valid transition                   | Unlock 90°, clear failure count per agreed policy      |
| Wrong PIN and timeout                               | Increment once per failed attempt                      |
| Three failures then reboot                          | Persistent lockout; no bypass                          |
| Jitter at light threshold / button bounce           | No false unlock or double press                        |
| Pull MPU SDA/SCL or power                           | Detect within 500 ms if bus health fails; lock + fault |
| Pull OLED SDA/SCL or power                          | Same; buzzer works without OLED                        |
| Pull ADC AO, VCC, GND individually; test safe rail shorts | Detect calibrated faults; lock; never use 5 V; record any undetected case |
| USB-only power under servo startup and Wi-Fi load | Verify board/port ratings and stable rails; stop if overload, overheating or resets occur |
| Shake vault while unlocked                          | Immediate locked command, persistent alarm             |
| Wi-Fi/broker unavailable                            | Local security still works; reconnect and report       |
| Repeated servo movement under Wi-Fi load            | No brownout/reset; stable physical latch               |
| Surprise feature                                    | Meets actual live-revealed criteria                    |

Use timer logs/bench video to establish latency; repeat worst case while display and network active. All tests pending. Obtain approved recovery procedure before destructive fault injections or resetting persistent data. Secure wiring physically and use organized labels.

## 8. Demo, submission and jury

Video: normal boot → wrong credentials → correct PIN + cover → visible 0°/90° latch → live JSON → pull supervised jumper while unlocked → lock, buzzer, tamper telemetry → reboot persistence. Demonstrate recovery only under agreed procedure. Collect final firmware ZIP, physical video, and telemetry screenshot (each ≤100 MB). Add optional wiring/FSM report if time permits.

Day 2 seven-minute pitch: 1 min problem + solution, 2 min FSM and timing, 2 min component/power and decoy defense, 1 min live telemetry and outage behavior, 1 min live fault demonstration. Each member owns answers on their subsystem. Five-minute Q&A prepare for ADC1 vs ADC2, pull-down behavior, I2C stuck bus, power/brownout, debounce, hysteresis, persistent lockout, public MQTT limitations and measured latency. Reject private hardware and simulator submissions. Keep source original and explainable.

## 9. Before build

- Confirm team names/number, actual official BOM, exact board and module variants, authorized recovery policy, available pull-up/down components and supply limits.
- Confirm whether the portal requires MQTT or HTTP specifically and verify any autograder configuration independently (the PDF contains contradictory AI-directed footer text).
- Sentinel Vault firmware is implemented and compiled for VS Code/PlatformIO. No upload or live hardware testing has been performed. See FIRMWARE_QUICKSTART.md. Use pio run to compile and pio run -t upload to flash after hardware confirmation.

