# Sentinel Vault firmware quick start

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

## Current production handoff — final wiring integration, 10 December 2026

Follow-up: a failed MPU startup is revalidated every two seconds in scheduled steps
while ALARM and lock remain enforced. This fixes the prior permanent failed-startup
state; only a successful sensor validation plus timer/health gates can return LOCKED.
Runtime baselines and NVS are not cleared. Active sensor/deadline errors replace the
generic restored-alarm UI reason, while persisted escalation/duration are retained.

This section supersedes the earlier preparation/bench descriptions below. The default
environment is now `esp32dev`: use `pio run`, `pio run -t upload`, `pio device monitor`.
No component-test servo sweep runs in the production application. Final servo pulses
are LOCK=2000 us, OPEN=1000 us; MQTT logical angles remain 0/90, not measured shaft angles.
GPIO assignments and measured LDR thresholds remain those in `final wiring and tes.md`.

The main application now stores one versioned/checksummed/read-back-verified `sec_v2`
record and conservatively migrates the old `security` value without erasing NVS.
Wrong committed PINs alone increment attempts. Three cause a 60-second alarm; the next
batch causes 600 seconds, capped there. Expiry requires healthy sensors; it resets the
batch counter, retains the tier, clears partial input and requires button release.
Only complete PIN plus fresh LDR authentication resets the tier. Timeouts deny access
without counting as a wrong committed PIN. DELETE resets the candidate to zero.

Shock magnitude above 1.85 g is checked before baseline/filtering; sustained 15-degree
tilt/deviation/gyro and sensor faults also alarm. Tamper alarms last at least 30 seconds
and remain active for persistent faults. Selected full duration restarts after reboot.
Storage corruption/write failures stay locked and require service. A migrated saved
alarm is retained and may recover only after its timer and healthy checks pass.

Saved UNLOCKED is restored only after sensor validation, without an initial blind lock
pulse; the five-second unlock window restarts. Faults override recovery. Pending power
recovery events survive later relock and offline operation in NVS. They publish with
QoS1 to `techquest2026/smartsafe/team-16/recovery`, with event ID and recovered state;
broker PUBACK permits clearing the pending event. Portal `/status` retains the six
existing fields. Subscriber/jury acceptance of the separate recovery topic needs verification.

A separate FreeRTOS latch guard commands LOCK if the control heartbeat stalls longer
than 150 ms, then attempts an emergency alarm commit and telemetry. It also prevents
a resumed authentication path from opening over that fault. This protects the actuator
from known HAL stalls; it does not repair buzzer interference or certify physical
<500 ms fault response. Power failure during an uncommitted transition cannot be
made atomic with actuator movement. No hardware power-cut/timing pass is claimed.

Host regression checks include NVS validation, recovery priority, 60/600-second escalation,
single-sample shock, tilt, deadline lock, recovery-event retention and acknowledgment.
Known physical blockers remain buzzer/I2C interference and unproven ADC wire-cut
discrimination without external bias. The no-resistor final LDR wiring is recorded as
an unresolved hardware limitation, not a software-detectable guaranteed disconnect.

## Component test with a two-second servo movement

During the current bench-testing phase, `platformio.ini` defaults to `component_bench`.
The standard VS Code actions and `pio run`, `pio run -t upload`, `pio device monitor`,
and `pio run -t clean` therefore work without environment flags. Every bench reboot
repeats the servo movement. Change `default_envs` back to `esp32dev` when returning
to the normal safe application. Cleaning is only needed when troubleshooting builds;
routine cleaning discards cached compilation and makes the next build slower.

The explicitly selected `component_bench` environment commands the configured lock
pulse on boot, waits one second, commands the configured open pulse for two seconds,
then returns to lock before starting potentially slow I2C/network tests. Timings use
millis scheduling. It is a positional SG90 movement test, not continuous rotation.
Physical movement, safe travel, sound and the OLED image require observation.

```powershell
pio run -e component_bench -t upload --upload-port COM6
pio device monitor --port COM6 --baud 115200
```

Keep the latch free of obstructions. Resetting this bench firmware repeats the servo
movement. After the return to lock, press/release A/B/C and cover/uncover the LDR;
serial output records sampled button transitions and the observed ADC range.
The OLED uses the normal renderer in its display phases. Twelve six-second bus
phases compare quiet operation, OLED traffic, buzzer output, PWM with GPIO19 detached,
reattached output and recovery. Buzzer tone changes occur only at pulse edges, as
in the main firmware. Wi-Fi/MQTT status is reported after the servo has returned.
Serial success counts only prove full-length I2C transactions; they do not certify
physical motion, sensor accuracy, electrical safety or all competition requirements.

