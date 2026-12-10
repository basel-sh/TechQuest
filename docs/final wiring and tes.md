# RAB — Sentinel Vault: final wiring and tes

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

**Firmware handoff | 10 December 2026 | Team 16 (as configured in the repository)**

This document supersedes conflicting *provisional* bench values in [HARDWARE_WIRING.md](HARDWARE_WIRING.md) and [FIRMWARE_QUICKSTART.md](FIRMWARE_QUICKSTART.md) for the tested replacement hardware. It records measured results, user-confirmed observations, proposed firmware policy and the two surprise challenge requirements supplied by the team. It does not certify a completed safe. Follow the official rules and confirm the supplied parts, logical angle convention, timing interpretation and portal schema with the jury.

## 1. Final pin map and electrical limits

| Component | ESP32 connection | Notes |
|---|---|---|
| OLED SSD1306 128×64 | VCC 3V3, GND, SDA 21, SCL 22 | I2C address 0x3C confirmed |
| MPU module | VCC 3V3, GND, SDA 21, SCL 22; AD0 GND if exposed | Bus address 0x68; WHO_AM_I 0x70 (MPU6500-compatible identity); XDA/XCL/INT unused |
| KY-018-style LDR | S → GPIO34, middle VCC → 3V3, minus → GND | Onboard 103 (10 kΩ) divider; no external resistor fitted; GPIO34 ADC1 input-only, no internal bias |
| CYCLE (+) | GPIO25 to switch to GND | INPUT_PULLUP, active LOW |
| ENTER (OK) | GPIO26 to switch to GND | INPUT_PULLUP, active LOW |
| DELETE (DEL) | GPIO27 to switch to GND | INPUT_PULLUP, active LOW |
| SG90 replacement | Orange GPIO18, red USB-derived VIN/5V, brown GND | 50 Hz PWM, calibrated polarity below |
| Passive buzzer | Signal GPIO19, GND, 3V3 only if compatible powered module | Pinout/current/driver needs verification; separate PWM timer from servo |
| GPIO32, GPIO33 | Reserved | No changes without coordination |

Laptop USB only; no additional capacitors or external supply. Common ground; separate 3.3 V and 5 V branches. Never connect 5 V to ESP32 GPIO or servo power to 3V3. Original servo diagnostic measured 4.95 V at VIN/supply (exact load/location not established), no motion, twitch or buzz; replacement physically moved using the ESP32Servo sketch. This does not establish peak current capability. Verify the board/USB path rating and voltage under combined servo, Wi-Fi and buzzer load; stop if stalling, heating, or brownouts. Unplug USB before rewiring. Use only organizer-approved hardware.

## 2. Bench evidence and tested constants

### Servo — use these values, not the earlier provisional mapping

The supplied final serial calibration output (10 December, user bench log) explicitly recorded:

```text
OPEN POSITION SAVED!
OPEN angle: 0 degrees
OPEN pulse: 1000 us
LOCK POSITION SAVED!
LOCK angle: 180 degrees
LOCK pulse: 2000 us
CALIBRATION COMPLETE!
```

| Function | ESP32Servo calibration command | PWM command | Logical latch angle for challenge |
|---|---:|---:|---:|
| LOCKED | 180° | 2000 µs | 0° |
| UNLOCKED | 0° | 1000 µs | 90° |

The logical 0°/90° field is a state convention, **not measured shaft angle**. The user observed the previous 0/90 commands had an unexpected physical travel; the new mapping was manually assigned using L/O calibration. Verify the actual physical locked/open positions and required 90° mechanical travel with the mounted horn/latch; confirm jury interpretation. The log records commands, not independent position feedback. There is no encoder/limit switch. Do not use the old 1000/1500 µs auto-test from the same log as final calibration.

In existing `include/Config.h`, change `cfg::lockUs` from 1000 to **2000** and `cfg::unlockUs` from 1500 to **1000**. Existing 16-bit LEDC at 50 Hz may continue to use pulse-width conversion (20,000 µs period); use distinct timer for buzzer. If using ESP32Servo, use `writeMicroseconds` rather than `write(angle)`. Do not clamp angles assuming lock < open. Command once per transition and maintain holding PWM only as mechanically appropriate. No direct serial unlock or calibration controls in competition firmware.

