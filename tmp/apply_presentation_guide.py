from pathlib import Path
import re

files=['OurPresenetationRAB.html','OurPresenetationRAB_Dark.html']
for name in files:
 p=Path(name);s=p.read_text(encoding='utf-8')
 Path('tmp/'+p.stem+'_before_guide.html').write_text(s,encoding='utf-8')
 # Preserve the identity of each illustrated scene when reordering the deck.
 s=re.sub(r'#slide-(\d+)',lambda m:'[data-story="'+m[1]+'"]',s)
 s=s.replace('`#slide-${n} ${q}`','`[data-story="${n}"] ${q}`')
 s=s.replace('id="slide-${i+1}" aria-label=', 'id="slide-${i+1}" data-story="${s.story}" aria-label=')
 s=s.replace("${i>=4&&i<=7?'#f18b63':i>=8&&i<=11?'#70b847':'#00a9d6'}", "${[5,6,7,8].includes(s.story)?'#f18b63':s.story>=9?'#70b847':'#00a9d6'}")
 # The guide recommends seven visuals; preserve the user's twelve-slide design
 # while matching its exact seven-minute speaking budget and rubric sequence.
 setup='''
slides.forEach((slide,index)=>{slide.story=index+1;});
const guideOrder=[1,5,7,8,3,4,2,6,9,10,11,12];
const guideSeconds=[45,55,30,30,30,20,60,60,25,20,35,10];
const guideSpeakers=['Ali','Ali','Ali','Ali','Reem','Reem','Reem + Basel','Reem','Basel','Basel','Basel','All three'];
const orderedSlides=guideOrder.map(story=>slides.find(slide=>slide.story===story));
slides.splice(0,slides.length,...orderedSlides);
slides.forEach((slide,index)=>{slide.seconds=guideSeconds[index];slide.short=guideSeconds[index];slide.speaker=guideSpeakers[index];});
'''
 s=s.replace("const stage=document.getElementById('stage');",setup+"\nconst stage=document.getElementById('stage');")
 # Theme-specific accents follow the subsystem, not the slide's old position.
 s=s.replace('.slide:nth-child(n+5):nth-child(-n+8)', '.slide[data-story="5"],.slide[data-story="6"],.slide[data-story="7"],.slide[data-story="8"]')
 s=s.replace('.slide:nth-child(n+9)', '.slide[data-story="9"],.slide[data-story="10"],.slide[data-story="11"],.slide[data-story="12"]')
 # Cover: actual individual ownership and concise security threat model.
 s=s.replace('Basel Sherif<br>Ali Mahmoud Ahmed<br>Reem Khalid</div><div class="cover-tags"><span><i class="dot"></i>ESP32</span><span>Local authentication</span><span>Flutter monitoring</span>',
 'Ali Mahmoud Ahmed <b>Firmware / FSM</b><br>Reem Khalid <b>Hardware / components</b><br>Basel Sherif <b>IoT / local HMI</b></div><div class="cover-tags threat-line"><span><i class="dot"></i>Threats: brute-force PINs, power-cut bypass,<br>shock / tilt, and sensor-wire faults.</span>')
 s=s.replace('The proposed speaker letters are preparation roles. Match them to actual ownership before presenting. The names come from the submission spreadsheet.', 'Confirmed ownership: Ali presents Firmware/FSM; Reem presents hardware connections, power/faults and component selection; Basel presents IoT telemetry, the mobile app and local HMI. Each engineer answers questions on their own subsystem.')
 s=s.replace('10-minute pitch followed by 5-minute Q&amp;A. Use the short timings if the jury enforces the rulebook\'s seven-minute pitch.', 'The newly supplied guide sets a strict ten-minute total: seven-minute pitch plus three-minute role-based Q&amp;A and stress test. This is the active rehearsal schedule. Introduce the threats as design targets; complete analog wire-cut coverage remains unverified.')
 # Existing animated authentication diagram becomes the selected-parts defense.
 s=s.replace("title:'Access happens in sequence',section:'Authentication'", "title:'Components chosen for deliberate access',section:'Component rationale / 8 points'")
 s=s.replace('01 / KNOW THE PIN','01 / BUTTONS + OLED').replace('Enter four digits</h3>','Decimal PIN editing</h3>').replace('Cycle, confirm, delete.<br>Masked input on the OLED.','Three debounced inputs.<br>Masked, immediate local feedback.')
 s=s.replace('02 / MAKE A FRESH ACTION','02 / LDR ON ADC1').replace('Expose, then cover</h3>','Fast, measurable gesture</h3>').replace('The light transition belongs to this authentication session.','ADC1 works with Wi-Fi.<br>Hysteresis and dwell reject jitter.')
 s=s.replace('03 / AUTHORIZED OPENING','03 / POSITIONAL SG90').replace('Open for five seconds</h3>','Defined latch commands</h3>').replace('The latch then receives an automatic lock command.','PWM selects a latch position.<br>Five-second automatic relock.')
 s=s.replace('Correct PIN alone keeps the latch locked. A pre-covered sensor does not count as the fresh action.','MPU-family IMU: shock / tilt. Shared I²C OLED: local guidance. Each component serves a required function.')
 # Replace the lower-priority standalone LDR trace with the missing decoy matrix.
 lines=s.splitlines()
 for i,l in enumerate(lines):
  if l.startswith("{title:'A deliberate gesture beats a noisy reading'"):
   notes='''<p>Reem leads this minute. Explain the actual electrical or software conflict, rather than saying a part was simply unnecessary.</p><p>ADC2 competes with Wi-Fi on classic ESP32. Continuous-rotation servos control speed, not deterministic latch position without feedback. An active fixed-tone buzzer cannot deliver the same programmable frequency cues as a passive sounder. A verified 5 V output must not connect directly to 3.3 V GPIO; module supply voltage alone does not prove its signal voltage. Stall/inrush current must be measured against the USB power budget.</p><p>These are compatibility/rejection criteria. Do not invent which decoys were physically dispensed or tested. The submitted buzzer is absent, so the passive-sounder rationale is a design choice, not a fulfilled audible requirement.</p>'''
   lines[i]='''{title:'Reject incompatible parts and pin choices',section:'Decoy defense / 7 points',speaker:'Reem',seconds:60,short:60,steps:5,html:`<div class="body decoy-body"><table class="data-table decoy-table"><thead><tr><th>Candidate / choice</th><th>Engineering conflict</th><th>Our approach</th></tr></thead><tbody><tr class="reveal" data-step="1"><td>ADC2 analog input</td><td>Wi-Fi competes with ADC2 access.</td><td>GPIO34 / ADC1</td></tr><tr class="reveal" data-step="2"><td>Continuous-rotation servo</td><td>Controls speed, not a defined latch position.</td><td>Positional SG90</td></tr><tr class="reveal" data-step="3"><td>Active fixed-tone buzzer</td><td>Limits programmable frequency cues.</td><td>Passive-sounder concept*</td></tr><tr class="reveal" data-step="4"><td>Verified 5 V logic output</td><td>Unsafe direct input to 3.3 V ESP32 GPIO.</td><td>Check actual signal levels</td></tr><tr class="reveal" data-step="5"><td>High-stall-current actuator</td><td>Inrush can brown out a USB-powered controller.</td><td>Budget and measure current</td></tr></tbody></table><p class="fine reveal" data-step="5">*The submitted build is silent. These are compatibility criteria; only identify a supplied decoy when verified.</p></div>`,notes:`'''+notes+'''`},'''
 s='\n'.join(lines)+'\n'
 # Remove the LDR-only DOM decoration, retaining every other motion treatment.
 a=s.index(' // 6. A cursor writes');b=s.index(' // 8. Persistent memory',a)
 s=s[:a]+s[b:]
 # FSM: add the auxiliary states and exact triggers without crowding the path.
 needle="'State machine with normal authentication path and fault priority'"
 marker="`,'State machine with normal authentication path and fault priority'"
 aux='''<g class="reveal" data-step="5"><rect x="15" y="2" width="295" height="42" rx="8" fill="var(--light)"/><text x="162" y="28" text-anchor="middle" class="tiny">BOOT → validated saved-state restore</text><rect x="340" y="2" width="540" height="42" rx="8" fill="var(--light)"/><text x="610" y="28" text-anchor="middle" class="tiny">Wrong PIN / 10 s timeout → DENIED → LOCKED</text><rect x="910" y="2" width="450" height="42" rx="8" fill="var(--light)"/><text x="1135" y="28" text-anchor="middle" class="tiny">LOCKOUT retained; new 3× wrong PIN → ALARM</text></g><text x="294" y="71" class="tiny muted">Edit PIN</text><text x="600" y="71" class="tiny muted">PIN valid</text><text x="926" y="71" class="tiny muted">Fresh cover</text>'''
 assert marker in s
 s=s.replace(marker,aux+marker)
 s=s.replace('Shared I²C: OLED + IMU. Actual motion module identifies as MPU6500-compatible.', 'Buttons 25 / 26 / 27 · LDR 34 (ADC1) · SG90 18<br>I²C 21 / 22: OLED 0x3C + IMU 0x68. Actual IMU identifies as MPU6500-compatible.')
 s=s.replace('Separate supply branches share a ground. Combined-load stability still needs measurement.', 'USB only / common ground / no added capacitor. Combined-load stability needs measurement.<br>I²C health faults or ADC &lt;10 / &gt;4085 command LOCK. The ≤500 ms physical response still needs measurement.')
 # Telemetry: exact team topic and all required JSON fields, explicitly illustrative.
 start=s.index("{title:'One status stream, two useful views'")
 end=s.index("\n{title:",start+1)
 l=s[start:end]
 l=l.replace('class="body" style="margin-top:12px"','class="body telemetry-body" style="margin-top:12px"')
 l=l.replace('<div class="dual" style="gap:40px">','<div class="topic-line">techquest2026/smartsafe/team-16/status</div><div class="dual" style="gap:40px">')
 l=l.replace('<strong>Status / QoS0</strong><br><span style="font-size:20px">Latest state, approximately every two seconds.</span>', '<strong>Status / QoS0 · example JSON</strong><pre class="payload">{"safe_state":"LOCKED", "tamper_alert":false,\n "failed_attempts":0, "ambient_sensor_value":1140,\n "servo_angle":0}</pre><span class="schema-note">Schema illustration. Show actual serial + phone data live.</span>')
 l=l.replace('Pending in NVS until broker acknowledgment.', 'Pending in NVS until broker acknowledgment.<br>Both surprise tasks retain local state when Wi-Fi drops.')
 s=s[:start]+l+s[end:]
 s=s.replace('60-second live demonstration','35-second live demonstration')
 s=s.replace('Keep this demonstration to one minute', 'Keep this demonstration to 35 seconds')
 s=s.replace('then compare with the phone.', 'then compare the actual serial JSON and phone status. Do not open a judging page.')
 s=s.replace('Thank you. Your questions.', 'Your questions. Your stress test.')
 s=s.replace('Close on the integrated system. Invite questions at the ten-minute mark and leave five minutes for individual technical answers and a requested stress test.', 'Close at 07:00. Reserve 07:00–10:00 for individual role-based questions and the jury-selected wire-cut, shock/tilt, USB power-cut, or three-wrong-PIN test. Use the actual safe; do not claim a planned test passed.')
 s=s.replace('Speaker A handles hardware and component rationale, B handles FSM/persistence/timing, C handles MQTT/app. These are suggested ownership lanes, not assertions of who implemented each subsystem.', 'Ali answers Firmware/FSM/NVS questions; Reem answers hardware, power and fault-detection questions; Basel answers MQTT, local HMI and mobile-app questions. Let the addressed engineer answer first.')
 # Replace outdated timing and suggested ownership statements in notes/controls.
 s=s.replace('10-minute pitch / three speakers / 5-minute Q&amp;A','7-minute pitch / three speakers / 3-minute Q&amp;A + stress test')
 s=s.replace('10-minute pitch + 5-minute Q&amp;A','7-minute pitch + 3-minute Q&amp;A')
 s=s.replace('10-minute pitch timer','7-minute pitch timer').replace('>10:00</button>','>07:00</button>')
 s=s.replace('five-minute Q&amp;A countdown after ten minutes','three-minute Q&amp;A countdown after seven minutes')
 s=s.replace('five minutes for', 'three minutes for')
 s=s.replace('5-minute Q&amp;A countdown','3-minute Q&amp;A countdown')
 s=s.replace('Notes identify speaker A, B, and C as suggested roles, not claims of individual authorship.', 'Confirmed roles: Ali / Firmware-FSM; Reem / Hardware-Faults; Basel / IoT-HMI. All three present their own subsystem.')
 s=s.replace('Give the actual app a full minute.', 'Give the actual app 20 seconds; preserve the final three minutes for jury defense.')
 s=s.replace('qa=time>=600','qa=time>=420').replace('(qa?900:600)-time','(qa?600:420)-time').replace('time>=900','time>=600').replace('reset to 10:00','reset to 07:00')
 s=s.replace(' s full pitch / ${s.short} s fallback',' s / 7-minute guide pacing')
 # Add concise individual defense preparation to the relevant existing notes.
 s=s.replace('This does not certify mechanical latency or immunity to all failures.', 'This does not certify mechanical latency or immunity to all failures.</p><p><b>Ali / Q&amp;A:</b> NVS writes are event-driven (state, attempts and recovery changes), not issued every loop. The store compares the encoded record and skips unchanged content. Explain the actual 25 ms debounce, bounded I²C work, and the 1 ms scheduler yield honestly.')
 s=s.replace('No added capacitor, external supply, or external LDR bias resistor is fitted in the recorded build. Do not borrow another team\'s power claims.', 'No added capacitor, external supply, or external LDR bias resistor is fitted in the recorded build. Reem should explain this honestly if asked about inrush or floating GPIO34; a rail check cannot guarantee every open-wire fault is detected.')
 s=s.replace('Timeouts deny entry without counting as wrong committed PINs.', 'Timeouts deny entry without counting as wrong committed PINs. The new guide includes three analog timeouts in its Test C example; the submitted firmware does not implement that counting policy. Disclose this distinction if asked; do not silently claim compliance or alter Day 1 firmware.')
 s=s.replace('The firmware has no incoming unlock command path.', 'Basel should explain that distinct I²C addresses (0x3C and 0x68) share SDA21/SCL22 without address collision; bus ownership and bounded transactions address contention. The firmware has no incoming unlock command path.')
 s=s.replace('Diagrams are original illustrations.', 'Day 2 structure/timing: TechQuest_2026_10Min_Presentation_Guide.pdf, pages 1–3. Diagrams are original illustrations.')
 css='''
.cover-copy .members b{font-size:15px;font-weight:400;color:var(--cyan);margin-left:12px}.cover-copy .members{font-size:18px;line-height:1.9}.cover-copy .teamline{margin-top:27px}.cover-tags.threat-line{font-size:18px;line-height:1.55;margin-top:23px}
.decoy-body{margin-top:34px}.decoy-table{font-size:21px}.decoy-table th{font-size:16px}.decoy-table td{padding:19px 18px}.decoy-table td:first-child{width:29%}.decoy-table td:last-child{width:28%}.decoy-body>.fine{margin-top:25px}
.telemetry-body>.svg{height:420px}.topic-line{font:18px Consolas,monospace;letter-spacing:.3px;color:var(--cyan);margin:4px 0 18px}.telemetry-body .ribbon{font-size:22px;padding:13px 20px}.payload{font:17px/1.5 Consolas,monospace;white-space:pre-wrap;margin:8px 0 3px;color:var(--ink)}.schema-note{font-size:14px;color:var(--muted)}
'''
 s=s.replace('</style>',css+'</style>')
 # Speaker notes carry logistics, not extra projected checklist slides.
 s=s.replace('Introduce the real prototype on the bench while this concept illustration establishes the story.', 'Introduce the real prototype on the bench while this concept illustration establishes the story. Before the slot: prepare the laptop and prototype, connect Wi-Fi and verify real serial/mobile telemetry. The guide asks for deck lock by 09:45. Do not change locked Day 1 hardware after Parc Fermé. Do not open the judging website.')
 assert s.count("{title:")==12
 assert 'qa=time>=420' in s
 assert 'guideSeconds=[45,55,30,30,30,20,60,60,25,20,35,10]' in s
 p.write_text(s,encoding='utf-8')
 Path('tmp/'+p.stem+'_guide_check.js').write_text(re.findall(r'<script>([\s\S]*?)</script>',s)[-1],encoding='utf-8')
 print(name, 'updated: 12 slides, 420-second pitch + 180-second jury defense.')
