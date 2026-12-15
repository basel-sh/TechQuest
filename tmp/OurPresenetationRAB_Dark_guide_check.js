

'use strict';

const icon=(id,cls='')=>`<svg class="${cls}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><use href="#i-${id}"/></svg>`;

const use=(id,x,y,size,color='#00a9d6')=>`<g color="${color}" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><use href="#i-${id}" x="${x}" y="${y}" width="${size}" height="${size}"/></g>`;

const reveal=(n,html)=>`<div class="reveal" data-step="${n}">${html}</div>`;

const svg=(inner,label,view='0 0 1400 520')=>`<svg class="svg" viewBox="${view}" role="img" aria-label="${label}">${inner}</svg>`;

const disc=(id,color)=>`<div class="icon-disc" style="--color:${color}">${icon(id)}</div>`;

const node=(x,y,id,title,detail,color='#00a9d6',step=0)=>`<g ${step?`class="reveal" data-step="${step}"`:''}><circle cx="${x}" cy="${y}" r="48" fill="${color}"/>${use(id,x-23,y-23,46,'#fff')}<text x="${x+75}" y="${y-4}" class="label">${title}</text><text x="${x+75}" y="${y+28}" class="small muted">${detail}</text></g>`;

function heroArt(){return svg(`<defs><pattern id="grid-cover" width="50" height="50" patternUnits="userSpaceOnUse"><circle cx="3" cy="3" r="2" fill="#24475c"/></pattern></defs><circle cx="440" cy="350" r="285" fill="#122b40"/><circle cx="440" cy="350" r="240" fill="url(#grid-cover)"/><g fill="none" stroke="#2d536a" stroke-width="2"><path d="m230 225 190-90 230 80-30 260-220 130-180-170zM230 225l390 250M420 135l-20 470M220 435l430-220"/><circle cx="440" cy="350" r="315" stroke-dasharray="4 16"/></g><g transform="translate(175 198)"><rect x="16" y="18" width="330" height="330" rx="35" fill="#193e53"/><rect width="330" height="330" rx="35" fill="#00a9d6"/><rect x="26" y="27" width="278" height="276" rx="23" fill="#14293d"/><rect x="55" y="57" width="154" height="65" rx="8" fill="#173f52"/><text x="132" y="100" text-anchor="middle" font-size="29" fill="white" class="white">• • • •</text><circle cx="133" cy="213" r="57" fill="#18394d" stroke="#00a9d6" stroke-width="8"/><circle cx="133" cy="213" r="16" fill="#f78b63"/><path d="M133 180v66m-33-33h66" stroke="#f78b63" stroke-width="10" stroke-linecap="round"/><g fill="#2f6077"><circle cx="248" cy="171" r="12"/><circle cx="248" cy="211" r="12"/><circle cx="248" cy="251" r="12"/></g><rect x="-7" y="140" width="15" height="55" rx="4" fill="#163e52"/><rect x="-7" y="220" width="15" height="55" rx="4" fill="#163e52"/></g><path d="M489 245q55-85 106-37" stroke="#f4c83d" stroke-width="7" fill="none" stroke-linecap="round"/><path d="M493 262q43-62 82-30" stroke="#f4c83d" stroke-width="7" fill="none" stroke-linecap="round"/><g transform="translate(546 306) rotate(9)"><path d="M13 233c-26 20-46 5-52-16l-24-85c-7-20 14-30 25-11l17 32V55c0-22 27-22 27 0v69l8-12c12-14 29-5 29 7v-4c13-16 32-3 30 13 14-11 30 0 27 16l-11 67c-4 20-18 32-37 37v35H9z" fill="#f7a07c"/><rect x="-19" y="-15" width="133" height="229" rx="22" fill="#173f52"/><rect x="-10" y="-5" width="115" height="203" rx="13" fill="#14293d"/><rect x="22" y="-1" width="50" height="7" rx="3" fill="#173f52"/><rect x="3" y="31" width="90" height="63" rx="9" fill="#1b3f35"/>${use('lock',35,43,28,'#7fe0b3')}<path d="M3 123h89M3 147h65M3 170h78" stroke="#306278" stroke-width="12" stroke-linecap="round"/><path d="M3 262h79v90H3z" fill="#17485e"/></g><circle cx="620" cy="160" r="42" fill="#70b847"/>${use('shield',600,140,40,'white')}<circle cx="178" cy="135" r="36" fill="#f4c83d"/>${use('sun',160,117,36,'white')}<circle cx="147" cy="575" r="40" fill="#3785d5"/>${use('chip',126,554,42,'white')}<circle cx="702" cy="463" r="31" fill="#00a9d6"/>${use('wifi',686,447,32,'white')}`,'Concept illustration of a cyan safe connected to a mobile monitoring screen','0 0 800 740')}

const notesSource='Sources: RAB submitted firmware and technical report; include/Config.h; docs/final wiring and tes.md. Competition requirements: official rulebook, pages 2–6. Day 2 structure/timing: TechQuest_2026_10Min_Presentation_Guide.pdf, pages 1–3. Diagrams are original illustrations.';