### LDR — measured light response

12-bit ADC, GPIO34, 11 dB attenuation used in bench sketch. Covering increases ADC; brighter light lowers ADC. User serial calibration:

| Condition | ADC |
|---|---:|
| Normal room light, observed raw | 1084–1235 |
| Exposed filtered reference | 1140 |
| Covered raw | 3210–3377 |
| Covered filtered reference | 3228 |
| Strong-light-like final raw samples (assumed flashlight, not explicitly labeled) | 239–397 |
| Contrast | 2088 |
| Midpoint / hysteresis | 2184 / ±208.8 |

Existing config already reflects these measured starting values: cover >=2400, release <=1975, EMA alpha 0.20, sampling 20 ms, covered dwell 300 ms, light timeout 10 s, exposed dwell 150 ms. Recheck at venue. Do not infer physical lux or use a continuously drifting baseline. PIN success must arm a fresh healthy exposed→covered transition, not accept a pre-covered sensor; require dwell and reset on fault/timeout. Normal cover/uncover classification was demonstrated; ADC wire-cut detection was **not** validated.

Raw rail flags (<=10 or >=4085 in existing config) are provisional anomaly checks, not proof of disconnection; a floating GPIO34 can mimic a healthy or covered value. Test AO/S, VCC and GND separately with organizer-approved safe fixture and record raw min/max and response latency. If fault and healthy ranges overlap, do not claim complete detection. Consider approved external bias on MCU side of removable S lead (100 kΩ as earlier proposed) or approved change to GPIO32 with a verified internal bias during ADC conversion; characterize loading and all fault cases. No resistor is currently fitted. I2C NACK monitoring is a separate, mandatory test.

### MPU / OLED / I2C

Scan confirmed 0x3C OLED and 0x68 motion device. Register 0x75 WHO_AM_I repeatedly returned 0x70; Adafruit MPU6050 rejects this ID. Use existing direct-register variant support for MPU6050 (0x68) and MPU6500-compatible (0x70) identity at 0x68/0x69 bus address. Confirm official part approval. Bench reference profile: ±4g (8192 LSB/g), ±500°/s (65.5 LSB/(°/s)), approximately 50 Hz configured sample rate, ~20 Hz LPF (MPU6500 additional ACCEL_CONFIG2). Read 14 bytes from 0x3B; reject NACK, short read, stale/implausible data. At rest expect magnitude near 1g; actual shock/tilt test values were not supplied. Calibrate stationary, but never auto-clear saved alarm or redefine gravity during suspicious motion.

Latest supplied mixed serial log reports:
| I2C bench phase | Good / bad | Max transaction |
|---|---:|---:|
| quiet/repeated-start | 121 / 0 | 2 ms |
| quiet/STOP | 120 / 0 | 2 ms |
| OLED/repeated-start | 95 / 0 | 2 ms |
| OLED/STOP | 96 / 0 | 2 ms |
| buzzer/repeated-start | incomplete phase | not reported |

The repository quickstart records an earlier buzzer-related MPU failure (up to 1009 ms), still unresolved. Do not treat quiet transaction maxima as worst-case alarm latency. Verify buzzer power integrity, wiring, timer separation and both I2C modes with all loads active. Check each device independently; start 100 kHz, bounded transaction timeout ~20 ms, service motion ~20–50 ms and OLED health ~50 ms, slice OLED updates; avoid retries that exceed 500 ms. Never wait for OLED/network to command lock. I2C fault test includes SDA/SCL branch interruption, missing VCC/GND, NACK, short reads and stuck bus where safe/approved. Confirm full elapsed fault-to-lock-command <500 ms; physical latch travel measured separately.

Mandatory shock threshold from Challenge B is **|a| > 1.85g**, i.e. sqrt(ax_g²+ay_g²+az_g²) > 1.85 (~18.14 m/s²). Check fresh sample before filtering away a sharp peak. Static tilt alone does not raise gravity magnitude above 1.85g; supplement with angle relative to a stationary gravity vector (proposed 15°) and/or gyro as separately tuned detection; existing cfg uses 0.35g deviation and 65°/s. Test false triggers under servo movement and intentional shocks; do not substitute the deviation threshold for the mandated absolute threshold. No physical shock/tilt pass yet.

