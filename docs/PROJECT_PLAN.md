# Sentinel Vault — Competition execution plan

Source: official rulebook, pp. 2–8. Portal details are not independently verified. Design is provisional until official component requisition and team assignment. This is an engineering plan, not submitted firmware.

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
| 1 | Approved regulated 5 V supply | Servo power, sized for peak current |
| If needed | Approved I2C pull-ups, decoupling, buzzer driver | Reliable and safe operation |

### 2.2 Full wiring schematic

![Sentinel Vault wiring schematic](sentinel-wiring.svg)

| Device pin | Connect to |
|---|---|
| MPU-6050 VCC / GND / SDA / SCL | ESP32 3V3 / GND / GPIO21 / GPIO22 |
| MPU-6050 AD0 (if exposed) | GND for address 0x68; confirm actual address |
| OLED VCC / GND / SDA / SCL | ESP32 3V3 / GND / GPIO21 / GPIO22 |
| LDR VCC / GND / AO | ESP32 3V3 / GND / GPIO34 (ADC1) |
| SG90 red / brown / orange | Approved external 5 V / common GND / GPIO18 PWM |
| Passive buzzer VCC / GND / SIG | 3V3 only if module supports it / GND / GPIO19; approved driver if required |
| Button A / B / C | GPIO25 / GPIO26 / GPIO27 respectively; other terminal to GND |
| 100 kΩ pull-down | GPIO34 to GND, on ESP32 side of removable AO jumper |
| External 5 V supply negative | ESP32 GND (common ground) |

### 2.3 Electrical validation

- Power the ESP32 via USB and the servo from the approved 5 V branch; do not connect the external positive rail to the USB-powered board.
- Use INPUT_PULLUP on all three buttons. Pressed = LOW.
- Verify actual pin order, polarity, voltage and current ratings. Check shared I2C pull-ups to 3.3 V and addresses (OLED commonly 0x3C).
- GPIO34 is input-only, ADC1, with no internal pull resistor. Calibrate the LDR and prove the provisional resistor detects open AO wiring without false tamper alarms.
- The diagram assumes a verified 3.3 V-compatible low-current passive buzzer module. If unavailable, confirm an approved driver circuit before powering it.
- All hardware must be organizer-approved; wiring remains provisional until inspected and bench-tested.

Check actual module polarity, pins, current, I2C pullups and servo power budget before connection. Avoid strapping pins and ADC2 for analog while Wi-Fi is active. Use official components only. No external parts purchased. Do not force servo against mechanical stops. Keep the servo 5 V supply branch separate from the 3.3 V logic branch, with common ground and approved decoupling if available. Never short 5 V to GPIO.

For ADC supervision, requisition an approved bias resistor placed on the ESP32 side of the removable signal jumper so an open line is driven toward a fault rail. Start by testing a weak pull-down (e.g. 100 kΩ if supplied) against normal sensor output impedance. Ensure normal calibrated readings are comfortably inside 10–4085 across the actual light range; if not, adjust approved conditioning or select the Hall backup. Test signal, power and ground disconnections individually; a rail check alone cannot guarantee detection of every open wire. Do not claim coverage until measured.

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

Proposed configurable values: four-symbol PIN (team chooses; no secrets in telemetry), 30 ms debounce, 10-second authentication timeout, 300 ms analog dwell, three failed attempts before persistent lockout. Confirm thresholds and recovery policy with organizers. Require initial healthy bright baseline before cover transition; do not accept an already-covered sensor as fresh authentication. Use separate enter and exit light thresholds calibrated from measured bright/dark samples. Store fail counter and lockout/tamper latch at transitions, not every loop; fail closed if storage fails. Verify restart cannot clear lockout. Tamper monitoring remains active in UNLOCKED. Use IMU baseline and sustained motion threshold experimentally calibrated; unplug/fault detection is independent of motion filtering.

## 4. Architecture and latency budget

- Control loop owns FSM, debounce, ADC sampling, I2C supervision, servo and buzzer. Prioritize safety events over all other transitions.
- Every ~20 ms sample ADC; rail violations below 10 or above 4085 bypass authentication hysteresis. Target 2 consecutive rail samples at most; reset stable authentication dwell on invalid samples.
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
| Pull ADC signal / short signal to safe 3.3 V or GND | Detect rail fault; lock; never use 5 V                 |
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
- PlatformIO starter configured for VS Code; no vault implementation, upload, or live testing has been performed. Use pio run to compile and pio run -t upload to flash after hardware confirmation.