const slides=[

{title:'Sentinel Vault',section:'The product',speaker:'A',seconds:30,short:15,steps:0,html:`<div class="cover-grid"><div class="cover-copy"><div class="eyebrow">TechQuest 2026 / Team 16</div><h1>Sentinel<br><span class="accent">Vault.</span></h1><p class="sub">A physical safe.<br>A connected view of its security.</p><div class="teamline">RAB</div><div class="members">Ali Mahmoud Ahmed <b>Firmware / FSM</b><br>Reem Khalid <b>Hardware / components</b><br>Basel Sherif <b>IoT / local HMI</b></div><div class="cover-tags threat-line"><span><i class="dot"></i>Threats: brute-force PINs, power-cut bypass,<br>shock / tilt, and sensor-wire faults.</span></div></div><div class="cover-art">${heroArt()}</div></div>`,notes:`<p>We are RAB, Team 16. Sentinel Vault combines a physical authentication sequence, persistent fault recovery, and a dedicated mobile monitoring application. Introduce the real prototype on the bench while this concept illustration establishes the story. Before the slot: prepare the laptop and prototype, connect Wi-Fi and verify real serial/mobile telemetry. The guide asks for deck lock by 09:45. Do not change locked Day 1 hardware after Parc Fermé. Do not open the judging website.</p><p>Confirmed ownership: Ali presents Firmware/FSM; Reem presents hardware connections, power/faults and component selection; Basel presents IoT telemetry, the mobile app and local HMI. Each engineer answers questions on their own subsystem.</p><p><b>Timing:</b> The newly supplied guide sets a strict ten-minute total: seven-minute pitch plus three-minute role-based Q&amp;A and stress test. This is the active rehearsal schedule. Introduce the threats as design targets; complete analog wire-cut coverage remains unverified.</p>`},

{title:'Components chosen for deliberate access',section:'Component rationale / 8 points',speaker:'A',seconds:45,short:25,steps:3,html:`<div class="body" style="margin-top:65px"><div class="three"><div style="--color:var(--cyan)">${disc('buttons','var(--cyan)')}<div class="step-no">01 / BUTTONS + OLED</div><h3>Decimal PIN editing</h3><p>Three debounced inputs.<br>Masked, immediate local feedback.</p></div><div style="--color:var(--yellow)" class="reveal" data-step="1">${disc('sun','var(--yellow)')}<div class="step-no">02 / LDR ON ADC1</div><h3>Fast, measurable gesture</h3><p>ADC1 works with Wi-Fi.<br>Hysteresis and dwell reject jitter.</p></div><div style="--color:var(--green)" class="reveal" data-step="2">${disc('open','var(--green)')}<div class="step-no">03 / POSITIONAL SG90</div><h3>Defined latch commands</h3><p>PWM selects a latch position.<br>Five-second automatic relock.</p></div></div>${reveal(3,`<div class="ribbon" style="margin-top:36px">MPU-family IMU: shock / tilt. Shared I²C OLED: local guidance. Each component serves a required function.</div>`)}</div>`,notes:`<p>Explain the complete local opening sequence. The three buttons implement a decimal PIN editor, rather than only three available symbols. Correct PIN advances to the second stage and does not itself authorize opening.</p><p>After entering the second stage, the LDR must be exposed for 150 ms, then covered for 300 ms using separate thresholds. The fresh transition prevents an already-covered sensor from satisfying a new session.</p><p>The environmental condition demonstrates the competition's required analog stage. It is not a secret or a cryptographically strong credential.</p>`},

{title:'One controller, purposeful components',section:'Hardware',speaker:'A',seconds:75,short:45,steps:4,html:`<div class="body" style="margin-top:23px">${svg(`<g fill="none" stroke="#3b7189" stroke-width="3"><g class="reveal" data-step="1"><path d="M470 95h115v160h45M470 260h160M470 425h115V265h45" class="signal-path"/></g><g class="reveal" data-step="2"><path d="M800 255h100V95h70M800 260h170" class="signal-path"/></g><g class="reveal" data-step="3"><path d="M800 265h100v160h70" class="flow"/></g></g><rect x="630" y="150" width="190" height="220" rx="23" fill="#173f52"/>${use('chip',682,180,85,'white')}<text x="725" y="308" font-size="32" text-anchor="middle" class="white" font-weight="800">ESP32</text><text x="725" y="342" class="small white" text-anchor="middle">Local security logic</text>${node(80,95,'buttons','Three buttons','PIN editing','#00a9d6',1)}${node(80,260,'sun','LDR on ADC1','Analog condition','#f4c83d',1)}${node(80,425,'motion','MPU-family IMU','Shock and tilt','#ed5964',1)}${node(1005,95,'servo','SG90 servo','Latch command','#70b847',2)}${node(1005,260,'display','OLED display','Local guidance','#3785d5',2)}${node(1005,425,'wifi','Wi-Fi / MQTT','Status publication','#00a9d6',3)}`,'Buttons, light and motion connect to ESP32; outputs serve latch, display and telemetry')}<div class="ribbon reveal" data-step="4" style="margin-top:3px;font-size:20px">Buttons 25 / 26 / 27 · LDR 34 (ADC1) · SG90 18<br>I²C 21 / 22: OLED 0x3C + IMU 0x68. Actual IMU identifies as MPU6500-compatible.</div></div>`,notes:`<p>ESP32 integrates Wi-Fi, ADC1, PWM, and FreeRTOS. Each part has a job: buttons for PIN, LDR for the analog condition, IMU for motion supervision, positional servo for the latch, OLED for immediate local guidance.</p><p>The actual module returned WHO_AM_I 0x70. The firmware handles the MPU6500-compatible device instead of assuming its label guarantees an MPU6050 identity.</p><p>Wiring: buttons 25/26/27, ADC1 input 34, SDA21/SCL22, servo18. OLED 0x3C and IMU 0x68 coexist on the shared bus. Explain pin details only if asked.</p><p>LDR calibration and servo pulse settings come from the recorded hardware measurements. The pulse is a command, not physical position feedback.</p>`},

{title:'Compatibility starts at the circuit',section:'Hardware',speaker:'A',seconds:50,short:35,steps:5,html:`<div class="body"><div class="rail-pair"><div class="power warm"><div class="voltage">5 V</div><h3>USB-derived actuator branch</h3><div class="device-line">SG90 positional servo</div></div><div class="power reveal" data-step="1"><div class="voltage">3.3 V</div><h3>Logic and sensor branch</h3><div class="device-line">ESP32 logic, LDR, OLED, IMU</div></div></div><div class="ground reveal" data-step="2">━━&nbsp; Common ground &nbsp;━━</div><div class="choices"><div class="choice reveal" data-step="3"><strong>ADC1 for light</strong><span>Sampling remains available with Wi-Fi on the classic ESP32.</span></div><div class="choice reveal" data-step="4"><strong>Position for the latch</strong><span>A continuous-rotation servo controls speed and direction.</span></div><div class="choice reveal" data-step="5"><strong>Programmable sound</strong><span>A passive sounder supports distinct tones. Our submitted build is silent.</span></div></div><p class="fine reveal" data-step="5" style="margin-top:27px">USB only / common ground / no added capacitor. Combined-load stability needs measurement.<br>I²C health faults or ADC &lt;10 / &gt;4085 command LOCK. The ≤500 ms physical response still needs measurement.</p></div>`,notes:`<p>Use the two power branches to explain GPIO compatibility and servo current. RAB uses laptop USB, the board's USB-derived VIN/5 V for the servo, and 3.3 V sensor logic with common ground. These are separate branches, not galvanic isolation.</p><p>No added capacitor, external supply, or external LDR bias resistor is fitted in the recorded build. Reem should explain this honestly if asked about inrush or floating GPIO34; a rail check cannot guarantee every open-wire fault is detected.</p><p>Defend ADC1 versus ADC2 with active Wi-Fi. Defend positional versus continuous-rotation servo. Explain that an active fixed-tone buzzer limits programmable cues. Our buzzer was removed following observed correlation with I2C failures, so the audible requirement is unmet.</p><p><b>Handoff:</b> Those components provide the signals. Now we will show how the software gives them consistent priorities.</p>`},

{title:'Faults override the opening path',section:'Firmware',speaker:'B',seconds:65,short:45,steps:5,html:`<div class="body" style="margin-top:23px">${svg(`<g><rect x="15" y="83" width="230" height="120" rx="18" fill="#18394d"/>${use('lock',103,97,42)}<text x="130" y="177" text-anchor="middle" class="label">LOCKED</text></g><g class="reveal" data-step="1"><path d="M245 143h115" class="signal-path" fill="none" stroke="#58afcc" stroke-width="4" marker-end="url(#arrow)"/><rect x="360" y="83" width="220" height="120" rx="18" fill="#18394d"/>${use('buttons',449,97,42)}<text x="470" y="177" text-anchor="middle" class="label">PIN ENTRY</text></g><g class="reveal" data-step="2"><path d="M580 143h115" class="signal-path" fill="none" stroke="#58afcc" stroke-width="4" marker-end="url(#arrow)"/><rect x="695" y="83" width="220" height="120" rx="18" fill="#3b3421"/>${use('sun',784,97,42,'#e7c45f')}<text x="805" y="177" text-anchor="middle" class="label">LIGHT FACTOR</text></g><g class="reveal" data-step="3"><path d="M915 143h115" class="signal-path" fill="none" stroke="#58afcc" stroke-width="4" marker-end="url(#arrow)"/><rect x="1030" y="83" width="250" height="120" rx="18" fill="#233f2b"/>${use('open',1134,97,42,'#70b847')}<text x="1155" y="177" text-anchor="middle" class="label">UNLOCKED</text><path d="M1155 203v53H130v-53" fill="none" stroke="#58afcc" stroke-width="3" marker-end="url(#arrow)"/><rect x="497" y="238" width="250" height="38" fill="#14293d"/><text x="622" y="264" text-anchor="middle" class="small muted">5-second automatic relock</text></g><g class="reveal" data-step="4"><path class="signal-path" d="M470 203v125m335-125v125m350-125v125M130 203v125h1025M650 328v54" fill="none" stroke="#ed5964" stroke-width="3" marker-end="url(#arrow-red)"/><rect class="alarm-emphasis" x="388" y="381" width="525" height="104" rx="18" fill="#3d2534" stroke="#a95a72" stroke-width="2"/>${use('alert',415,411,39,'#ed5964')}<text x="660" y="425" text-anchor="middle" class="label" style="fill:#ff9bac">TAMPER ALARM</text><text x="660" y="458" text-anchor="middle" class="small muted">Lock command first. Ignore the keypad.</text><rect x="440" y="305" width="425" height="37" fill="#14293d"/><text x="650" y="330" text-anchor="middle" class="small" style="fill:#ff9bac">Detected fault, shock, or third wrong PIN</text></g><g class="reveal" data-step="5"><rect x="15" y="2" width="295" height="42" rx="8" fill="var(--light)"/><text x="162" y="28" text-anchor="middle" class="tiny">BOOT → validated saved-state restore</text><rect x="340" y="2" width="540" height="42" rx="8" fill="var(--light)"/><text x="610" y="28" text-anchor="middle" class="tiny">Wrong PIN / 10 s timeout → DENIED → LOCKED</text><rect x="910" y="2" width="450" height="42" rx="8" fill="var(--light)"/><text x="1135" y="28" text-anchor="middle" class="tiny">LOCKOUT retained; new 3× wrong PIN → ALARM</text></g><text x="294" y="71" class="tiny muted">Edit PIN</text><text x="600" y="71" class="tiny muted">PIN valid</text><text x="926" y="71" class="tiny muted">Fresh cover</text>`,'State machine with normal authentication path and fault priority')}<p class="note-line reveal" data-step="5">Every new alarm lasts <strong>at least 30 seconds</strong>. An active fault prevents recovery.</p></div>`,notes:`<p>Explain the normal path first, then reveal the red fault path. Detected hazards take priority over authentication, including while the safe is open. Locking commands precede display and network work.</p><p>Three wrong committed PINs cause a new 30-second TAMPER_ALARM. Keypad input is ignored. A persistent fault or storage failure prevents ordinary timed recovery. On recovery, clear partial input and require buttons to be released.</p><p>Internal BOOT and DENIED states support startup and feedback. LOCKOUT remains in the model but current new wrong-PIN batches route into ALARM. Timeouts deny entry without counting as wrong committed PINs. The new guide includes three analog timeouts in its Test C example; the submitted firmware does not implement that counting policy. Disclose this distinction if asked; do not silently claim compliance or alter Day 1 firmware.</p>`},

{title:'Reject incompatible parts and pin choices',section:'Decoy defense / 7 points',speaker:'Reem',seconds:60,short:60,steps:5,html:`<div class="body decoy-body"><table class="data-table decoy-table"><thead><tr><th>Candidate / choice</th><th>Engineering conflict</th><th>Our approach</th></tr></thead><tbody><tr class="reveal" data-step="1"><td>ADC2 analog input</td><td>Wi-Fi competes with ADC2 access.</td><td>GPIO34 / ADC1</td></tr><tr class="reveal" data-step="2"><td>Continuous-rotation servo</td><td>Controls speed, not a defined latch position.</td><td>Positional SG90</td></tr><tr class="reveal" data-step="3"><td>Active fixed-tone buzzer</td><td>Limits programmable frequency cues.</td><td>Passive-sounder concept*</td></tr><tr class="reveal" data-step="4"><td>Verified 5 V logic output</td><td>Unsafe direct input to 3.3 V ESP32 GPIO.</td><td>Check actual signal levels</td></tr><tr class="reveal" data-step="5"><td>High-stall-current actuator</td><td>Inrush can brown out a USB-powered controller.</td><td>Budget and measure current</td></tr></tbody></table><p class="fine reveal" data-step="5">*The submitted build is silent. These are compatibility criteria; only identify a supplied decoy when verified.</p></div>`,notes:`<p>Reem leads this minute. Explain the actual electrical or software conflict, rather than saying a part was simply unnecessary.</p><p>ADC2 competes with Wi-Fi on classic ESP32. Continuous-rotation servos control speed, not deterministic latch position without feedback. An active fixed-tone buzzer cannot deliver the same programmable frequency cues as a passive sounder. A verified 5 V output must not connect directly to 3.3 V GPIO; module supply voltage alone does not prove its signal voltage. Stall/inrush current must be measured against the USB power budget.</p><p>These are compatibility/rejection criteria. Do not invent which decoys were physically dispensed or tested. The submitted buzzer is absent, so the passive-sounder rationale is a design choice, not a fulfilled audible requirement.</p>`},

{title:'Network delays stay outside local control',section:'Firmware',speaker:'B',seconds:50,short:35,steps:3,html:`<div class="body lanes" style="margin-top:62px"><div class="lane"><div class="lane-title">Security loop<small>Owns I²C work</small></div><div class="track"><div class="segment">Sample inputs</div><span class="arrow">›</span><div class="segment">Apply fault priority</div><span class="arrow">›</span><div class="segment">Command outputs</div></div></div><div class="lane reveal" data-step="1"><div class="lane-title">Network task<small>Core 0 / status snapshots</small></div><div class="track"><div class="segment">Wi-Fi / broker</div><span class="arrow">›</span><div class="segment">Latest snapshot</div><span class="arrow">›</span><div class="segment">Publish / reconnect</div></div></div><div class="lane guard reveal" data-step="2"><div class="lane-title">Latch guard<small>Independent task</small></div><div class="track"><div class="segment">Watch heartbeat</div><span class="arrow">›</span><div class="segment">Stall &gt;150 ms</div><span class="arrow">›</span><div class="segment guard-command">Command LOCK</div></div></div><div class="ribbon reveal" data-step="3" style="margin-top:15px">Scheduled work, bounded I²C transactions, and sliced OLED updates keep the control path responsive.</div><p class="fine reveal" data-step="3" style="margin-top:10px">150 ms is a configured guard threshold. Physical fault-to-lock timing remains a separate measurement.</p></div>`,notes:`<p>The main control loop schedules short pieces of work with millis. A separate FreeRTOS network task handles TCP, broker connection, and publication. Queued snapshots decouple those waits from the control path.</p><p>The I2C-owning loop supervises the motion sensor and OLED, uses bounded transactions, and sends display data in small pieces. The loop has a 1 ms scheduler yield, so do not say the whole program has literally no delay calls.</p><p>The independent latch guard checks the heartbeat every 5 ms against a 150 ms threshold and commands lock if the main loop stalls. It attempts an emergency persistent alarm and prevents resumed authentication from opening over the fault. This does not certify mechanical latency or immunity to all failures.</p><p><b>Ali / Q&amp;A:</b> NVS writes are event-driven (state, attempts and recovery changes), not issued every loop. The store compares the encoded record and skips unchanged content. Explain the actual 25 ms debounce, bounded I²C work, and the 1 ms scheduler yield honestly.</p>`},

{title:'Power loss keeps the saved obligation',section:'Recovery',speaker:'B',seconds:40,short:35,steps:4,html:`<div class="body dual" style="margin-top:53px"><div class="recovery"><h3>${icon('open')}Saved UNLOCKED</h3><div class="sequence reveal" data-step="1"><span>Power loss</span><i>›</i><span>Boot checks</span><i>›</i><span>Restore</span></div>${svg(`<g class="reveal" data-step="1"><path d="M40 80h400" stroke="#427d95" stroke-width="5" stroke-dasharray="8 10" class="flow"/>${use('power',20,50,60,'#f78b63')}</g><g class="reveal" data-step="2">${use('storage',200,50,60)}</g><g class="reveal" data-step="3">${use('open',380,50,60,'#70b847')}</g>`,'Saved unlocked state survives power loss and requires checks before restoration','0 0 470 155')}${reveal(3,`<div class="outcome">Restart the 5-second window</div><p>Opening requires healthy sensors.</p>`)}</div><div class="recovery alarm"><h3>${icon('alert')}Saved ALARM</h3><div class="sequence reveal" data-step="1"><span>Power loss</span><i>›</i><span>Lock at boot</span><i>›</i><span>Enforce alarm</span></div>${svg(`<g class="reveal" data-step="1"><path d="M40 80h400" stroke="#92546b" stroke-width="5" stroke-dasharray="8 10" class="flow"/>${use('power',20,50,60,'#f78b63')}</g><g class="reveal" data-step="2">${use('storage',200,50,60,'#ed5964')}</g><g class="reveal" data-step="3">${use('lock',380,50,60,'#ed5964')}</g>`,'Saved alarm survives power loss and restarts its full timer','0 0 470 155')}${reveal(3,`<div class="outcome">Restart the full saved timer</div><p>Attempts persist; keypad disabled.</p>`)}</div></div><div class="ribbon reveal" data-step="4" style="position:absolute;bottom:115px;left:82px;right:82px">NVS uses a versioned, checksummed, read-back-verified record. A failed write blocks authentication.</div>`,notes:`<p>These are the surprise requirements. A saved unlocked state returns to opening only after validation, then starts a new five-second window. This is challenge-specific recovery behavior, not a universal recommendation for commercial safes.</p><p>Power loss during an alarm cannot clear the obligation. Reboot locks immediately and restarts the full stored duration. New alarms are 30 seconds. Legacy saved 60/600-second durations remain intact rather than being shortened.</p><p>The record includes attempts, cause/duration and recovery metadata. Checksum/read-back checks detect accidental corruption/write errors and are not encryption.</p><p><b>Handoff:</b> Access decisions stay local. The connected layer makes those decisions visible to the user.</p>`},

{title:'One status stream, two useful views',section:'IoT',speaker:'C',seconds:50,short:35,steps:5,html:`<div class="body telemetry-body" style="margin-top:12px">${svg(`<g fill="none" stroke="#427d95" stroke-width="4"><g class="reveal" data-step="1"><path d="M265 255h250" marker-end="url(#arrow)" class="flow"/></g><g class="reveal" data-step="2"><path d="M730 255h170V115h120" marker-end="url(#arrow)" class="flow"/></g><g class="reveal" data-step="3"><path d="M900 255v150h120" marker-end="url(#arrow)" class="flow"/></g></g><circle cx="160" cy="255" r="90" fill="#173f52"/>${use('chip',118,206,84,'white')}<text x="160" y="389" text-anchor="middle" class="label">ESP32</text><text x="160" y="421" text-anchor="middle" class="small muted">Local decisions</text><g class="reveal" data-step="1"><circle cx="625" cy="255" r="105" fill="#143448"/>${use('cloud',570,191,110)}<text x="625" y="398" text-anchor="middle" class="label">MQTT broker</text><text x="625" y="430" text-anchor="middle" class="small muted">broker.hivemq.com</text></g><g class="reveal" data-step="2"><circle cx="1090" cy="115" r="66" fill="#3785d5"/>${use('display',1059,84,62,'white')}<text x="1190" y="111" class="label">Jury portal</text><text x="1190" y="143" class="small muted">Team 16 status</text></g><g class="reveal" data-step="3"><circle cx="1090" cy="405" r="66" fill="#70b847"/>${use('phone',1062,377,56,'white')}<text x="1190" y="398" class="label">Flutter app</text><text x="1190" y="430" class="small muted">Dedicated monitoring</text></g>`,'ESP32 publishes to a broker, then portal and Flutter app subscribe')}<div class="topic-line">techquest2026/smartsafe/team-16/status</div><div class="dual" style="gap:40px"><div class="ribbon reveal" data-step="4"><strong>Status / QoS0 · example JSON</strong><pre class="payload">{"safe_state":"LOCKED", "tamper_alert":false,
 "failed_attempts":0, "ambient_sensor_value":1140,
 "servo_angle":0}</pre><span class="schema-note">Schema illustration. Show actual serial + phone data live.</span></div><div class="ribbon reveal" data-step="5" style="border-color:var(--green)"><strong>Recovery / QoS1</strong><br><span style="font-size:20px">Pending in NVS until broker acknowledgment.<br>Both surprise tasks retain local state when Wi-Fi drops.</span></div></div></div>`,notes:`<p>The network task publishes JSON status on techquest2026/smartsafe/team-16/status. Portal and mobile app consume the team data. The phone can use another internet-connected network if both can reach the broker.</p><p>Status uses QoS0. Recovery events publish to the separate recovery topic with QoS1 and an event ID. They remain in NVS until matching broker PUBACK. At-least-once delivery permits duplicates. PUBACK proves broker acceptance, not that the portal or app rendered the event.</p><p>Basel should explain that distinct I²C addresses (0x3C and 0x68) share SDA21/SCL22 without address collision; bus ownership and bounded transactions address contention. The firmware has no incoming unlock command path. Public MQTT over port 1883 is unauthenticated and unencrypted. Local authentication continues offline while remote visibility may become stale.</p>`},

{title:'We gave the safe a mobile companion',section:'Mobile app',speaker:'C',seconds:60,short:45,steps:3,html:`<div class="body app-hero" style="margin-top:25px"><div class="phone-wrap"><div class="phone" id="appPhone"><div class="mock-screen"><div class="apphead">RAB / SENTINEL</div><div class="appstatus"><small>SAFE STATE</small><b>LOCKED</b></div><div class="approw"><span>Failed attempts</span><b>0 / 3</b></div><div class="approw"><span>Light reading</span><b>1140 ADC</b></div><div class="appchart"><svg viewBox="0 0 240 75" width="100%" height="100%"><path d="M0 58h240M0 32h240" stroke="#295168"/><path d="m0 56 25-3 19 3 16-26 18 28 35-3 30 2 16-10 20 12 18-4 43-1" fill="none" stroke="#00a9d6" stroke-width="3"/></svg></div><div class="approw"><span>Latch command</span><b>LOCK</b></div><div class="approw"><span>Recovery event</span><b>Available</b></div><div class="appfoot">Read-only monitoring<br>Access decisions stay on the ESP32.</div></div><img class="real-screen" alt="Actual RAB mobile application screenshot"/></div><div class="phone-label" id="appImageLabel">Interface illustration / example values</div></div><div><div class="bonus">BEYOND THE REQUIRED DELIVERABLES</div><div class="app-feature reveal" data-step="1"><h3>A dedicated Flutter view</h3><p>Safe state, light readings, attempts, and the latch command in one mobile interface.</p></div><div class="app-feature reveal" data-step="2"><h3>Recovery stays visible</h3><p>The app subscribes to status and recovery topics.</p></div><div class="app-feature reveal" data-step="3"><h3>Local control stays local</h3><p>The app monitors. It does not unlock the safe.</p></div></div></div>`,notes:`<p>Give the actual app 20 seconds; preserve the final three minutes for jury defense. It extends the mandatory portal telemetry into a dedicated mobile experience. Show your phone beside the prototype if it is ready. Never claim every other team lacks a dashboard or IoT.</p><p>The illustrated screen here is an example layout and example values, not a live MQTT client or screenshot. Use the toolbar's App image control to insert your actual screenshot locally, then Save copy to make a portable file with it embedded.</p><p>Explain state, light value, failed attempts, commanded latch position, and recovery visibility using the actual app. Do not invent notification, remote control, or security capabilities. Public-broker telemetry can be observed/spoofed. A real product needs authenticated transport and device access control.</p>`},

{title:'See the complete sequence on the bench',section:'Demonstration',speaker:'C',seconds:60,short:55,steps:5,html:`<div class="body demo-layout" style="margin-top:49px"><div><div class="eyebrow" style="font-size:15px">35-second live demonstration</div><div class="demo-list"><div class="demo-step reveal" data-step="1">Enter the PIN locally</div><div class="demo-step reveal" data-step="2">Expose, then cover the LDR</div><div class="demo-step reveal" data-step="3">Observe opening and relocking</div><div class="demo-step reveal" data-step="4">Follow the state on the phone</div></div></div><div class="demo-stage">${svg(`<circle cx="150" cy="155" r="100" fill="#153348"/>${use('lock',95,100,110)}<path d="M260 155h130" stroke="#427d95" stroke-width="4" class="flow" marker-end="url(#arrow)"/><rect x="415" y="45" width="120" height="220" rx="23" fill="#173f52"/><rect x="424" y="55" width="102" height="195" rx="15" fill="#14293d"/>${use('shield',447,116,57,'#70b847')}`,'Illustration indicating where to demonstrate the real hardware and phone','0 0 620 320')}<span>Use the actual prototype and application</span></div></div>${reveal(5,`<div class="evidence-strip"><b>Current limits:</b> audible siren absent. Full LDR disconnect coverage, physical power-cut acceptance, and fault-response timing need measured evidence.</div>`)}`,notes:`<p>Prepare the actual hardware and phone before the slot. Keep this demonstration to 35 seconds and avoid waiting for Wi-Fi configuration or opening any judging page.</p><p>Perform a rehearsed normal-authentication sequence. State what the visible servo and OLED do, then compare the actual serial JSON and phone status. Do not open a judging page. Remote display delay is separate from physical locking behavior.</p><p>If asked to inject a fault, use a safe, rehearsed test and identify the exact result observed. Do not treat a polling interval or a host test as proof of physical timing. The user stopped video review, so this deck does not certify all submitted video tests.</p><p>After the four demonstration actions, advance to disclose the recorded limits. Visual/network alarms continue but the required audible siren is absent. Complete LDR signal/power/ground fault discrimination and measured latency remain open. If new verified results exist, explain them precisely.</p>`},

{title:'Sentinel Vault',section:'Questions',speaker:'C',seconds:30,short:25,steps:3,custom:true,html:`<div class="closing"><div><div class="eyebrow">RAB / Team 16</div><h2>Built to respond.<br><span class="accent">Designed to explain.</span></h2><p class="sub">An integrated embedded prototype<br>with a dedicated mobile view.</p><div class="question">Your questions. Your stress test.</div><p class="fine" style="margin-top:27px">Basel Sherif / Ali Mahmoud Ahmed / Reem Khalid</p></div><div class="pillars"><div class="pillar reveal" data-step="1">${disc('key','var(--cyan)')}<div><strong>Deliberate access</strong><p>PIN followed by a fresh light action.</p></div></div><div class="pillar reveal" data-step="2">${disc('storage','var(--orange)')}<div><strong>Persistent fault recovery</strong><p>Saved state and attempts survive reset.</p></div></div><div class="pillar reveal" data-step="3">${disc('phone','var(--green)')}<div><strong>A useful connected view</strong><p>Portal and phone consume the same status.</p></div></div></div></div>`,notes:`<p>Close at 07:00. Reserve 07:00–10:00 for individual role-based questions and the jury-selected wire-cut, shock/tilt, USB power-cut, or three-wrong-PIN test. Use the actual safe; do not claim a planned test passed.</p><p>Ali answers Firmware/FSM/NVS questions; Reem answers hardware, power and fault-detection questions; Basel answers MQTT, local HMI and mobile-app questions. Let the addressed engineer answer first.</p><p>Press O for overview. Use the speaker notes for technical detail during questions. The pitch timer automatically moves into a three-minute Q&amp;A countdown after seven minutes.</p>`}

];