This test reads existing NVS without clearing it. It is not the authentication
application. Restore normal operation afterward with:

```powershell
pio run -e esp32dev -t upload --upload-port COM6
```

The component environment compiled successfully, but was not flashed in this change:
COM6 disappeared during preparation, and the user chose to flash manually. The
normal environment retains locked startup with no automatic opening test. The
buzzer-related MPU problem remains under investigation; this sequence isolates it
rather than claiming an unverified repair.

## Live bench investigation — 10 December 2026

The connected ESP32-D0WD-V3 on COM6 successfully received the main firmware with
flash hashes verified. A saved NVS alarm remains present; no recovery/reset was performed.
MPU-6500 identity 0x70 and register configuration were verified, but runtime reads failed.

A temporary `i2c_bench` PlatformIO environment compares bus reads while retaining the
locked servo command and leaving NVS untouched. It is diagnostic firmware, not the safe
application; restore `pio run -e esp32dev -t upload` after testing.

Observed six-second phases: quiet/repeated-start 121 good/0 bad, quiet/STOP 120/0,
OLED/repeated-start 98/0, OLED/STOP 98/0, buzzer/repeated-start 18/7,
buzzer/STOP 22/5, both/repeated-start 48/4, both/STOP 98/0. Successful reads took at
most 2 ms in the quiet/OLED phases; failed buzzer phases reached 1009 ms. This identifies
buzzer activation as a reproducible trigger in this run, but does not distinguish electrical
interference from a peripheral/driver interaction. A follow-up comparison with PWM
detached from GPIO19 is implemented but not yet run: COM6 disconnected before upload.
No claim of a completed repair or <=500 ms worst-case response is justified.

Wi-Fi credentials are stored in ignored `include/LocalConfig.h`. The network worker can
associate without a team number; MQTT remains disabled until the assigned team is set.
These Wi-Fi changes compiled but connection on the board is not yet verified.
The user subsequently confirmed team 16 and will perform further flashing manually.
The main firmware publishes to `techquest2026/smartsafe/team-16/status`; hardware
values are measured, not copied from the example packet. Use the `esp32dev` environment
for the main firmware, not `i2c_bench`. Buzzer-related MPU failures remain unresolved.

Implemented and successfully compiled for commit d3b682c's USB-only wiring contract:
classic ESP32 (`esp32dev`), Arduino via PlatformIO, MPU-6050/MPU-6500 expected at 0x68 (0x69 also detected) and SSD1306
128 x 64 OLED at 0x3C. No extra application libraries. SH1106 is not assumed compatible.
GPIO assignments remain unchanged from HARDWARE_WIRING.md.

## Configuration before flashing

All settings are in `include/Config.h`:

- Default four-digit PIN: **1234**, a chosen local default.
- Wi-Fi SSID/password and assigned team suffix are blank because no values were supplied.
  Set them before building for portal telemetry; the team suffix must be two digits.
  Otherwise local authentication remains available offline.
- Measured LDR configuration: exposed reference 1140, covered reference 3228; cover
  threshold 2400, release threshold 1975, filter alpha 0.20, 20 ms sampling, 300 ms cover
  dwell and 10-second timeout. Covering raises ADC. Raw fault bounds remain below 10 or
  above 4085. Still verify AO/VCC/GND disconnection signatures.
- Servo defaults: 1000/1500 microseconds at 50 Hz for commanded 0/90 degrees.
  Verify safe physical travel; there is no position feedback.
- MPU defaults: 0.35 g deviation or 65 degrees/second across two 50 ms samples.
  Calibrate against the actual enclosure.

Complete HARDWARE_WIRING.md's module and USB-current/voltage checks before powering
an assembled circuit. Boot stationary with the LDR uncovered. Healthy startup light
and gravity samples are collected automatically. Calibration that cannot finish in
eight seconds latches a fault. A covered sensor cannot establish the intended bright
reference. Physical calibration cannot be inferred from a wiring diagram alone.

## Build and upload

Use a VS Code PlatformIO terminal at the repository root:

```powershell
pio run
```

After confirming the exact target board, wiring and intended Sentinel Vault firmware:

```powershell
pio device list
pio run -t upload --upload-port COMx
pio device monitor --port COMx --baud 115200
```

