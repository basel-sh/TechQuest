# Sentinel Vault firmware quick start

Implemented and successfully compiled for commit d3b682c's USB-only wiring contract:
classic ESP32 (`esp32dev`), Arduino via PlatformIO, MPU-6050 expected at 0x68 (0x69 also detected) and SSD1306
128 x 64 OLED at 0x3C. No extra application libraries. SH1106 is not assumed compatible.
GPIO assignments remain unchanged from HARDWARE_WIRING.md.

## Configuration before flashing

All settings are in `include/Config.h`:

- Default four-digit PIN: **1234**, a chosen local default.
- Wi-Fi SSID/password and assigned team suffix are blank because no values were supplied.
  Set them before building for portal telemetry; the team suffix must be two digits.
  Otherwise local authentication remains available offline.
- LDR defaults: covering lowers ADC, delta 250, hysteresis 100, uncovered dwell 150 ms,
  covered dwell 300 ms, raw fault bounds below 10 or above 4085. Verify actual polarity,
  healthy range and AO/VCC/GND disconnection signatures.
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

`pio run` succeeded for esp32dev during preparation: 27,172 bytes RAM (8.3%) and
416,313 bytes flash (31.8%) with blank network configuration. No physical tests ran.

```powershell
python test/host/run.py
```

Requires Python 3 and native g++ on PATH. The checks compile actual main/HMI sources
with hardware stubs and assertions enabled. They do not reproduce electrical behavior
or replace the required physical competition demo. All 32 cases passed, including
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
axis/range/filter/sample-rate configuration and 100 ms of sensor-data settling.
All waits use millis scheduling; ADC/OLED/security supervision continues. Motion
sampling and authentication readiness begin only after MPU initialization succeeds.
Runtime disconnects do not trigger a reset/retry grace window or clear a latched alarm.

Example of the two separate values printed by a genuine MPU-6050 at AD0 LOW:

```text
[MPU ID] bus-address=0x68 register=0x75 WHO_AM_I=0x68 read=OK try=1
```

WHO_AM_I = 0x70 is the documented MPU-6500 identity, not the MPU-6050's bus address.
It remains an explicit ID mismatch after reset; changing an address constant would
not convert that device into an MPU-6050. Verify the physical module and official
component approval before adding another sensor driver. The report also records
probe68/probe69 Wire error codes and the last selected-MPU transaction error; 0 means
success, normal missing-address probes typically return 2, and the custom 255 marker
means an incomplete read (or an unperformed address probe). No ID is accepted after
an incomplete read.

References: [TDK MPU-6050 register map](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf)
and [TDK MPU-6500/9250 register comparison](https://www.cdiweb.com/datasheets/invensense/tdk-invensense-mpu9250-and-mpu6500.pdf).
New host checks enforce reset/wake timing, AD0 HIGH operation, rejection of WHO_AM_I
0x70 and a bus-only 0x70 device, short reads, failed reset writes, bounded identity
retries, ambiguous addresses and immediate persistent runtime-cut handling.