slides.forEach((slide,index)=>{slide.story=index+1;});
const guideOrder=[1,5,7,8,3,4,2,6,9,10,11,12];
const guideSeconds=[45,55,30,30,30,20,60,60,25,20,35,10];
const guideSpeakers=['Ali','Ali','Ali','Ali','Reem','Reem','Reem + Basel','Reem','Basel','Basel','Basel','All three'];
const orderedSlides=guideOrder.map(story=>slides.find(slide=>slide.story===story));
slides.splice(0,slides.length,...orderedSlides);
slides.forEach((slide,index)=>{slide.seconds=guideSeconds[index];slide.short=guideSeconds[index];slide.speaker=guideSpeakers[index];});

const stage=document.getElementById('stage');

stage.innerHTML=slides.map((s,i)=>`<section class="slide" id="slide-${i+1}" data-story="${s.story}" aria-label="Slide ${i+1}: ${s.title}" aria-hidden="true" style="--accent:${[5,6,7,8].includes(s.story)?'#f18b63':s.story>=9?'#70b847':'#00a9d6'}">${i!==0&&!s.custom?`<div class="eyebrow">${s.section}</div><h2>${s.title}</h2>`:''}${s.html}<div class="foot"><span><span class="mark">RAB</span>&nbsp; / &nbsp;SENTINEL VAULT</span><span>TECHQUEST 2026${i===0?'':` &nbsp; ${String(i+1).padStart(2,'0')}`}</span></div></section>`).join('');

