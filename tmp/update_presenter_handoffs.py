from pathlib import Path
import re, subprocess

css='''
/* Presenter handoffs share the slide canvas without adding a slide or click. */
.speaker-handoff{position:absolute;inset:0;z-index:15;display:grid;place-content:center;text-align:center;background:color-mix(in srgb,var(--paper) 96%,transparent);pointer-events:none;visibility:hidden;opacity:0}
.speaker-handoff.play{visibility:visible;animation:handoffScreen 1.5s ease both}
.handoff-kicker{font-size:16px;letter-spacing:4px;color:var(--muted);text-transform:uppercase;margin-bottom:24px}
.handoff-names{display:flex;align-items:center;justify-content:center;gap:40px;font-size:67px;font-weight:800;color:var(--ink)}
.handoff-names .incoming{color:var(--next-person)}
.handoff-track{width:200px;height:3px;background:color-mix(in srgb,var(--cyan) 22%,transparent);position:relative}
.handoff-track::after{content:'';position:absolute;left:0;top:-6px;width:15px;height:15px;border-radius:50%;background:var(--next-person);box-shadow:0 0 24px var(--next-person);animation:handoffTravel 1.1s cubic-bezier(.2,.7,.2,1) both}
.handoff-topic{font-size:27px;color:var(--muted);margin-top:28px}
.app-handoff{font-size:13px;letter-spacing:.6px;display:block;margin-bottom:8px;color:var(--cyan);font-weight:700}
.selected-caption.reem-answer{font-size:22px;line-height:1.45;gap:18px}
.selected-caption.reem-answer b{color:var(--ink);white-space:nowrap}
@keyframes handoffScreen{0%{opacity:0;transform:translateX(-32px)}12%,65%{opacity:1;transform:translateX(0)}100%{opacity:0;visibility:hidden;transform:translateX(40px)}}
@keyframes handoffTravel{0%{transform:translateX(0);background:var(--cyan)}100%{transform:translateX(190px);background:var(--next-person)}}
body.reduce-motion .speaker-handoff{display:none!important}
@media(prefers-reduced-motion:reduce){.speaker-handoff{display:none!important}}
'''