OLED test confirmed nine simulated RAB screens worked. Real HMI: locked home, masked PIN, LDR prompt, unlocked, denial, countdown, tamper, recovery, offline. Display commanded state, not confirmed physical latch position; if OLED fails, continue locking/alarm/telemetry independently.

### Buttons, buzzer, networking

Buttons initially failed, then user confirmed working. GPIO25 cycles 0→9→0; GPIO26 confirms (from home starts entry), resets candidate to 0; GPIO27 deletes last committed digit, resets candidate to 0. Four digit PIN, fourth commit verifies automatically; mask committed digits. Default demo PIN 1234 only; local config/organizer policy controls final PIN. 25 ms non-blocking debounce, one event per press, ignore held/repeated events; clear input and require release after lockout. No PIN or Wi-Fi secrets in telemetry/logs.

Buzzer is not independently confirmed audible or electrically validated. Propose alternating 800/1600 Hz every 200–250 ms with short silent intervals if desired, non-blocking and independent of servo PWM. Validate power/current/pinout before connecting and check MPU timing while siren plays. Earlier bench buzzer issue must be resolved, not bypassed.

Mixed log shows Wi-Fi ON and MQTT PUBLISH WRITTEN (QoS0; PORTAL UNVERIFIED). That proves local network/write reporting only, not broker/portal receipt. Current repository team is 16, broker broker.hivemq.com:1883, topic techquest2026/smartsafe/team-16/status (confirm assigned topic with jury). Preserve existing portal fields safe_state, tamper_alert, failed_attempts, ambient_sensor_value, servo_angle, topic. Logical servo_angle 0 LOCKED / 90 UNLOCKED, separate from reversed PWM calibration. Verify portal reception. Avoid publishing credentials and do not enable remote unlock.

## 3. Security FSM and escalation (new requirement)

The user requests first three wrong PIN submissions → 60 s lockout + audible alarm; next three wrong submissions after expiry → 600 s lockout. Challenge B requires 30 s TAMPER_ALARM for three failures, shock/tilt or wire-cut/I2C fault, with siren, ignored buttons, lock command and tamper_alert=true.

**Proposed reconciliation, pending jury confirmation:** treat 30 s as mandatory minimum alarm, use TAMPER_ALARM for the entire 60 s / 600 s brute-force lockout; shock/wire faults use at least 30 s. If jury requires exactly 30 s in TAMPER_ALARM, implement first 30 s as alarm and remaining 30 s or 570 s as a separate persisted LOCKOUT with keypad disabled (agree audible behavior and portal state). Do not silently shorten requested lockouts. Maintain timers independently or use max active duration; overlapping tamper never shortens an active brute-force lockout.

| Event | Action |
|---|---|
| First or second wrong complete PIN | Persist failed_attempts 1/2 before accepting next attempt; remain locked; denial cue |
| Third wrong PIN in first batch | Immediately lock, clear keypad session, persist TAMPER_ALARM + attempts=3 + escalation=1 + duration=60000; alternating siren and MQTT |
| First lockout expires, sensors healthy | Persist LOCKED and attempts=0, retain escalation=1; stop siren, enable fresh entry |
| Next three wrong PINs | Same behavior, escalation=2, duration=600000; subsequent batches capped at 10 min (proposed) |
| Shock >1.85g, qualified tilt, I2C or validated wire fault | Immediately lock and enter persisted alarm for >=30000 ms, preserve brute-force escalation/count; keypad disabled |
| Alarm expires but sensor fault persists | Remain locked/alarming until healthy; start/extend required interval on new qualified event without continuous flash writes |
| Successful complete PIN + fresh healthy LDR factor | Reset failed_attempts and escalation (proposed); persist UNLOCKED before commanding open; no unlock if storage/health fails |
| Wrong PIN, timeout, tamper or storage failure | No unlock; timeout/factor failure policy separate from requested wrong PIN counter; confirm organizer definition |

Only committed wrong PINs count for the specified three-attempt escalation. No counting ignored keypresses during alarm. No master PIN, bypass, boot clear or remote reset. A correct PIN alone never resets escalation or opens latch. Proposed recovery policy: after timer and healthy sensors, return LOCKED, clear partial input and demand full authentication. Confirm any official manual recovery requirements.