const sections=[...stage.querySelectorAll('.slide')];



function enrichMotion(){

 const NS='http://www.w3.org/2000/svg';

 const sel=(n,q)=>document.querySelector(`[data-story="${n}"] ${q}`);

 const add=(target,markup)=>{if(target)target.insertAdjacentHTML('beforeend',markup)};

 const motion=(path,color='#00a9d6',delay=0,duration=3)=>`<circle class="motion-packet" r="5" fill="${color}" color="${color}" style="offset-path:path('${path}');--delay:${delay}s;--duration:${duration}s"/><circle class="motion-packet core" r="2" fill="white" style="offset-path:path('${path}');--delay:${delay}s;--duration:${duration}s"/>`;

 const ring=(x,y,r,color,cls='ambient-ripple')=>`<circle class="${cls}" cx="${x}" cy="${y}" r="${r}" fill="none" stroke="${color}" stroke-width="2"/>`;

 const wrap=(element,cls)=>{if(!element)return;const g=document.createElementNS(NS,'g');g.setAttribute('class',cls);element.replaceWith(g);g.append(element)};

 // 1. A gently floating product illustration with orbit and radio signals.

 const hero=sel(1,'.cover-art .svg');

 hero.querySelector('[stroke-dasharray="4 16"]').classList.add('ambient-orbit');

 wrap(hero.querySelector('[transform="translate(175 198)"]'),'ambient-float');

 hero.querySelectorAll('[stroke="#f4c83d"]').forEach((p,i)=>{p.classList.add('radio-wave');p.style.setProperty('--delay',`${i*.35}s`)});

 add(hero,ring(620,160,49,'#70b847')+ring(702,463,38,'#00a9d6'));

 // 2. The same three steps now contain PIN entry, a cover gesture, and a latch.

 const auth=document.querySelectorAll('[data-story="2"] .icon-disc');

 auth[0].innerHTML=`<svg viewBox="0 0 128 128" width="128" height="128" aria-hidden="true"><rect x="19" y="44" width="90" height="40" rx="10" fill="none" stroke="#fff" stroke-width="2"/>${[34,54,74,94].map((x,i)=>`<circle class="pin-dot" cx="${x}" cy="64" r="5" fill="white" style="--delay:${i*.35}s"/>`).join('')}</svg>`;

 auth[1].innerHTML=`<svg viewBox="0 0 128 128" width="128" height="128" aria-hidden="true"><defs><clipPath id="gestureClip"><circle cx="64" cy="64" r="62"/></clipPath></defs>${use('sun',36,36,56,'white')}<g clip-path="url(#gestureClip)"><path class="gesture-shade" d="M16 118V79q0-16 13-16h70q13 0 13 16v39z" fill="#9b7816"/></g></svg>`;

 auth[2].innerHTML=`<svg viewBox="0 0 128 128" width="128" height="128" aria-hidden="true"><circle class="latch-ring" cx="64" cy="64" r="54" fill="none" stroke="white" stroke-width="3" opacity=".65"/><path class="latch-shackle" d="M46 63V47a18 18 0 0 1 36 0v16" fill="none" stroke="white" stroke-width="4" stroke-linecap="round"/><rect x="40" y="61" width="48" height="37" rx="5" fill="none" stroke="white" stroke-width="4"/><path d="M64 73v12" stroke="white" stroke-width="4" stroke-linecap="round"/></svg>`;

 // 3. Packets follow the actual branches instead of moving across the labels.

 const hw=sel(3,'.svg');

 add(hw.querySelector('g[data-step="1"]'),motion('M470 95H585V255H630')+motion('M470 260H630','#f4c83d',.7)+motion('M470 425H585V265H630','#ed5964',1.4));

 add(hw.querySelector('g[data-step="2"]'),motion('M820 255H900V95H970','#70b847',.3)+motion('M820 260H970','#3785d5',1.2));

 add(hw.querySelector('g[data-step="3"]'),motion('M820 265H900V425H970','#00a9d6',.6));

 hw.querySelector('rect[x="630"]').classList.add('chip-heart');

 // 5. Each normal transition gets a moving token; the red override follows it.

 const fsm=sel(5,'.svg');

 [[1,'M245 143H360'],[2,'M580 143H695'],[3,'M915 143H1030']].forEach(([step,path])=>add(fsm.querySelector(`g[data-step="${step}"]`),motion(path,'#00a9d6',0,2.4)));

 add(fsm.querySelector('g[data-step="4"]'),motion('M1155 203V328H650V382','#ed5964',0,3.6));

 // 8. Persistent memory is highlighted between the power loss and restoration.

 document.querySelectorAll('[data-story="8"] .recovery .svg').forEach((art,i)=>{

  const color=i?'#ed5964':'#00a9d6';

  art.querySelector('g[data-step="1"]>g').classList.add('power-fade');

  add(art.querySelector('g[data-step="2"]'),ring(230,80,39,color,'verification-ring'));

  add(art.querySelector('g[data-step="3"]'),motion('M265 80H375',color,0,2.5));

 });

 // 9. Publish, fan-out, and broker acknowledgment remain distinct.

 const mqtt=sel(9,'.svg');

 add(mqtt.querySelector('g[data-step="1"]'),motion('M265 255H515','#00a9d6',0,2.8));

 add(mqtt.querySelector('g[data-step="2"]'),motion('M730 255H900V115H1020','#3785d5',0,3.8));

 add(mqtt.querySelector('g[data-step="3"]'),motion('M900 255V405H1020','#70b847',.6,3.2));

 add(mqtt.querySelectorAll('g[data-step="1"]')[1],ring(625,255,111,'#00a9d6','broker-halo'));

 add(mqtt,`<g class="reveal" data-step="5"><path d="M515 292H270" stroke="#70b847" stroke-width="2" stroke-dasharray="5 7" fill="none"/><text x="393" y="322" text-anchor="middle" class="tiny" style="fill:#a9df82">Broker PUBACK</text>${motion('M515 292H270','#70b847',.6,3)}</g>`);

 // 10. The screen remains illustrative; no fake live values are introduced.

 const halo=document.createElement('div');halo.className='phone-halo';halo.setAttribute('aria-hidden','true');sel(10,'.phone-wrap').prepend(halo);

 // 11. A changing diagram supports the real demonstration, without simulating it.

 const demo=sel(11,'.demo-stage .svg');

 const lock=demo.querySelector('g');lock.classList.add('demo-locked');

 add(demo,`<g class="demo-open">${use('open',95,100,110,'#70b847')}</g>`);

 demo.querySelector('rect[x="424"]').classList.add('demo-phone-highlight');

 add(demo,`<g class="reveal" data-step="4">${motion('M260 155H390','#70b847',0,2.4)}</g>`);

}