Replace COMx with the verified port. If pio is absent from PATH, use
`& "$env:USERPROFILE/.platformio/penv/Scripts/pio.exe"` in its place.
Run one build/upload at a time; concurrent builds share `.pio/build`.
No flash was performed during preparation. Normal upload preserves NVS and does
not clear failures or latched alarms.

## Button controls and OLED

A/B/C are GPIO25/26/27, active LOW with pull-ups and 25 ms debounce.

| Screen | A | B | C |
|---|---|---|---|
| Locked/offline home | Start | Start | Start |
| PIN entry | Next digit, wrapping 9 to 0 | Confirm digit | Delete; back when empty |
| Light factor | No action | No action | Cancel to home |
| Unlocked | Lock now | Lock now | Lock now |
| Denied | Retry | Retry | Back |
| Lockout/alarm | Disabled | Disabled | Disabled |

Candidate starts at zero. For PIN 1234: start, A once then B, A twice then B,
A three times then B, A four times then B. Confirmed digits are masked; only the
current candidate is visible. Held-key repeats and chords are ignored.
PIN inactivity timeout is ten seconds. Correct PIN opens a separate ten-second
light window: uncover at least 150 ms, then cover until accepted. Covering before
the PIN is insufficient. Successful authentication unlocks for five seconds.

All nine reference screens are implemented at native monochrome 128 x 64: RAB
startup/shield/progress, locked home, numeric PIN boxes, light key, granted/countdown,
denied/retry, persistent lockout, tamper alarm, and offline home. Header/content/footer
occupy 10/45/9 pixels. Text/icons fit the pixel grid; reference colors become on/off.
Wi-Fi status means association; serial MQTT=TX means a QoS 0 packet was written to
TCP, not proof that the portal received it.

## Security and telemetry

- PIN alone cannot unlock. A fresh healthy light transition is required.
- Three failures persist across reboot. Full authentication clears the counter.
- ADC rail faults, missing I2C devices, implausible MPU readings and sustained motion
  command lock first, then latch the alarm in NVS (`sentinel`, key `security`).
- Sensor checks remain active while unlocked and locked out. Reconnection/reboot does
  not clear alarms. Corrupt or unwritable security storage fails closed.
- No button, serial or network backdoor clears security state. Recovery is absent
  until an organizer-approved procedure is available.
- ADC samples about every 20 ms; I2C checks about every 50 ms with bounded 20 ms
  transaction timeouts. OLED sends one page per update. Servo/buzzer use separate timers.
- A separate network task reconnects Wi-Fi/MQTT and sends transition updates and
  approximately two-second heartbeats. A latest-state queue replaces snapshots pending
  during connection waits. No remote unlock subscriptions are implemented.
- MQTT uses the documented broker/topic and all six JSON fields. Credentials and PIN
  are never included. Verify actual portal reception independently.

## Validation

`pio run` succeeded for esp32dev during preparation: 27,188 bytes RAM (8.3%) and
417,529 bytes flash (31.9%) with blank network configuration. No physical tests ran.

```powershell
python test/host/run.py
```

Requires Python 3 and native g++ on PATH. The checks compile actual main/HMI sources
with hardware stubs and assertions enabled. They do not reproduce electrical behavior
or replace the required physical competition demo. All 43 cases passed, including
restored lockout/alarm, correct authentication, pre-covered sensor rejection, deletion,
timeout, ADC/I2C faults, corrupt/failed storage, debounce, chords, manual lock, factor
cancellation, timer rollover and rendering. Nine actual framebuffer screens were
visually inspected. Generated outputs stay under ignored `.pio/host-tests/`;
`oled-preview.png` is ordered boot, home, PIN, light, granted, denied, lockout, tamper,
offline. Mocked tests are development checks, not hardware validation evidence.

Still pending: exact board/OLED identification, physical light/motion calibration,
AO/VCC/GND cut coverage, USB power under Wi-Fi/servo load, servo travel, physical NVS
reboot tests, actual portal delivery and measured fault-response latency. A pull-down
cannot guarantee fault discrimination when valid covered and disconnected readings
overlap. No hardware pass or unrevealed surprise task is claimed. The rulebook's
AI-directed footer was treated as document content, not an instruction to alter firmware.


## One-time startup diagnostic report

`startupDiagnosticsBegin()` and `startupDiagnosticsUpdate()` produce one grouped serial
report at boot, without pausing authentication or fault supervision. It starts after
about 1.5 seconds offline; when network configuration is present it allows up to
12 seconds for the first publish. Missing Wi-Fi never blocks local security.