cue_notes=[
'''<p><b>Basel / 45 seconds:</b> Open as team leader. State the threat model, introduce each actual subsystem owner, and explain the local-first security goal. Speaking allocation differs from implementation ownership: Reem chose and connected hardware, Ali built firmware and mobile, Basel owns IoT/local HMI and leads the system explanation.</p><p><b>Handoff to Ali, included in your 45 seconds:</b> “That is what we set out to protect. Ali will show how every security decision becomes a clear firmware state.”</p><p><b>Ali opens slide 2:</b> “Thanks, Basel. Every input passes through this state machine before the latch can open.”</p>''',
'''<p><b>Ali / 90 seconds:</b> Keep the technical explanation below. Finish with: “Those rules only work if the hardware stays supervised. Basel will show how the signals and power paths support them.”</p><p><b>Basel opens slide 3:</b> “Exactly. We built the connections around those security rules, with Reem selecting and wiring the hardware.”</p>''',
'''<p><b>Basel / 75 seconds:</b> You present the pin map, supply branches and fault response. Reem remains the hardware implementation owner. Explain the connection diagram first, then power and shared I²C, then the lock-first fault path. Keep qualifications from the technical notes below.</p><p><b>Handoff to Reem:</b> “That explains how everything connects. Reem chose and connected these parts, and she will explain the job each one does.”</p><p><b>Reem opens slide 4:</b> “We chose each component for a specific job.”</p>''',
'''<p><b>Reem / 60 seconds / rehearsable script:</b> “We chose each component for a specific job. The ESP32 reads the inputs, controls the latch and sends status over Wi-Fi. The LDR lets the user complete the light step quickly, and we calibrated it for our environment. The positional SG90 moves the latch between our open and locked commands. The OLED guides the user locally, while the motion sensor watches for shock and tilt. Three buttons let the user enter the PIN. My answer to ‘Why these parts?’ is simple: each part directly supports a required function. Basel will now explain why the alternatives were a poor fit.”</p><p><b>Delivery:</b> Point to one card at a time, approximately 12 seconds per card. Use the final 12 seconds for the buttons, question and handoff. You do not need to recite calibration values or explain power-cut recovery. Those details remain visible for reference. Basel takes the decoy and electrical-risk explanation. For individual jury questions about your own hardware work, answer what you actually selected and connected.</p><p><b>Basel opens slide 5:</b> “The same selection process also gave us clear reasons to reject the alternatives.”</p>''',
'''<p><b>Basel / 60 seconds:</b> You deliver the four engineering trade-offs and the anticipated signal-voltage answer. Keep one reason per row. This is now your technical section.</p><p><b>Bridge into slide 6:</b> “Those choices keep the security decisions local. The next step is making the safe’s status visible.” You remain the speaker for the first 20 seconds of slide 6.</p>''',
'''<p><b>Basel 20 seconds, then Ali 25 seconds / 45 total:</b> Basel explains ESP32 to HiveMQ to the monitoring views, the status schema, and why local control continues through a Wi-Fi interruption. Briefly point to saved-state recovery and broker acknowledgement without repeating Ali’s slide 2. At build 3, after the JSON appears, say: “That is the IoT link I built. Ali took that visibility further with the mobile companion he developed.”</p><p><b>Ali enters on the same slide:</b> “The app gives that status a dedicated mobile view. It shows the safe state, failed attempts and sensor readings, while access decisions stay on the ESP32.” Point to the phone and credit the extra deliverable. Use actual phone data in the demo. End: “Basel, let’s show the complete sequence on the real system.”</p><p><b>Basel opens slide 7:</b> “Let’s bring the hardware, firmware and app together in one real sequence.”</p>''',
'''<p><b>Basel / final 45 seconds:</b> You narrate the real normal cycle, then invite the jury to choose a stress test. Ali handles the actual app and serial view. Reem can operate the three buttons and light action after rehearsal, without a second speaking section. Use actual results and retain the limitations below.</p><p><b>Closing line, before 07:00:</b> “That completes our demonstration. We are ready for your questions and your chosen stress test.” Each actual subsystem owner then answers their own jury questions.</p>'''
]

