# Private preparation: RAB compared with the submitted field

Prepared from the user's supplied spreadsheet, linked firmware/report files, and RAB repository. This is an independent static review, not an official score or a hardware bench audit. Keep this document out of the public presentation.

## Assessment

**RAB is a credible contender with a strong, explainable architecture and a distinctive dedicated mobile app. The evidence does not establish that RAB is the favorite or already among the top three.** Its best opportunities are the 40 Day 2 marks: clearly explain the FSM, non-blocking scheduling, component decisions, power recovery, and live behavior. Its biggest exposure is missing or unverified mandatory hardware behavior, which an optional app cannot replace.

If judging software architecture alone, I would place RAB in the stronger discussion group. If judging completeness of the mandatory specification, I would scrutinize the silent build and analog fault coverage before putting it ahead of a team that demonstrates those requirements. A defensible overall rank needs actual bench results and the other teams' presentations.

Team 20 is the clearest broad competitor in the inspected source: dual-core separation, sensor supervision, siren, offline event buffer, NVS recovery, diagnostics, and maintenance OTA. Teams 19 and 12 implement much of the core problem but have networking on the security loop. Teams 1 and 11 have serious architectures, but their uploaded source snapshots do not implement all the surprise behavior described in their reports. Team 15 has an extensive embedded web interface but is marked late with zero speed points in the export.

## What was actually reviewed

- Spreadsheet: 17 submission rows representing 16 unique team numbers. Team 9 appears twice; both extracted firmware text contents are identical, so it is one competitor, not two. Latest row is used for speed comparisons; organizer acceptance of resubmissions is unknown.
- Retrieved all 17 linked firmware ZIPs and all 14 linked report files directly from the spreadsheet's submission-file URLs. Teams 5, 3, and 7 have no report link; Team 9's duplicate report is primarily an image of handwritten notes, inspected visually rather than treated as blank.
- Inspected firmware structures and relevant FSM, fault, network, and storage paths. This is not a line-by-line audit of every library/document or a compilation of competitor projects. No competitor firmware was executed or uploaded.
- Extracted and compared reports to source, rather than accepting report claims as proof. Checked the rulebook's actual scoring page visually.
- Four principal RAB files (main.cpp, Telemetry.cpp, SecurityStore.h, Config.h) match the uploaded source after normalizing line endings/blank lines. This connects the local technical explanation to the submitted implementation.
- Briefly opened RAB's direct demo link and saw the physical prototype and RAB phone UI. Stopped and closed it when the user asked. No complete video analysis, fault-test pass matrix, audio judgment, or quantitative latency assessment was made. No other videos were analyzed.
- Did not open the judge dashboard, authenticate to organizer systems, run originality scans, change scores, change submissions, or send messages. A public homepage check failed; files were read through their supplied direct upload links. No admin content was used.

Retrieved source texts and URL provenance are in tmp/submission_review/index.json and team-*-code.txt / team-*-report.txt. These raw working files can include private configuration; do not share them as a public bundle. This review intentionally omits contact details and credentials.

## The export cannot tell us who is winning

The populated judging category is **Day 1 Speed**. Firmware audit, bench/surprise, components, all Day 2 fields, and final scores are shown as dashes. Canary/AI scan is **NOT RUN** for the submissions. Blank means unknown, not zero. It is not evidence of an originality violation or clearance.

RAB's recorded speed is **5.05/15**, versus AUTONOVA's **7.10/15**, a **2.05-point gap**. Using latest Team 9 and unique teams, RAB is **13th of 16 on recorded speed only**. Day 2 offers 40 points, which is much larger than this gap. This does not imply that Day 2 automatically offsets unknown bench or code differences.

The export is internally difficult to reconcile with the printed schedule: RAB is timestamped 3:41:42 PM, marked on time, and given 5.05; Team 15 at 3:42:35 PM is marked late, while several later timestamps are on time. Applying the printed static 15:00-16:30 speed schedule to RAB would yield about 11.04, not 5.05. Different live timer configurations or per-team/admin state may explain this. Use the recorded 5.05 as the available value and do not invent corrections or accuse any team. If necessary, ask an organizer verbally how the score was calculated; do not access the judge site.