enrichMotion();

document.querySelectorAll('[data-story="2"] .icon-disc svg [stroke="white"],[data-story="2"] .icon-disc svg [fill="white"],[data-story="2"] .icon-disc svg [color="white"]').forEach(el=>{if(el.getAttribute('stroke')==='white')el.setAttribute('stroke','#122438');if(el.getAttribute('fill')==='white')el.setAttribute('fill','#122438');if(el.getAttribute('color')==='white')el.setAttribute('color','#122438');});
document.querySelectorAll('[data-story="3"] circle[fill="#f4c83d"]').forEach(el=>{el.parentElement.querySelectorAll('g[color="#fff"]').forEach(g=>g.setAttribute('color','#16283b'));});




let current=0,build=0,notesOpen=false,overlay=null,lastFocus=null;

const $=id=>document.getElementById(id);

const mainCount=12;

function fit(){const root=document.documentElement;root.style.setProperty('--scale',Math.min((innerWidth-32)/1600,(innerHeight-82)/900));root.style.setProperty('--screen-x',innerWidth/1600);root.style.setProperty('--screen-y',innerHeight/900);}

addEventListener('resize',fit);fit();

function show(index,step=0,updateHash=true){current=Math.max(0,Math.min(slides.length-1,index));build=Math.max(0,Math.min(slides[current].steps,step));sections.forEach((el,i)=>{el.classList.toggle('active',i===current);el.setAttribute('aria-hidden',String(i!==current));if(i===current){el.dataset.build=String(build);el.querySelectorAll('[data-step]').forEach(n=>n.classList.toggle('shown',Number(n.dataset.step)<=build));}});const s=slides[current];$('speakerLabel').textContent=s.speaker==='Q&A'?`${s.section} / supporting detail`:`Speaker ${s.speaker} / ${s.section}${s.seconds?' / '+s.seconds+' seconds':''}`;$('counter').textContent=`${String(current+1).padStart(2,'0')} / ${slides.length}`;$('buildLabel').textContent=s.steps?`${build} / ${s.steps} steps`:'';$('progress').style.width=`${Math.min(100,(current+1)/mainCount*100)}%`;$('prevBtn').disabled=current===0&&build===0;$('nextBtn').disabled=current===slides.length-1&&build===s.steps;document.querySelectorAll('.dots button').forEach((n,i)=>{n.classList.toggle('current',i===current);n.setAttribute('aria-current',i===current?'step':'false')});document.querySelectorAll('.overview-card').forEach((n,i)=>n.classList.toggle('current',i===current));$('noteTitle').textContent=s.title;$('noteMeta').textContent=s.speaker==='Q&A'?s.section:`Speaker ${s.speaker} / ${s.seconds} s / 7-minute guide pacing`;$('noteText').innerHTML=s.notes;$('noteSource').textContent=notesSource;$('announcer').textContent=`Slide ${current+1}. ${s.title}. Build ${build} of ${s.steps}.`;if(updateHash)history.replaceState(null,'',`#slide-${current+1}`);}