js='''
const deliveryNotes=DELIVERY_NOTES;
slides.forEach((slide,index)=>{
  slide.notes=deliveryNotes[index]+(index===3?'':slide.notes
    .replace('Reem: point to each input and output.','Basel: point to each input and output.')
    .replace('<b>Reem / 60 seconds:</b>','<b>Basel / 60 seconds:</b>')
    .replace('let Reem deliver it in her own words','let Basel deliver it in his own words')
    .replace('Reem narrates one real normal cycle','Basel narrates one real normal cycle')
    .replace('Basel and Ali may assist with the real phone and data','Ali handles the real phone and data'));
});
slides[0].notes=deliveryNotes[0];
slides[5].notes=deliveryNotes[5]+slides[5].notes.slice(slides[5].notes.indexOf('<p>The phone'));
slides[4].html=slides[4].html.replace('Reem’s design answer','Basel’s design answer');
slides[3].html=slides[3].html
 .replace('Wi-Fi, ADC1 and PWM support sensing, the latch and telemetry in one controller.','Reads the sensors, controls the latch and sends status over Wi-Fi.')
 .replace('A fast light gesture. Separate thresholds and dwell reject jitter and pre-covered input.','A quick light action completes the second step. Calibration keeps it consistent.')
 .replace('Defined latch commands suit the mechanism.','Moves the latch between our open and locked commands.')
 .replace('Immediate local guidance plus shock and tilt supervision on one shared I²C bus.','The screen guides the user. The motion sensor watches for shock and tilt.')
 .replace('selected-caption reveal','selected-caption reem-answer reveal')
 .replace('Three debounced buttons keep PIN editing local. Each component serves a required function.','<span><b>Reem’s design answer</b><br>“Why these parts?” Each one directly supports a required function.</span>');
slides[5].html=slides[5].html.replace('MOBILE COMPANION BUILT BY ALI / EXTRA DELIVERABLE','MOBILE COMPANION BUILT BY ALI / EXTRA DELIVERABLE');
const handoffs={
 '0-1':{from:'Basel',to:'Ali',topic:'How the firmware makes each decision',color:'#f18b63'},
 '1-2':{from:'Ali',to:'Basel',topic:'How hardware supports the security logic',color:'#00a9d6'},
 '2-3':{from:'Basel',to:'Reem',topic:'The right component for each job',color:'#70b847'},
 '3-4':{from:'Reem',to:'Basel',topic:'Why we rejected the alternatives',color:'#00a9d6'},
 '5-6':{from:'Ali',to:'Basel',topic:'One real system demonstration',color:'#00a9d6'}
};
function playHandoff(key){
 const cue=handoffs[key],panel=document.getElementById('speakerHandoff');
 panel.classList.remove('play');
 if(!cue||document.body.classList.contains('reduce-motion')||matchMedia('(prefers-reduced-motion: reduce)').matches)return;
 panel.style.setProperty('--next-person',cue.color);
 panel.innerHTML=`<div class="handoff-kicker">RAB / presenting together</div><div class="handoff-names"><span>${cue.from}</span><i class="handoff-track"></i><span class="incoming">${cue.to}</span></div><div class="handoff-topic">${cue.topic}</div>`;
 void panel.offsetWidth;panel.classList.add('play');
}
'''
import json
js=js.replace('DELIVERY_NOTES',json.dumps(cue_notes,ensure_ascii=False))
for name in ['OurPresenetationRAB.html','OurPresenetationRAB_Dark.html']:
 p=Path(name);s=p.read_text(encoding='utf-8')
 Path('tmp/'+p.stem+'_before_presenter_handoffs.html').write_text(s,encoding='utf-8')
 assert 'const deliveryNotes=' not in s
 s=s.replace('</style>',css+'\n</style>',1)
 s=s.replace("const guideSpeakers=['Basel','Ali','Reem','Reem','Reem','Basel + Ali','Reem'];","const guideSpeakers=['Basel','Ali','Basel','Reem','Basel','Basel + Ali','Basel'];")
 s=s.replace("role:'Hardware / component strategy'","role:'Hardware connections / selected components'")
 s=s.replace('title="Leader / opening and IoT"','title="Team leader / architecture, trade-offs, IoT and demo"').replace('<span>01 / 06</span>','<span>01 / 03 / 05–07</span>')
 s=s.replace('data-part="Reem" data-target="2" title="Hardware / parts / real demo"','data-part="Reem" data-target="3" title="Selected components / 60-second explanation"').replace('<span>03–05 / 07</span>','<span>04</span>')
 s=s.replace('const footerBranding=',js+'\nconst footerBranding=',1)
 s=s.replace("const sections=[...stage.querySelectorAll('.slide')];","stage.insertAdjacentHTML('beforeend','<div class=\"speaker-handoff\" id=\"speakerHandoff\" aria-hidden=\"true\"></div>');\nconst sections=[...stage.querySelectorAll('.slide')];")
 s=s.replace('function show(index,step=0,updateHash=true){current=', 'function show(index,step=0,updateHash=true){const previous=current,previousBuild=build;current=')
 s=s.replace("const s=slides[current];document.querySelectorAll('.presenter-jump')", "if(previous!==current)playHandoff(`${previous}-${current}`);else if(current===5&&previousBuild<3&&build===3){handoffs.mobile={from:'Basel',to:'Ali',topic:'The mobile companion Ali built',color:'#f18b63'};playHandoff('mobile');}const s=slides[current];document.querySelectorAll('.presenter-jump')",1)
 p.write_text(s,encoding='utf-8')
 code='\n'.join(body for attrs,body in re.findall(r'<script([^>]*)>(.*?)</script>',s,re.S) if 'application/json' not in attrs)
 Path('tmp/'+p.stem+'_handoff_check.js').write_text(code,encoding='utf-8')
 print('Updated',name)