## 4. Surprise Challenge A — mid-operation USB cut and NVS recovery

Jury supplied requirement: while UNLOCKED, unplug USB for 3 s, reconnect; restore UNLOCKED, servo logical 90°, OLED UNLOCKED!, publish MQTT recovery event. Existing `src/main.cpp` currently locks on boot and persists only failures + alarm bit under Preferences namespace sentinel/key security; it cannot restore UNLOCKED. Change that implementation, not just add a UI label.

Use Preferences.h and a single versioned security record (e.g. packed fixed-width fields encoded explicitly with version, validity/checksum; one putBytes key such as sec_v2). Store at least safe_state (LOCKED/UNLOCKED/TAMPER_ALARM), failed_attempts, tamper_alert, escalation stage, alarm cause, active lockout duration, optional recovery pending flag/event sequence. Validate length, version, bounds and state consistency; check begin/putBytes return, read-back on transition. A single record avoids torn combinations of separately committed fields. Migrate old security key conservatively: alarm bit or >=3 attempts must not become unlocked/clear; old format cannot prove UNLOCKED. Preserve old stored alarm until an explicit validated migration/recovery. Missing record on genuinely provisioned first boot → locked; invalid/read/write error → fail closed, alarm and report. Never erase NVS as routine boot/test procedure.

- Persist authorized UNLOCKED and reset counters in one checked transition **before** moving to open; acknowledge on OLED only after successful commit and servo command. A power loss during the flash write can lose the new value; do not report a completed transition prematurely.
- For alarm, inhibit auth immediately, command lock and persist alarm without waiting for network/OLED; bound and measure the unavoidable interval before commit. No power-hold-up hardware is available, so instantaneous power loss during an uncommitted transition cannot be guaranteed recoverable.
- Boot: keep keypad disabled; configure PWM without blindly sending a LOCK pulse first; load/validate NVS before selecting latch target. Saved alarm takes priority; command LOCK immediately and restart alarm. Saved UNLOCKED with no alarm → restore open promptly after bounded sensor health check; active faults override restore. Display UNLOCKED! (recovered), resume normal health supervision. Saved LOCKED → command LOCK. Never calibrate away an existing alarm. Wi-Fi reconnect must not delay local restoration.
- Auto-relock conflict: current normal unlock window is 5 s. For the 3 s power-cut jury test, restart a full configured unlock window after successful UNLOCKED recovery (proposed), publish the recovery event before ordinary relock if network ready; queue a recovery snapshot even if offline. Confirm with jury whether restored state should remain open until explicit relock instead. No permanent unlock on storage error. Persist LOCKED when relocking; test power loss before and after the relock commit.
- MQTT recovery: retain a pending recovery event with recovered state and unique event ID/sequence; queue independently of current periodic state so a later LOCKED update cannot overwrite it. Preserve official six fields; use an agreed recovery event field/topic (e.g. event=POWER_RECOVERY and recovered_state, only if portal permits). If portal only accepts existing schema, agree separate event topic and still publish the restored status. QoS0 write is not receipt; verify jury subscriber; if supported use acknowledgment/QoS1 or idempotent retries. Avoid blocking network reconnect in control loop.

Reference: [Arduino ESP32 Preferences](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/preferences.html), [ESP-IDF NVS power-loss semantics](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/storage/nvs_flash.html).

## 5. Surprise Challenge B — anti-bypass NVS alarm recovery

Jury supplied requirement: 3 failed attempts, shock/tilt (>1.85g) or sensor wire-cut/I2C NACK within 500 ms triggers TAMPER_ALARM, lock logical 0°, ignore all keypad input, alternating siren, publish tamper_alert=true. Unplug during alarm and reboot: MUST immediately restore alarm.

Persist alarm and escalation before any new auth opportunity. Because millis() resets on power loss and no battery-backed RTC/trusted offline time is available, persist the **full selected duration** and restart that duration from boot on recovery. This is deliberately conservative; unpowered time never counts toward lockout, so repeated cuts cannot shorten it. Do not store an absolute millis() deadline in NVS. Use unsigned elapsed arithmetic in the live loop; no delay(30000/60000/600000). If exact remaining wall time is mandated, obtain approved trusted timing method; do not depend on NTP for local security. Write flash on actual transitions/counter changes, not every tick or ADC sample. Preserve active timer and escalation on subsequent faults, no countdown reset from ordinary keypad input. Report recovery and alarm on reconnection.

