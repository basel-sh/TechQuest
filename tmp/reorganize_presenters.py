from pathlib import Path
import base64,re

def data(path):return 'data:image/png;base64,'+base64.b64encode(Path(path).read_bytes()).decode()
assets={
 'cufe':data('tmp/brand_assets/cufe-official.png'),
 'ois':data('tmp/brand_assets/organizer-0.png'),
 'eme':data('tmp/brand_assets/organizer-1.png'),
 'creativa':data('tmp/brand_assets/organizer-2.png')}

def qa(story,title,section,questions,handoff,notes):
 cards=[]
 for n,(symbol,q,a) in enumerate(questions):
  cls='' if n==0 else f' reveal" data-step="{n}'
  cards.append('<article class="defense-card'+cls+'"><div class="defense-top">${icon(\''+symbol+'\')}<span>DESIGN QUESTION 0'+str(n+1)+'</span></div><h3>'+q+'</h3><p>'+a+'</p></article>')
 return "{story:"+str(story)+",title:'"+title+"',section:'"+section+"',steps:3,html:`<div class=\"body defense-layout\"><div class=\"defense-cards\">"+''.join(cards)+"</div>${reveal(3,`<div class=\"ribbon defense-takeaway\">"+handoff+"</div>`)}</div>`,notes:`"+notes+"`}"

qas=[qa(13,'Anticipating the IoT questions','Basel / Design defense',[
 ('wifi','What if Wi-Fi disappears?','Local authentication and fault handling continue. Remote status may become stale.'),
 ('network','Why one shared status stream?','The portal and phone subscribe to the same team schema, keeping the views consistent.'),
 ('check','Does PUBACK mean the phone updated?','It confirms broker acceptance. Displaying the event on a subscriber is a separate step.')],
 'Basel → Ali: “The connected view is useful because the embedded controller stays in charge.”',
 '<p>Basel leads the opening and IoT story as team leader. Answer each question in one sentence. Do not promise secure transport: the public broker is unauthenticated and unencrypted.</p><p>Handoff to Ali, who built the firmware and the mobile application. Describe local decisions and remote visibility as separate responsibilities.</p>'),
 qa(14,'Anticipating the firmware and app questions','Ali / Design defense',[
 ('lock','Can the app unlock the safe?','It is a monitoring companion. Access decisions still require the local PIN and fresh light action.'),
 ('storage','Can a restart erase an alarm?','NVS preserves the saved obligation. Reboot locks first and restarts the full saved timer.'),
 ('phone','Why build an extra mobile app?','It turns required telemetry into a usable companion: state, attempts, light readings and recovery in one place.')],
 'Ali → Reem: “Reem will show how the physical component choices support that behavior.”',
 '<p>Ali owns both firmware and the mobile application. Explain what was implemented without inventing phone notifications, remote actuation, or cryptographic guarantees.</p><p>A saved unlocked state is restored only after checks, with a new five-second window. That is specific to the surprise task. An active fault overrides restoration. Then hand over to Reem.</p>'),
 qa(15,'Anticipating the hardware questions','Reem / Design defense',[
 ('sun','Why GPIO34 for the light sensor?','GPIO34 is ADC1, so light sampling remains available while the classic ESP32 uses Wi-Fi.'),
 ('servo','Why a positional SG90?','The latch needs defined commands. A continuous-rotation servo controls speed and direction.'),
 ('display','Why share one I²C bus?','OLED 0x3C and IMU 0x68 have different addresses on SDA21 and SCL22, reducing wiring.')],
 'Next: one normal cycle on the real prototype, with the mobile view beside it.',
 '<p>Reem can answer these three questions with the exact sentences shown. Point to the sensor, servo and shared bus on the prototype.</p><p>If the jury asks about floating wires or inrush, explain the measured evidence and its limits honestly. No external LDR bias, added capacitor or external supply is recorded; rail checks do not prove all open-wire faults can be identified.</p>')]

