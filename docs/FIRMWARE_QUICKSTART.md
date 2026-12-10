# Sentinel Vault firmware quick start

Implemented and successfully compiled for commit d3b682c's USB-only wiring contract:
classic ESP32 (`esp32dev`), Arduino via PlatformIO, MPU-6050 at 0x68 and SSD1306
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

`pio run` succeeded for esp32dev during preparation: 26,996 bytes RAM (8.2%) and
410,385 bytes flash (31.3%) with blank network configuration. No physical tests ran.

```powershell
python test/host/run.py
```

Requires Python 3 and native g++ on PATH. The checks compile actual main/HMI sources
with hardware stubs and assertions enabled. They do not reproduce electrical behavior
or replace the required physical competition demo. All 19 cases passed, including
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