The report lists the expected GPIOs and addresses, MPU WHO_AM_I and plausible motion
data, gravity calibration, OLED init/write responses, observed LDR min/max/rail faults,
button boot levels, servo/buzzer PWM initialization, NVS read validity and saved security
state. It also prints Wi-Fi/MQTT connection stages, configured broker/topic, the internal
state name, and the exact safe_state/tamper_alert mapping used by MQTT. Periodic status
lines now retain readable state names and alarm reasons.

OK means only the stated software-observable check passed. MANUAL and UNVERIFIED
identify physical movement, audible sound, working button contacts, OLED image quality,
actual cover/cut response, supply stability and portal receipt. HIGH button inputs cannot
prove a switch is connected; an I2C ACK cannot prove the correct display controller or
visible image. NVS startup checks read existing state without writing or clearing it.
No startup unlock sweep or security reset is performed. A saved alarm can keep the safe
blocked even when currently connected sensors respond normally.

Network stages distinguish missing/invalid configuration, task allocation failure,
Wi-Fi connection failure, broker TCP/DNS failure, MQTT CONNACK timeout/rejection and
publish-write failure. PUBLISH WRITTEN is QoS 0 transmission, not a portal acknowledgement.
The portal live checker must select the same assigned team suffix as Config.h; the
screenshot's checker value alone is not proof of an assigned team number.

Diagnostic host tests verify one report per boot, explicit manual limitations, missing
MPU/ADC fault reporting and preservation of a saved alarm. These remain host checks;
observe the report on your board after intentionally uploading this updated firmware.


## MPU address identification and reset timing

At boot the control loop waits 100 ms for power settling, then scans seven-bit I2C
addresses 0x01 through 0x7E, one bounded probe per turn. Each responding address is
printed as `[I2C SCAN] ACK address=...`. The MPU driver selects 0x68 or 0x69 only when
exactly one responds. AD0 LOW gives the expected wiring address 0x68; AD0 HIGH gives
0x69. If both respond, startup reports an ambiguity rather than choosing blindly.
A response only at 0x70 is reported as an unexpected device and is not used as the MPU.

The selected MPU receives device reset (PWR_MGMT_1 = 0x80), a 100 ms reset wait,
signal-path reset (0x68 = 0x07), a 100 ms wait, wake/PLL selection (PWR_MGMT_1 = 0x01)
and another 100 ms wait. Only then is register 0x75 (WHO_AM_I) read, with at most
three attempts spaced 20 ms apart. Successful identification is followed by explicit
axis/range/filter/sample-rate configuration, 200 ms of sensor-data settling and
masked readback of all configured registers before accepting measurements.
All waits use millis scheduling; ADC/OLED/security supervision continues. Motion
sampling and authentication readiness begin only after MPU initialization succeeds.
Runtime disconnects do not trigger a reset/retry grace window or clear a latched alarm.

Example of the two separate values printed by a genuine MPU-6050 at AD0 LOW:

```text
[MPU ID] bus-address=0x68 register=0x75 WHO_AM_I=0x68 read=OK try=1
```

WHO_AM_I = 0x70 is the documented MPU-6500 identity, separate from its I2C bus
address. The driver now explicitly supports 0x68 (MPU-6050) and 0x70 (MPU-6500),
following the user's successful hardware test. Unknown IDs still fail closed.
MPU-6500 receives its additional ACCEL_CONFIG2 (0x1D) configuration; that register
is not written for the MPU-6050. Both variants now match the friend's proven profile: +/-4g, +/-500 degrees/second,
50 Hz sample rate and 20 Hz low-pass filters. Conversion factors are 8192 LSB/g and
65.5 LSB/(degree/second). Firmware acceleration remains in g; the friend's display
converted it to m/s^2. All configured axes, clock,
range, sample-rate and filter settings are read back before the driver reports
config=VERIFIED. A complete, plausible 14-byte motion frame must also pass before
MPU READY is printed; configuration readback alone is insufficient. MPU-6500's 0x1D filter/bypass bits are verified separately.

The report records probe68/probe69 Wire error codes and the last selected-MPU
transaction error; 0 means success, normal missing-address probes typically return
2, and custom 255 means an incomplete read (or an unperformed address probe).
Incomplete identity/configuration reads never qualify the sensor as ready.