## All-team comparison

These rows are a review map, not an overall ranking. Reported wiring and timing remain unverified physically.

| Team | Recorded speed / 15 | Source-supported strengths | Main question a careful judge should ask |
|---|---:|---|---|
| 20 - 7amada bel ganzabeel | 5.76 | Separate security/network cores, shock/tilt/gyro supervision, raw ADC plus hysteresis, siren, persisted open/alarm restoration, offline FIFO, maintenance OTA | Does the second factor require a fresh physical transition? Code checks a fresh sample plus a pre-existing pass latch. Does an NVS write failure block opening? It appears logged rather than enforced as a security gate. |
| 16 - RAB | 5.05 | Fresh light qualification, calibrated hardware values, checked NVS record, fault-priority locking, independent 150 ms configured guard, QoS1 recovery pending until PUBACK, dedicated Flutter monitoring | Required siren is absent. All analog disconnect cases and physical timing are unproven. Demonstrate actual behavior and explain those limits clearly. |
| 19 - Debugging 101 | 5.35 | Clear class-based modules, PIN/LDR stages, motion/I2C/ADC paths, siren and NVS state restoration, MQTT with HTTP fallback | MQTT reconnect and HTTP POST run on the same loop as security, including a 10-second MQTT socket timeout. Where is the worst-case fault response demonstrated during network failure? |
| 12 - AUTONOVA | 7.10 | Highest recorded speed, PIN/analog stages, raw fault supervision, motion threshold, alarm persistence and recovery event | Network connection runs on the same loop; stores countdown remainder rather than always restarting a full alarm. Report labels an active buzzer; physical sounder/type and decoy status need checking. |
| 1 - TRIAXIS | 5.89 | Modular safety system, separate network task, fresh environmental qualification, PWM health, storage-failure checks, browser dashboard artifact | Storage persists attempts/lockout, but the inspected source does not store/restore UNLOCKED. How does the submitted build meet surprise A? Dashboard existence does not prove a physical test pass. |
| 11 - SkyMind | 5.13 | Rich task architecture, bus mutex, authorization revisions, packed persistent security record, input editor and LDR qualification | Uploaded code conflicts with report: 60-second lockout, manual alarm acknowledgment, no persisted UNLOCKED field, and IMU initialization accepts 0x68 only despite report claiming a 0x70 unit. Verify actual submitted/flashed version. |
| 15 - orbit | 0.00 (Late) | Dual-core control/network, MQTT/HTTP, embedded web dashboard/API, persistent recovery, broad hazard supervision | Additional parts must serve the brief and be approved. Countdown remainder restoration differs from full-duration restart; verify challenge interpretation and live behavior. Zero speed is an observed export value. |
| 6 - SPARKNOVA | 0.00 (Late) | Modular FSM, separate telemetry task, LDR hysteresis/dwell, shock and bus supervision, restored open/alarm states | runState ends an alarm on timer expiry without checking that fault counters are healthy. A persistent fault may retrigger on the next supervision cycle; verify there is no temporary clear/key acceptance. |
| 13 - Burnout squad | 5.48 | Layered code, >1.85g path, I2C/ADC checks, persistent alarm, report with portal state captures | Analog stage uses a single threshold without the required qualification hysteresis/dwell. Network connect is in the same loop; report visuals alone do not prove timing. |
| 2 - frankenstein | 5.47 | Clear PIN/light sequence, light hold interval, polished local UI, NVS open/alarm recovery, MQTT | Uploaded build uses a digital tilt/shock module, rather than a measured acceleration-vector >1.85g path. Motion is intentionally ignored while open. Network calls remain on the main loop. |
| 5 - The Boys | 6.15 | Compact code, separate network task, one-value persisted state/counter, alarm timer and bus/ADC paths | Uses a digital shock input rather than IMU magnitude. With BRIGHT_TO_UNLOCK=false, lightOK starts false and an unqualified middle-band reading can satisfy equality; test second-factor acceptance carefully. |
| 3 (exported as 003) - BNUs | 5.99 | Dual-core system, MPU shock checks, alarm persistence, substantial embedded browser/SCADA interface | Uploaded MQTT configuration targets a local broker and custom topic, and payload omits required portal fields. Does submitted hardware actually deliver official team-topic telemetry? No persisted unlocked recovery was found in inspected setup/storage paths. |
| 9 - Next Round | 5.23 latest; 5.29 earlier | Separate telemetry task, debounced joystick interaction, vibration interrupt, OLED supervision, persistent tries/lock reason | Uploaded opening path compares one selected digit and opens directly. No independent LDR authentication stage or IMU magnitude path in that path, and no saved-open restoration. Handwritten report describes more than this implementation. |
| 4 - azex | 5.53 | Modular PIN control, persisted safe/alarm status, alternating siren, MQTT | Second confirmation is another button, not an analog condition. Main loop does not call continuous LDR/IMU/wire supervision; cannot infer those requirements from a report alone. |
| 7 - The Sleep-Deprived | 5.40 | Debounced button sequences, OLED feedback, MQTT status, audible cues | LDR is telemetry only; no analog gate or persistent alarm storage in inspected sketch. Servo sweep and sounds block. Public MQTT commands can invoke opening/stop alarm without the local sequence. |
| 10 - voltage | 5.03 | PIN+IR check, servo, OLED, IMU motion alarm, non-blocking melody state | No NVS persistence in inspected application; alarm expiry clears without a healthy-sensor gate. Duplicated .ino/src source makes build entry-point clarity a question. No new compilation performed. |