function next(){if(build<slides[current].steps)show(current,build+1);else if(current<slides.length-1)show(current+1);}

function prev(){if(build>0)show(current,build-1);else if(current>0)show(current-1,slides[current-1].steps);}

function hashSlide(){const match=location.hash.match(/^#slide-(\d+)$/);return match?Math.max(0,Math.min(slides.length-1,Number(match[1])-1)):0;}

addEventListener('hashchange',()=>show(hashSlide(),0,false));

$('dots').innerHTML=slides.slice(0,12).map((s,i)=>`<button data-slide="${i}" title="${i+1}. ${s.title}" aria-label="Go to slide ${i+1}"></button>`).join('');

$('overviewGrid').innerHTML=slides.map((s,i)=>`<button class="overview-card" data-slide="${i}"><span>${String(i+1).padStart(2,'0')} / ${s.section}</span><strong>${s.title}</strong><small>${`Speaker ${s.speaker} / ${s.seconds} seconds`}</small></button>`).join('');

function closeOverlay(){if(overlay){$(overlay).classList.remove('open');overlay=null;lastFocus?.focus();}}

function openOverlay(id){closeOverlay();lastFocus=document.activeElement;overlay=id;$(id).classList.add('open');$(id).querySelector('button')?.focus();}

document.querySelectorAll('[data-slide]').forEach(b=>b.addEventListener('click',()=>{show(Number(b.dataset.slide));closeOverlay()}));

document.querySelectorAll('[data-close]').forEach(b=>b.addEventListener('click',closeOverlay));

$('overviewBtn').onclick=()=>overlay==='overview'?closeOverlay():openOverlay('overview');

$('helpBtn').onclick=()=>overlay==='help'?closeOverlay():openOverlay('help');

function toggleNotes(){notesOpen=!notesOpen;$('notes').classList.toggle('open',notesOpen);$('notesBtn').classList.toggle('on',notesOpen);$('notesBtn').setAttribute('aria-expanded',String(notesOpen));}

$('notesBtn').onclick=toggleNotes;$('closeNotes').onclick=toggleNotes;

$('prevBtn').onclick=prev;$('nextBtn').onclick=next;

function toast(text){$('toast').textContent=text;$('toast').classList.add('visible');clearTimeout(toast.id);toast.id=setTimeout(()=>$('toast').classList.remove('visible'),2800);}

function closeTools(){$('toolsMenu').classList.remove('open');$('menuBtn').setAttribute('aria-expanded','false');}

$('menuBtn').onclick=()=>{const open=$('toolsMenu').classList.toggle('open');$('menuBtn').setAttribute('aria-expanded',String(open));};

document.addEventListener('click',e=>{if(!e.target.closest('.toolbar'))closeTools();});

$('toolsMenu').addEventListener('click',e=>{if(e.target.closest('button')&&e.target.closest('button').id!=='timerBtn')closeTools();});

function presentationMode(on){document.body.classList.toggle('presenting',on);closeTools();if(on){closeOverlay();if(notesOpen)toggleNotes();document.activeElement?.blur();}fit();}

async function fullscreen(){if(document.fullscreenElement){await document.exitFullscreen();return;}if(document.body.classList.contains('presenting')){presentationMode(false);return;}presentationMode(true);try{await document.documentElement.requestFullscreen();}catch{/* Clean slide-only mode also works when browser fullscreen is unavailable. */}}

document.addEventListener('fullscreenchange',()=>presentationMode(Boolean(document.fullscreenElement)));

$('fullscreenBtn').onclick=fullscreen;

let elapsed=0,running=false,started=0,tick=null;

function elapsedNow(){return elapsed+(running?(Date.now()-started)/1000:0);}

function timerRender(){const time=elapsedNow(),qa=time>=420,left=Math.max(0,Math.ceil((qa?600:420)-time));$('timerBtn').textContent=(qa?'Q&A ':'')+String(Math.floor(left/60)).padStart(2,'0')+':'+String(left%60).padStart(2,'0');$('timerBtn').classList.toggle('warn',!qa&&left<60);$('timerBtn').classList.toggle('over',time>=600);$('timerBtn').classList.toggle('on',running);$('timerBtn').setAttribute('aria-label',`${qa?'Q and A':'Pitch'} timer ${Math.floor(left/60)} minutes ${left%60} seconds. ${running?'Pause':'Start'}`);}

function toggleTimer(){if(running){elapsed=elapsedNow();running=false;clearInterval(tick)}else{started=Date.now();running=true;tick=setInterval(timerRender,250)}timerRender();}

$('timerBtn').onclick=toggleTimer;

function resetTimer(){running=false;elapsed=0;clearInterval(tick);timerRender();toast('Pitch timer reset to 07:00');}

function motion(){document.body.classList.toggle('reduce-motion');toast(document.body.classList.contains('reduce-motion')?'Reduced motion enabled':'Animation enabled');}

$('printBtn').onclick=()=>{closeOverlay();window.print()};

addEventListener('keydown',e=>{if(e.target instanceof HTMLInputElement||e.target instanceof HTMLTextAreaElement)return;if(overlay){if(e.key==='Escape'){closeOverlay();e.preventDefault()}else if(e.key==='Tab'){const a=[...$(overlay).querySelectorAll('button,a[href]')];const first=a[0],last=a[a.length-1];if(e.shiftKey&&document.activeElement===first){last.focus();e.preventDefault()}else if(!e.shiftKey&&document.activeElement===last){first.focus();e.preventDefault()}}return;}if(e.ctrlKey||e.metaKey||e.altKey)return;if(e.target instanceof HTMLButtonElement&&(e.key===' '||e.key==='Enter'))return;switch(e.key){case'ArrowRight':case' ':next();e.preventDefault();break;case'ArrowLeft':prev();e.preventDefault();break;case'PageDown':show(current+1);e.preventDefault();break;case'PageUp':show(current-1);e.preventDefault();break;case'Home':show(0);e.preventDefault();break;case'End':show(slides.length-1);e.preventDefault();break;case'n':case'N':if(!document.body.classList.contains('presenting'))toggleNotes();break;case'o':case'O':if(!document.body.classList.contains('presenting'))openOverlay('overview');break;case'?':if(!document.body.classList.contains('presenting'))openOverlay('help');break;case'f':case'F':fullscreen();break;case't':case'T':toggleTimer();break;case'r':show(current);break;case'm':case'M':motion();break;case'R':if(e.shiftKey)resetTimer();break;case'Escape':if(document.body.classList.contains('presenting')){if(document.fullscreenElement)document.exitFullscreen();else presentationMode(false);}else if(notesOpen)toggleNotes();else closeTools();break;}});

let touchX=0,touchY=0;stage.addEventListener('touchstart',e=>{touchX=e.changedTouches[0].clientX;touchY=e.changedTouches[0].clientY},{passive:true});stage.addEventListener('touchend',e=>{const dx=e.changedTouches[0].clientX-touchX,dy=e.changedTouches[0].clientY-touchY;if(Math.abs(dx)>60&&Math.abs(dy)<70){if(dx<0)next();else prev()}},{passive:true});

let custom;try{custom=JSON.parse($('customization').textContent)}catch{custom={appImage:null}}

function setAppImage(src){if(!src)return;const phone=$('appPhone');phone.querySelector('img').src=src;phone.classList.add('has-image');$('appImageLabel').textContent='RAB mobile application / supplied screenshot';custom.appImage=src;$('saveBtn').classList.remove('hidden');}

setAppImage(custom.appImage);

$('imageBtn').onclick=()=>$('appImageInput').click();

$('appImageInput').onchange=e=>{const file=e.target.files[0];if(!file)return;if(!['image/png','image/jpeg','image/webp'].includes(file.type)){toast('Please choose a PNG, JPEG, or WebP image.');return;}if(file.size>12*1024*1024){toast('Choose an image under 12 MB.');return;}const reader=new FileReader();reader.onload=()=>{setAppImage(reader.result);show(9);toast('Screenshot added locally. Save copy to keep it in the HTML.');};reader.onerror=()=>toast('The image could not be read.');reader.readAsDataURL(file);};

$('saveBtn').onclick=()=>{const copy=document.documentElement.cloneNode(true);copy.querySelector('#customization').textContent=JSON.stringify(custom).replace(/</g,'\\u003c');copy.querySelector('#stage').innerHTML='';copy.querySelector('#dots').innerHTML='';copy.querySelector('#overviewGrid').innerHTML='';copy.querySelector('#notes').classList.remove('open');copy.querySelectorAll('.overlay').forEach(n=>n.classList.remove('open'));copy.querySelector('#toast').classList.remove('visible');copy.style.removeProperty('--scale');copy.style.removeProperty('--screen-x');copy.style.removeProperty('--screen-y');copy.querySelector('body').classList.remove('presenting');copy.querySelector('#toolsMenu').classList.remove('open');copy.querySelector('#menuBtn').setAttribute('aria-expanded','false');const blob=new Blob(['<!doctype html>\n'+copy.outerHTML],{type:'text/html;charset=utf-8'});const url=URL.createObjectURL(blob);const a=document.createElement('a');a.href=url;a.download='Sentinel_Vault_Dark_With_App.html';a.click();setTimeout(()=>URL.revokeObjectURL(url),2000);toast('Saved a portable HTML copy with your screenshot.');};

show(hashSlide(),0,false);timerRender();