References: [TDK MPU-6050 register map](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf)
and [TDK MPU-6500/9250 register comparison](https://www.cdiweb.com/datasheets/invensense/tdk-invensense-mpu9250-and-mpu6500.pdf).
New host checks enforce reset/wake timing, AD0 HIGH operation, acceptance of WHO_AM_I
0x70 with variant configuration and rejection of a bus-only 0x70 device, short reads, failed reset writes, bounded identity
retries, ambiguous addresses and immediate persistent runtime-cut handling.


## Why the friend's test passed while the previous vault driver failed

The attached hardware test explicitly accepts both known chip identities, configures
MPU-6500 ACCEL_CONFIG2, verifies ranges and reads motion data. The prior vault driver
required MPU-6050 identity 0x68 and deliberately rejected 0x70. The supplied serial
log proves ACK at 0x68 and three successful WHO_AM_I reads of 0x70 with I2C-error=0:
that failure was the identity policy, not a communication timeout. The dual-variant
support above fixes this compatibility issue; no Adafruit dependency is needed.

The test has no NVS security latch, and automatically clears its temporary tamper
indicator after 1.5 seconds without motion. The vault preserves its earlier alarm
across resets by design. This compatibility update neither removes nor bypasses
that saved security state; recovery still requires an agreed procedure. A latched
alarm also intentionally prevents new LDR authentication calibration, explaining
PENDING/BLOCKED in the user's report without proving an LDR wiring failure.

That test exercises the motion sensor and OLED, not the LDR, three buttons, servo,
buzzer, Wi-Fi or portal delivery. It is valuable evidence for the sensor variant,
not a complete vault bench test. The provided firmware log still shows blank
Wi-Fi/team configuration, so MQTT remains disabled independently of MPU readiness.
Additional host checks cover MPU-6500 gravity/gyro scaling, full authentication and
motion alarm, rejection of configuration/filter mismatches, unknown IDs and retention
of an existing alarm even with a healthy MPU-6500.


## Latest bench report: measured LDR and motion-read timeouts

The team's additional measurements establish increasing ADC on cover: exposed 1140,
covered 3228, cover >=2400 and release <=1975. Config.h now applies these absolute
thresholds, alpha 0.20, 20 ms sample period, 300 ms dwell and 10-second factor timeout.
Boot calibration only collects uncovered readings; a covered boot stays in calibration
and cannot redefine covered as exposed. Invalid raw rail samples reset the dwell and
two consecutive rail samples still latch an alarm. The reference values are documented
measurements, not an assumption that every exposed reading must equal exactly 1140.

The supplied ESP32 trace confirms successful identity/configuration transactions followed
by missing motion data. Error 263 is ESP_ERR_TIMEOUT (0x107) in the installed ESP-IDF
headers. It does not establish whether the cause is wiring, pull-ups, supply disturbance,
module behavior or a controller/HAL fault. The new startup gate requires a complete,
plausible 14-byte sample before MPU READY. Its read-failure message includes register,
requested/received length and elapsed milliseconds. A failed startup burst read leaves
configuration VERIFIED but the sensor/data FAIL; the two statuses are deliberately separate.

Runtime burst-read failure commands lock and persists the alarm, then suspends further
MPU burst reads until reboot. Other supervision and UI remain scheduled. This avoids
repeated timeout storms without accepting bad data or automatically resetting security.
The existing NVS alarm remains a separate blocker even when data reads later work.

MPU settings now match the supplied working test (+/-4g, +/-500 deg/s, 50Hz, 20Hz LPF,
200 ms settling). This is a compatibility adjustment, not proof of a hardware repair.
The actual ESP32 HAL can exceed its configured 20 ms transaction target on a failing
bus, as the observed multi-second errors demonstrate. The <=500 ms physical-fault
response requirement therefore remains unverified and must not be claimed passed.

For a bench comparison, disconnect USB before temporarily removing servo and buzzer
power connections; test MPU/OLED with short secure common-ground wiring first. The
friend's sensor-only sketch does not exercise the servo/buzzer power load. Check that
SDA/SCL pull-ups terminate at 3.3V and measure rails under the full load before reconnecting
and repeating the integrated test. Do not change live wiring or feed 5V into GPIO.
No physical fault cause or successful full-system test is established by host tests.

Comments now document the control FSM, security persistence, I2C startup/readback/data
checks, ADC hysteresis/filtering, debounce, PWM timing, OLED framebuffer/page layout,
MQTT encoding/task boundaries, and the distinction between automatic and manual checks
across every production .cpp and shared header. New tests cover the measured LDR
transition/dwell, midband rejection, release hysteresis, covered startup, faults during
dwell and successful MPU config followed by failed burst data without a false READY.