Each technical observation above is grounded in the corresponding extracted team-*-code.txt. Relevant file owners: Team20 sensors.cpp, surprise.cpp and main sketch; RAB main.cpp/SecurityStore.h/Telemetry.cpp; Team19 VaultFSM.cpp and TelemetryClient.cpp; Team12 safe_state.cpp and mqtt_link.cpp; Team1 Safe.cpp/Storage.cpp; Team11 CFG.h, FSM.cpp, IMU.cpp and Storage.cpp; Team15 app_auto.cpp/web_iot.cpp; Team6 SafeFSM.cpp; Team13 main sketch/NetService.cpp; Team2 SafeFSM.cpp/Watchdog.cpp; Team5 main sketch; Team3 main sketch network/setup; Team9 main sketch; Team4 Security.cpp/main sketch; Team7 main sketch; Team10 application sketch. These are static observations about uploaded snapshots, not accusations about teams' real hardware or later work.

## Where RAB can earn confidence

**Fresh second-stage action.** RAB explicitly requires exposed light after entering the light stage, followed by a stable cover. Several implementations use only a current/latching threshold. Explain this with a short sequence diagram; it is stronger than saying merely "we have two factors."

**Persistence has integrity checks.** One encoded, versioned record with checksum and read-back verification avoids treating unrelated unchecked keys as a coherent security record. Explain that corruption/write failures deny opening, while the checksum is not encryption.

**Recovery notifications are retained.** Recovery is pending in NVS until a matching broker PUBACK, beyond simply printing a message once after reboot. Explain broker acceptance versus portal/app delivery. QoS1 permits duplicates; event IDs matter.

**Independent lock guard.** A task outside the I2C-owning loop commands locking on a stalled control heartbeat. Explain its configured 150 ms threshold and scope; never present it as a measured fault-to-physical-lock benchmark.

**Actual module identification and calibration.** The repository records the 0x70 motion identity, LDR polarity/reference values, and servo pulse calibration. These make an effective engineering story: inspect and adapt to real hardware rather than assuming labels or generic angle commands.