Priority: storage/active alarm or health fault > lockout > valid authorized restore > normal authentication. Network task only receives snapshots, never changes security. Use non-blocking buzzer, bounded I2C and fresh ADC independent of UI and network. Distinguish detection latency (<500 ms requirement), servo command latency, physical motion latency, commit latency and MQTT delivery latency. Record all with measured timestamps. If power removed while unpowered no active electronic monitoring/holding force is possible; mechanical latch must be verified separately.

## 6. Implementation handoff for Basel

| File | Required change |
|---|---|
| include/Config.h | Replace servo pulses; add 1.85g threshold, 30/60/600 s durations and buzzer policy; retain measured LDR values |
| include/Model.h | Define persisted state/cause/tier and distinguish active alarm from ordinary lockout; countdown type must fit 600 s (current Snapshot.seconds is uint8_t, use uint16_t or wider); logical angle 0/90 |
| src/main.cpp | Upgrade Preferences record and migration; state transitions and boot recovery; no blind boot lock on valid UNLOCKED; timed escalation; sensor health priority; non-blocking timers; remove calibration/demo controls |
| src/Hmi.cpp | RAB PIN screens, 01:00 / 10:00 countdown and recovered UNLOCKED!; keypad ignored during alarm; tamper cause visible |
| src/Telemetry.cpp | Preserve portal schema, queue recovery snapshots/event until network available, test real subscriber receipt; retain independent network task |
| src/Diagnostics.cpp and src/bench/ | Extend bench fault timing, power-cut, buzzer+MPU test evidence; never erase security NVS as diagnostic side effect |

Use repo PlatformIO (esp32dev, espressif32@6.12.0, Arduino framework), root src/ and include/, 115200 baud. `pio run` then confirm board before `pio run -t upload`; `pio device monitor`. Arduino IDE sketches were standalone hardware tests, not production repo code.

## 7. Jury rehearsal checklist — NOT yet passed

| Test | Required observation |
|---|---|
| Correct PIN + fresh LDR cover | Unlock calibrated 1000 µs, OLED UNLOCKED, MQTT logical 90 |
| Incorrect PIN 1/2 then reboot | Count persists; no bypass |
| Wrong PIN #3 | Lock 2000 µs, siren, keypad ignored, tamper_alert=true, 60 s proposed |
| Wait first expiry, 3 more wrong PINs | 600 s lockout; tier survives reboot |
| USB removed 3 s during UNLOCKED | Reconnect restores open state locally and OLED; recovery received by subscriber |
| USB removed during 30/60/600 s alarm | Reconnect immediately locks, siren resumes, full active duration restarts |
| Sharp shock >1.85g / qualified tilt | Alarm, immediate lock; log actual peak and response |
| MPU/OLED I2C NACK, SDA/SCL cut/stuck bus | Detect and lock command <500 ms under load; OLED failure cannot block response |
| LDR S/VCC/GND disconnected | Measure fault signatures and prove discrimination; currently unresolved |
| Combined servo + siren + OLED + Wi-Fi | No resets, no I2C timeout overruns, stable supply; investigate existing buzzer/MPU issue |
| Wi-Fi/broker unavailable during reboot | Local state restored, keypad/alarm enforced, recovery event retained until reconnect |
| Invalid NVS / failed writes | Locked fail-closed; no unsafe unlock; no silent reset |
| Mechanical latch | Calibrated positions physically secure/open, no binding or stall; verify actual travel and power-off behavior |

**Remaining blockers:** no confirmed buzzer audible test, combined power/current validation, complete shock/tilt and wire-cut measurements, NVS recovery or portal reception; the supplied I2C log stops before the buzzer phase completes. The observed replacement servo calibration and measured LDR are ready to integrate, not a certification of the two challenges. Resolve jury timing (minimum vs exact 30 s), restored unlock duration, permitted hardware variant and actual logical/physical angle mapping before claiming compliance. This file is documentation only; no production firmware changes made by this handoff.