for filename in ['OurPresenetationRAB.html','OurPresenetationRAB_Dark.html']:
 p=Path(filename);s=p.read_text(encoding='utf-8');dark='_Dark' in filename
 Path('tmp/'+p.stem+'_before_presenter_restructure.html').write_text(s,encoding='utf-8')
 # Give the original illustrations stable identities before merging three slides.
 seq=[0]
 def tag(m):seq[0]+=1;return '{story:'+str(seq[0])+',title:'
 s=re.sub(r'(?m)^\{title:',tag,s)
 def block(story):
  return re.search(r'(?ms)^\{story:'+str(story)+r',title:.*?(?=^\{story:|^\];)',s)
 def alter(story,fn):
  global_dummy=None
  nonlocal_placeholder=None
  m=block(story)
  return s[:m.start()]+fn(m.group())+s[m.end():]
 def setnotes(b,n):return re.sub(r',notes:`[\s\S]*?`}([,\s]*)$',lambda m:',notes:`'+n+'`}'+m[1],b)
 # Remove the original separate authentication rationale, power card, and scheduler
 # slides. Their essential explanations are integrated into FSM / hardware / parts.
 for story in [2,4,7]:
  m=block(story);s=s[:m.start()]+s[m.end():]
 # Basel opens as leader; credit Ali for the app throughout both files.
 s=s.replace('Basel Sherif','Basel Shrief')
 s=s.replace('Ali Mahmoud Ahmed <b>Firmware / FSM</b><br>Reem Khalid <b>Hardware / components</b><br>Basel Shrief <b>IoT / local HMI</b>', 'Basel Shrief <b>Team leader / IoT / HMI</b><br>Ali Mahmoud Ahmed <b>Firmware + mobile app</b><br>Reem Khalid <b>Hardware + component choices</b>')
 s=s.replace('Confirmed ownership: Ali presents Firmware/FSM; Reem presents hardware connections, power/faults and component selection; Basel presents IoT telemetry, the mobile app and local HMI.', 'Confirmed order and ownership: Basel Shrief opens as leader and presents IoT/local HMI; Ali presents firmware, persistence and the mobile app he built; Reem presents hardware connections and component choices, then narrates the team demonstration.')
 s=s.replace('Confirmed roles: Ali / Firmware-FSM; Reem / Hardware-Faults; Basel / IoT-HMI.', 'Confirmed order: Basel / Leader-IoT-HMI → Ali / Firmware-Mobile → Reem / Hardware-Components.')
 # Firmware diagram + bounded scheduling occupy one coherent scene.
 def firmware(b):
  b=b.replace('class="body" style="margin-top:23px"','class="body firmware-integrated" style="margin-top:23px"',1)
  b=b.replace('</p></div>`,notes:', '</p><div class="runtime-strip reveal" data-step="5"><div><b>Scheduled control</b><span>millis() / 25 ms debounce</span></div><div><b>Bounded shared I²C</b><span>One owner / sliced OLED updates</span></div><div><b>Independent networking</b><span>Core 0 snapshots / 150 ms latch guard*</span></div></div></div>`,notes:',1)
  return setnotes(b,'''<p>Ali: follow the normal path, then reveal the fault override. Correct PIN alone never opens the latch; the light action must be fresh. Both input stages time out after ten seconds. New batches of three committed wrong PINs trigger a 30-second alarm; timeouts deny entry without incrementing that PIN counter.</p><p>Scheduled short work uses millis, with a 1 ms scheduler yield. One owner handles bounded I²C transactions and sliced OLED updates. A separate core-0 network task uses queued snapshots. The independent latch guard watches a configured 150 ms heartbeat threshold; that is not a measured mechanical response guarantee.</p><p>NVS saves occur in state, attempts and recovery paths. Do not claim encryption, blanket write deduplication, or an unmeasured latency. The guide includes an analog-timeout counting example that the submitted firmware does not implement.</p>''')
 s=alter(5,firmware)
 # Put power branches and pin rationale in the hardware diagram's existing band.
 def hardware(b):
  b=b.replace('class="body" style="margin-top:23px"','class="body hardware-integrated" style="margin-top:23px"',1)
  start=b.index('<div class="ribbon reveal" data-step="4"')
  end=b.index('</div></div>`,notes:',start)
  b=b[:start]+'''<div class="ribbon reveal hardware-band" data-step="4"><div><b>5 V → SG90 / GPIO18</b><span>USB-derived actuator branch</span></div><div><b>3.3 V → logic + sensors</b><span>Common ground / ADC1 GPIO34</span></div><div><b>SDA21 / SCL22</b><span>OLED 0x3C + IMU 0x68</span></div>'''+b[end:]
  return setnotes(b,'''<p>Reem: point to each input and output. Buttons 25/26/27 edit the PIN; GPIO34 reads the LDR on ADC1; GPIO18 drives the positional SG90. OLED 0x3C and IMU 0x68 share SDA21/SCL22.</p><p>The actual sensor identified as MPU6500-compatible (WHO_AM_I 0x70). USB-derived 5 V supplies the servo; 3.3 V supplies the logic/sensor branch, with common ground. These are separate supply branches, not galvanic isolation.</p><p>No external supply, extra LDR bias or added capacitor is recorded. Avoid claiming tested inrush immunity or complete floating-wire discrimination. The diagram shows commands, not measured servo feedback.</p>''')
 s=alter(3,hardware)
 # Four precise comparisons, without any of the removed subject matter.
 def components(b):
  b=b.replace("title:'Reject incompatible parts and pin choices',section:'Decoy defense / 7 points'", "title:'Choose the right part for each job',section:'Reem / Component strategy'")
  b=b.replace('steps:5','steps:4',1)
  a=b.index('html:`');z=b.index('`,notes:',a)
  html='''<div class="body decoy-body"><div class="selection-strip"><span><b>ESP32</b> Wi-Fi + ADC1 + PWM</span><span><b>LDR</b> Fast, calibrated light gesture</span><span><b>OLED + IMU</b> Local feedback + motion</span></div><table class="data-table decoy-table"><thead><tr><th>Our choice</th><th>Why it fits</th><th>Why the alternative conflicts</th></tr></thead><tbody><tr class="reveal" data-step="1"><td>GPIO34 / ADC1</td><td>Samples light while Wi-Fi is active.</td><td>ADC2 access competes with Wi-Fi.</td></tr><tr class="reveal" data-step="2"><td>Positional SG90</td><td>Defined commands suit a physical latch.</td><td>Continuous rotation controls speed.</td></tr><tr class="reveal" data-step="3"><td>3.3 V-compatible signals</td><td>Protect the ESP32 input levels.</td><td>A verified 5 V output needs level conversion.</td></tr><tr class="reveal" data-step="4"><td>USB current budget</td><td>Consider actuator inrush and stall current.</td><td>An oversized actuator can cause brownouts.</td></tr></tbody></table><p class="fine reveal" data-step="4">Engineering selection criteria. Identify a particular supplied decoy only when verified.</p></div>'''
  b=b[:a]+'html:`'+html+b[z:]
  return setnotes(b,'''<p>Reem: explain one engineering reason per row. ADC1 stays available with classic ESP32 Wi-Fi. Positional servo commands suit the latch better than speed commands. Verify actual signal voltages; supply voltage alone does not determine the module output level. Treat actuator current as a budget to validate, not a measured immunity claim.</p><p>The three selected functions above support the core sequence: controller, calibrated environmental action, and immediate local feedback plus motion supervision. Do not invent a list of physically dispensed or bench-tested decoys.</p>''')
 s=alter(6,components)
 # Preserve the animated phone and clearly identify its actual creator.
 def mobile(b):
  b=b.replace("title:'We gave the safe a mobile companion'", "title:'More than telemetry: a mobile companion'")
  b=b.replace('BEYOND THE REQUIRED DELIVERABLES','BUILT BY ALI / BEYOND THE REQUIRED DELIVERABLES')
  b=b.replace('A dedicated Flutter view','One useful view of the safe')
  b=b.replace('Recovery stays visible','Recovery belongs in the interface')
  b=b.replace('Local control stays local','Access decisions stay local')
  return setnotes(b,'''<p>Ali: take 55 seconds for the mobile application you built. Say: “We extended required telemetry into a dedicated mobile companion. It brings the safe state, light reading, failed attempts, commanded latch position and recovery visibility into one interface.” Demonstrate the actual phone when ready.</p><p>Explain its value to a user, not just the Flutter implementation. It is an extra deliverable and a team distinction, not an automatic scoring bonus. Do not claim competitors lack all dashboards.</p><p>The displayed mockup is explicitly illustrative until an actual screenshot is added. It is not live data. Do not invent notifications, remote unlocking, encryption or device feedback. The app subscribes; local firmware retains access control.</p>''')
 s=alter(10,mobile)
 # Reem finishes the story with an easy physical demonstration and team close.
 def demo(b):
  b=b.replace('35-second live demonstration','40-second team demonstration')
  b=b.replace('<b>Current limits:</b> audible siren absent. Full LDR disconnect coverage, physical power-cut acceptance, and fault-response timing need measured evidence.', '<b>Engineering validation:</b> complete LDR disconnect coverage, power-cut acceptance and physical fault-response timing require measured evidence.')
  return setnotes(b,'''<p>Reem narrates this 40-second demonstration: enter the PIN, expose then cover the LDR, observe the latch opening and relocking, then compare the actual phone and serial status. Ali may hold the phone and Basel may assist silently, keeping the speaking order clear.</p><p>Prepare the hardware and network before the slot. Do not open a judging page. If the jury requests a fault test, use the actual safe and distinguish the observed result from an unmeasured guarantee.</p><p>Physical fault-response timing, full analog-disconnect coverage and power-cut acceptance still require measured evidence. Do not certify the submitted video; it was not fully analyzed at the user's request.</p>''')
 s=alter(11,demo)
 def closing(b):
  b=b.replace('Ali answers Firmware/FSM/NVS questions; Reem answers hardware, power and fault-detection questions; Basel answers MQTT, local HMI and mobile-app questions.', 'Basel answers leadership, IoT and local-HMI questions; Ali answers firmware, persistence and mobile-application questions; Reem answers hardware, component and wiring questions.')
  return b
 s=alter(12,closing)
 # There is no app/source screenshot evidence that should be invented.
 s=s.replace('the mobile app and local HMI','local HMI').replace('Basel presents IoT telemetry, local HMI','Basel presents IoT telemetry and local HMI')
 # The three anticipated-question scenes take the slots freed by merged scenes.
 at=s.index('\n];',s.index('const slides=['))
 s=s[:at].rstrip()+',\n'+',\n'.join(qas)+s[at:]
 old_start=s.index('slides.forEach((slide,index)=>{slide.story=index+1;});')
 old_end=s.index("const stage=document.getElementById('stage');",old_start)
 schedule='''
const guideOrder=[1,9,13,5,8,10,14,3,6,15,11,12];
const guideSeconds=[35,30,25,45,35,55,30,35,45,30,40,15];
const guideSpeakers=['Basel','Basel','Basel','Ali','Ali','Ali','Ali','Reem','Reem','Reem','Reem','Reem'];
const people={Basel:{name:'Basel Shrief',role:'Team leader / IoT + local HMI',color:'#00a9d6'},Ali:{name:'Ali Mahmoud Ahmed',role:'Firmware / mobile application',color:'#f18b63'},Reem:{name:'Reem Khalid',role:'Hardware / component strategy',color:'#70b847'}};
const orderedSlides=guideOrder.map(story=>slides.find(slide=>slide.story===story));
slides.splice(0,slides.length,...orderedSlides);
slides.forEach((slide,index)=>{slide.seconds=guideSeconds[index];slide.short=guideSeconds[index];slide.speaker=guideSpeakers[index];slide.presenter=people[slide.speaker];});
const branding=BRAND_ASSETS;
const footerBranding=(index)=>`<div class="academic-brand"><img src="${branding.cufe}" alt="Faculty of Engineering, Cairo University crest"/><div><b>Cairo University</b><small>Faculty of Engineering</small></div></div><div class="footer-rab">RAB / TEAM 16<small>TECHQUEST 2026 · ${String(index+1).padStart(2,'0')} / 12</small></div><div class="organizer-brands"><img class="ois-logo" src="${branding.ois}" alt="Origin Integrated Systems (OIS)"/><img class="eme-logo" src="${branding.eme}" alt="ITIDA / EME Innovation Labs Giza"/><img class="creativa-logo" src="${branding.creativa}" alt="CREATIVA"/></div>`;
'''.replace('BRAND_ASSETS',__import__('json').dumps(assets,separators=(',',':')))
 s=s[:old_start]+schedule+'\n'+s[old_end:]
 # Presenter name is projected; navigation controls never are.
 s=s.replace("${i!==0&&!s.custom?", "<div class=\"presenter-tag\" style=\"--person:${s.presenter.color}\"><i></i><b>${s.presenter.name}</b><span>${s.presenter.role}</span></div>${i!==0&&!s.custom?")
 f_start=s.index('<div class="foot"><span><span class="mark">',s.index('stage.innerHTML='))
 f_end=s.index('</div></section>`)',f_start)
 s=s[:f_start]+'<div class="foot branded-foot">${footerBranding(i)}'+s[f_end:]
 # Remove only the motion decoration belonging to the dropped authentication scene.
 a=s.index(' // 2. The same three steps');z=s.index(' // 3. Packets follow',a)
 s=s[:a]+s[z:]
 # Add preview-only, named jump points for each speaker's contiguous section.
 dock='''<nav class="presenter-nav" id="presenterNav" aria-label="Jump to a presenter section"><button class="presenter-jump" data-part="Basel" data-target="0" title="Basel · opening, IoT and design questions · slides 1–3"><i style="--person:#00a9d6"></i><b>Basel</b><span>01–03</span></button><button class="presenter-jump" data-part="Ali" data-target="3" title="Ali · firmware, mobile app and design questions · slides 4–7"><i style="--person:#f18b63"></i><b>Ali</b><span>04–07</span></button><button class="presenter-jump" data-part="Reem" data-target="7" title="Reem · hardware, choices and team demonstration · slides 8–12"><i style="--person:#70b847"></i><b>Reem</b><span>08–12</span></button></nav>'''
 s=s.replace('<aside class="notes"',dock+'\n<aside class="notes"',1)
 s=s.replace("const mainCount=12;", "const mainCount=12;\ndocument.querySelectorAll('.presenter-jump').forEach(button=>button.addEventListener('click',()=>show(Number(button.dataset.target))));")
 s=s.replace("const s=slides[current];$('speakerLabel')", "const s=slides[current];document.querySelectorAll('.presenter-jump').forEach(button=>{const active=button.dataset.part===s.speaker;button.classList.toggle('current',active);button.setAttribute('aria-current',active?'step':'false')});$('speakerLabel')")
 s=s.replace('(innerHeight-82)/900','(innerHeight-150)/900')
 # App's new position remains six, rather than the old index nine.
 s=s.replace("setAppImage(reader.result);show(9);", "setAppImage(reader.result);show(slides.findIndex(slide=>slide.story===10));")
 # Footer assets are embedded; preserve their source attribution in speaker notes.
 s=s.replace('Diagrams are original illustrations.', 'Brand assets: Cairo Engineering official site (eng.cu.edu.eg/wp-content/uploads/2014/12/logo221.png); OIS / ITIDA-EME / CREATIVA native transparent images extracted from the supplied presentation guide. Diagrams are original illustrations.')
 s=s.replace('12 slides / three speakers / 7-minute pitch + 3-minute Q&amp;A', 'Basel 01–03 → Ali 04–07 → Reem 08–12 / 7-minute pitch + 3-minute jury defense')
 s=s.replace('All three present their own subsystem.', 'Ali also owns the mobile application. Each section includes anticipated design questions before the final jury Q&amp;A.')
 css='''
/* Shared institutional branding and contiguous speaker chapters. */
.stage{top:50%}.presenter-tag{position:absolute;right:82px;top:23px;display:flex;align-items:center;gap:10px;font-size:16px;color:var(--muted);z-index:3}.presenter-tag i,.presenter-jump i{display:inline-block;width:8px;height:8px;border-radius:50%;background:var(--person);box-shadow:0 0 0 4px color-mix(in srgb,var(--person) 12%,transparent)}.presenter-tag b{font-size:17px;color:var(--ink)}.presenter-tag span{font-size:14px;border-left:1px solid #8ca6b444;padding-left:11px}
.branded-foot{height:50px;bottom:15px;gap:20px;font-size:13px;letter-spacing:0}.academic-brand{display:flex;align-items:center;gap:12px;min-width:300px}.academic-brand img{width:49px;height:49px;object-fit:contain}.academic-brand b{font-size:16px;color:var(--ink);display:block}.academic-brand small{display:block;font-size:13px;margin-top:4px}.footer-rab{font-size:13px;letter-spacing:1px;text-align:center;font-weight:700;color:var(--cyan)}.footer-rab small{display:block;font-size:11px;letter-spacing:.7px;color:var(--muted);margin-top:7px;font-weight:400}.organizer-brands{display:flex;align-items:center;justify-content:flex-end;gap:23px;width:360px}.organizer-brands img{object-fit:contain;display:block}.ois-logo{width:132px;height:43px}.eme-logo{width:94px;height:50px}.creativa-logo{width:96px;height:49px}
.presenter-nav{position:fixed;bottom:14px;left:50%;transform:translateX(-50%);display:flex;gap:5px;padding:6px;background:#fff;border:1px solid #dce8ed;border-radius:13px;box-shadow:0 6px 24px #17344712;z-index:25}.presenter-jump{display:flex;align-items:center;gap:12px;background:transparent;border:0;border-radius:8px;padding:12px 20px;color:var(--muted);font-size:13px}.presenter-jump b{font-size:14px}.presenter-jump span{font-size:11px;opacity:.7}.presenter-jump:hover,.presenter-jump.current{background:var(--light);color:var(--ink)}.presenter-jump.current i{box-shadow:0 0 0 5px color-mix(in srgb,var(--person) 16%,transparent)}body.presenting .presenter-nav{display:none!important}
.firmware-integrated>.svg{height:445px}.firmware-integrated .note-line{margin-top:12px}.runtime-strip{display:grid;grid-template-columns:1fr 1fr 1.2fr;gap:24px;margin-top:18px}.runtime-strip>div{border-top:2px solid var(--cyan);padding:12px 0}.runtime-strip b{display:block;font-size:21px}.runtime-strip span{display:block;font-size:17px;color:var(--muted);margin-top:8px}
.hardware-integrated>.svg{height:460px}.hardware-band{display:grid;grid-template-columns:1fr 1fr 1fr;gap:25px}.hardware-band b{display:block;font-size:21px}.hardware-band span{display:block;font-size:18px;margin-top:7px;color:var(--muted)}
.selection-strip{display:grid;grid-template-columns:1fr 1fr 1fr;gap:25px;margin:0 0 27px}.selection-strip span{font-size:19px;color:var(--muted);border-left:3px solid var(--cyan);padding:8px 15px}.selection-strip b{display:block;font-size:23px;color:var(--ink);margin-bottom:7px}.decoy-table td:first-child{width:27%}.decoy-table td:last-child{width:38%}.decoy-table td{padding:22px 18px}
.defense-layout{margin-top:70px}.defense-cards{display:grid;grid-template-columns:repeat(3,1fr);gap:38px}.defense-card{border-top:3px solid var(--accent,var(--cyan));padding:27px 23px 25px;background:var(--light);min-height:325px}.defense-top{display:flex;align-items:center;gap:12px;color:var(--accent,var(--cyan));margin-bottom:25px}.defense-top svg{width:32px;height:32px;flex:none}.defense-top span{font-size:13px;letter-spacing:1.5px;font-weight:700}.defense-card h3{font-size:29px;line-height:1.22;margin-bottom:20px}.defense-card p{font-size:24px;line-height:1.5;color:var(--muted);margin:0}.defense-takeaway{margin-top:42px;font-size:24px}
.cover-copy .members{font-size:18px;line-height:1.9}.cover-copy .members b{font-size:16px}.cover-copy .teamline{margin-top:28px}
@media(max-width:650px){.presenter-tag{font-size:13px}.presenter-jump{gap:8px;padding:10px 12px}.presenter-jump span{display:none}.presenter-nav{bottom:10px}.brand{font-size:10px}.brand svg{width:17px}}
@media print{.presenter-nav{display:none!important}}
'''
 if dark:css+='''
.presenter-nav{background:#12243a;border-color:#31495f;box-shadow:0 6px 25px #0005}.organizer-brands .ois-logo{filter:brightness(0) invert(1)}.defense-card{background:#142a3f}.selection-strip span{border-color:#36d4ef}
'''
 else:css+='''
.organizer-brands .eme-logo,.organizer-brands .creativa-logo{filter:brightness(0)}
'''
 s=s.replace('</style>',css+'</style>')
 # Obsolete paragraphs have been replaced, not merely hidden from the audience.
 assert not re.search(r'\b(buzzer|siren|sounder|audible|silent)\b',s,re.I),re.findall(r'.{0,60}\b(?:buzzer|siren|sounder|audible|silent)\b.{0,60}',s,re.I)
 assert sum([35,30,25,45,35,55,30,35,45,30,40,15])==420
 p.write_text(s,encoding='utf-8')
 Path('tmp/'+p.stem+'_presenter_check.js').write_text(re.findall(r'<script>([\s\S]*?)</script>',s)[-1],encoding='utf-8')
 print(filename, 'updated; 12 slides; Basel → Ali → Reem; 420 seconds; embedded transparent branding.')