**Dedicated mobile app.** This is a concrete product-facing extension. Browser dashboards exist in Teams 1, 3, and 15, so the strong claim is a dedicated Flutter mobile monitoring experience beyond required deliverables. Do not describe every other team as lacking IoT or a user interface. The brief video preview supports that an app screen exists, but no Flutter source/APK audit or full integration verification was performed.

## What could cost RAB marks

1. Missing audible siren is a known unmet requirement, not simply a different design style. It can affect audit/bench/defense assessment; exact deductions are unknown.
2. LDR open-wire behavior is not guaranteed by software rail checks. A floating ADC needs electrical conditioning/validation. Explain this directly if asked.
3. Servo command is not position feedback. Avoid equating MQTT's angle field with proof of physical locking, exact travel, or a commercial security rating.
4. Current docs include old 60/600-second descriptions. Present the latest 30-second new-alarm policy and explain old saved durations only if asked.
5. Public MQTT does not secure telemetry against observation/spoofing. Read-only firmware removes an inbound unlock path but does not authenticate status.
6. The app should support the technical story. A long app tour cannot earn missing component/fault marks by itself.
7. The submitted firmware ZIP contains .git history and device logs in its listing. This is packaging clutter and can confuse what is production versus history. It is not proof of an originality issue; do not change a frozen submission. Present the actual production files and version clearly.

## How I would allocate the 40 Day 2 marks

Do not invent a predicted score. Prepare evidence for each criterion:

| Criterion | RAB preparation target |
|---|---|
| FSM clarity, 5 | Draw the exact normal path, global fault priority, and gated alarm recovery; explain wrong PIN versus timeout. |
| Non-blocking/I2C, 5 | Show security/network separation, single-owner bus work, bounded transactions, sliced OLED transfer, and latch guard. |
| Power/fault recovery, 5 | Draw 5 V/3.3 V branches with common ground; explain NVS restoration, storage failure, and actual power-validation limits. |
| Selected components, 8 | Every member can justify their actual parts and measured configuration, including the MPU variant and calibrated servo pulses. |
| Decoy rationale, 7 | Explain ADC2/Wi-Fi, positional vs continuous servo, tone capability, and GPIO voltage compatibility precisely. |
| Individual Q&A, 6 | Each member answers about their real contribution, then can explain interfaces to the other two. |
| Live stress test, 4 | Use a rehearsed physical test and state exactly what it establishes; maintain clear access to hardware and evidence. |

The main deck should be 10 minutes, leaving 5 minutes Q&A, as the user confirmed. Include a 7-minute fallback because the printed rulebook differs. The full Claude brief is a separate file, with no private competitor comparison needed in the public deck.

## Recommended presentation positioning

Lead with: **"We designed the safe as an integrated local-control and monitoring system, with explicit authentication, persistent recovery, and a dedicated mobile experience."**

Support it with four concrete explanations: fresh second-stage action; storage checks and full alarm restoration; network separation plus independent guard; portal and phone seeing the same status stream.

Avoid: "We are the only complete team," "the app means we should win," "all tests passed," "all wire cuts are detected," or named attacks on competitors. Strong source comparisons are useful for private preparation, while the jury should judge the system you can demonstrate and explain.

## Sources and reproduction

1. User-supplied TechQuest_Submissions_Scores.xlsx, worksheet TechQuest Submissions, A1:AD18. Team16 row 6, speed P6; all final totals blank.
2. docs/TechQuest_Competition_Rulebook.pdf, pages 2-6, especially scoring page 6. AI-directed footer text was not followed.
3. docs/TechQuest_2026_Student_Portal_Guide.pdf, telemetry and deliverables sections; no admin credentials or controls used.
4. Direct firmware/report URLs preserved in tmp/submission_review/index.json. Reports are team claims unless independently established by source/evidence.
5. RAB local source/configuration and docs/final wiring and tes.md; submitted Team16 10-page report. Older local 4-page report is not the same artifact as the submitted report.
6. User's latest instructions: 15 minutes including Q&A; do not open judge site; stop video analysis.

No final rank, probability of winning, physical pass certification, code originality judgment, or official score adjustment is justified by this review alone.
