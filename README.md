# TechQuest 2026 — Sentinel Vault

**Challenge:** Smart IoT Multi-Factor Safe Lock  
**Team:** Three members (names and assigned team number pending)  
**Venue:** Creativa Giza, EME Innovation Labs — OIS × ITIDA  
**Status:** Planning; implementation and physical validation pending.

## Official references

- [Competition portal](https://techquest-portal-production.up.railway.app/)
- [Official rulebook](docs/TechQuest_Competition_Rulebook.pdf)
- [Engineering and competition plan](docs/PROJECT_PLAN.md)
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

ESP32-S compatible DevKit, three momentary buttons, 3.3 V-compatible analog photoresistor module/divider, MPU-6050, 0.96-inch I2C OLED, positional SG90, passive buzzer module, official breadboard/jumpers/approved conditioning parts. Reject 5 V-only signal modules, high-current actuators, continuous rotation servos, active single-tone buzzers and ADC2 analog inputs while Wi-Fi is running.

Our previously listed private ESP32, SG90, MPU-6050, buzzer, switches and HW-A017 kit are practice/reference equipment only; never bring them into the official build unless the organizers explicitly authorize them.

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

- [ ] Complete original firmware ZIP (Arduino sketch and source/header files or PlatformIO project)
- [ ] MP4/MOV/WebM physical demo: authentication, servo, OLED, tamper and wire-cut
- [ ] PNG/JPG/WebP screenshot of actual live MQTT/portal telemetry
- [ ] Optional PDF/DOCX report with schematic, state diagram and component reasoning
- [ ] Physical unlock, fault latency, reset lockout, offline and brownout tests passed
- [ ] Hour 4 surprise task tested
- [ ] All members prepared for Day 2 individual defense

No firmware implementation is claimed yet; see the plan for execution details.
