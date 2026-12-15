from pathlib import Path
import re,json,subprocess

notes=[
 '<p><b>Basel / 45 seconds:</b> Introduce the safe and threat model, then the confirmed roles: Member 1 Basel, leader and Firmware/FSM; Member 2 Ali, Hardware/faults and mobile application; Member 3 Reem, IoT/local HMI. Continue directly into your firmware explanation on slide 2.</p><p><b>Bridge:</b> “I’ll begin with the state machine that controls every access decision.”</p>',
 '<p><b>Basel / 90 seconds:</b> Explain the FSM, nonblocking scheduling, bounded I²C and NVS recovery. The red bus represents fault priority, with a continuous route into TAMPER ALARM. Use the technical notes below.</p><p><b>Handoff to Ali:</b> “Those firmware rules depend on reliable hardware. Ali will show how the connections, power and fault handling support them.”</p><p><b>Ali enters:</b> “Thanks, Basel. Here is how each signal reaches the controller, and how a detected fault commands the latch to lock.”</p>',
 '<p><b>Ali / 75 seconds:</b> Present the pin map, power branches, shared I²C and lock-first fault response. Keep the distinction between configured limits and measured results.</p><p><b>Bridge to slide 4:</b> “Each connection follows from the component’s job. Here is why we selected these parts.”</p>',
 '<p><b>Ali / 60 seconds:</b> Explain one job per component card: ESP32 reads and controls, LDR provides the light step, positional SG90 commands the latch, OLED guides locally and the IMU supervises motion. Explain the relevant calibration only if needed.</p><p><b>Handoff to Basel:</b> “Those are the parts we selected. Basel will explain the control and electrical conflicts that ruled out the alternatives.”</p><p><b>Basel enters:</b> “We rejected each alternative for a specific engineering reason.”</p>',
 '<p><b>Basel / 60 seconds:</b> Explain the four decoy rejection criteria and the signal-voltage answer.</p><p><b>Handoff to Reem:</b> “With the hardware and control decisions covered, Reem will explain how users see the safe’s status.”</p><p><b>Reem enters slide 6:</b> “The safe makes its decisions locally. Our IoT link publishes its status so we can monitor it.”</p>',
 '<p><b>Reem 20 seconds, then Ali 25 seconds / 45 total:</b> Reem covers only IoT/local HMI. Simple script: “The safe makes its decisions locally. Our IoT link publishes its status through HiveMQ. The local display guides the user, and the buttons keep PIN entry on the safe. If Wi-Fi drops, local control continues. Ali will now show the mobile application he built.” At build 3, after the JSON appears, hand over to Ali.</p><p><b>Ali takes the entire mobile application explanation:</b> “I built the mobile companion to give this status a dedicated phone view. It shows the safe state, failed attempts, light reading, commanded latch position and recovery information. Access decisions stay on the ESP32.” Point to the phone, explain the extra deliverable, and use the actual app during the demo. Basel has no mobile application speaking section.</p><p><b>Handoff to Basel:</b> “Basel, let’s show the complete sequence on the real system.”</p>',
 '<p><b>Basel / final 45 seconds:</b> Narrate the local authentication and latch sequence, then invite the jury to choose a stress test. Ali handles and explains every mobile app action or display. Reem can point out local display guidance and the IoT status update if the jury asks.</p><p><b>Basel opens:</b> “Let’s demonstrate the complete sequence on the real system.”</p><p><b>Close:</b> “That completes our demonstration. We are ready for your questions and your chosen stress test.” Reserve 07:00–10:00 for jury Q&amp;A. Basel answers Firmware/FSM, Ali Hardware/faults/mobile, Reem IoT/local HMI.</p>'
]
handoffs="""const handoffs={
 '1-2':{from:'Basel',to:'Ali',topic:'Hardware and fault supervision',color:'#f18b63'},
 '3-4':{from:'Ali',to:'Basel',topic:'Why we rejected the alternatives',color:'#00a9d6'},
 '4-5':{from:'Basel',to:'Reem',topic:'IoT and local user guidance',color:'#70b847'},
 '5-6':{from:'Ali',to:'Basel',topic:'One real system demonstration',color:'#00a9d6'}
};
"""
for name in ['OurPresenetationRAB.html','OurPresenetationRAB_Dark.html']:
 p=Path(name);s=p.read_text(encoding='utf-8')
 Path('tmp/'+p.stem+'_before_role_wire_fix.html').write_text(s,encoding='utf-8')
 old='<path d="M102 127V294H1060V318M355 180V294M1160 127V294H1060" fill="none" stroke="var(--red)" stroke-width="3" marker-end="url(#arrow-red)"/><rect x="410" y="279" width="640" height="31" fill="var(--paper)"/><text x="730" y="301" text-anchor="middle" class="small" style="fill:var(--red)">'
 new='<path class="fault-bus" d="M102 127V294H1295V361H1280" fill="none" stroke="var(--red)" stroke-width="3" stroke-linejoin="round" marker-end="url(#arrow-red)"/><path d="M245 110H215V294M1160 127V294" fill="none" stroke="var(--red)" stroke-width="3" stroke-linejoin="round"/><circle cx="215" cy="294" r="4" fill="var(--red)"/><circle cx="1160" cy="294" r="4" fill="var(--red)"/><text x="730" y="281" text-anchor="middle" class="small" style="fill:var(--red)">'
 assert old in s;s=s.replace(old,new,1)
 s=s.replace("packet('M102 127V294H1060V318','var(--red)',0,4)","packet('M102 127V294H1295V361H1280','var(--red)',0,4)")
 s=s.replace("const guideSpeakers=['Basel','Ali','Basel','Reem','Basel','Basel + Ali','Basel'];","const guideSpeakers=['Basel','Basel','Ali','Ali','Basel','Reem + Ali','Basel'];")
 a=s.index('const people=');b=s.index('\nconst orderedSlides',a)
 s=s[:a]+"const people={Basel:{name:'Basel Shrief',role:'Member 1 / Leader / Firmware + FSM',color:'#00a9d6'},Ali:{name:'Ali Mahmoud Ahmed',role:'Member 2 / Hardware + faults / Mobile app',color:'#f18b63'},Reem:{name:'Reem Khalid',role:'Member 3 / IoT + local HMI',color:'#70b847'},'Reem + Ali':{name:'Reem Khalid + Ali Mahmoud Ahmed',role:'IoT + local HMI / Mobile application',color:'#70b847'}};"+s[b:]
 # Keep the simpler component copy, now presented by Ali.
 a=s.index('const deliveryNotes=');b=s.index('const handoffs=',a)
 oldblock=s[a:b]
 simple=oldblock[oldblock.index('slides[3].html='):oldblock.index('slides[5].html=')].replace('Reem’s design answer','Ali’s design answer')
 newblock='const deliveryNotes='+json.dumps(notes,ensure_ascii=False)+";\n"+'''
slides.forEach((slide,index)=>{
 slide.notes=deliveryNotes[index]+(index===0||index===3?'':slide.notes
  .replace('<b>Ali / 90 seconds:</b>','<b>Basel / 90 seconds:</b>')
  .replace('Reem: point to each input and output.','Ali: point to each input and output.')
  .replace('<b>Reem / 60 seconds:</b>','<b>Basel / 60 seconds:</b>')
  .replace('let Reem deliver it in her own words','let Basel deliver it in his own words')
  .replace('Reem narrates one real normal cycle','Basel narrates one real normal cycle')
  .replace('Basel and Ali may assist with the real phone and data','Ali handles and explains the real phone and data'));
});
slides[1].html=slides[1].html.replace('Ali’s design answer','Basel’s design answer');
slides[4].html=slides[4].html.replace('Reem’s design answer','Basel’s design answer');
slides[5].html=slides[5].html.replace('Basel’s design answer','Reem’s design answer');
slides[5].notes=deliveryNotes[5]+slides[5].notes.slice(slides[5].notes.indexOf('<p>The phone'));
'''+simple
 s=s[:a]+newblock+s[b:]
 a=s.index('const handoffs=');b=s.index('function playHandoff',a);s=s[:a]+handoffs+s[b:]
 s=s.replace("handoffs.mobile={from:'Basel',to:'Ali'","handoffs.mobile={from:'Reem',to:'Ali'")
 s=s.replace('build>=3?people.Ali:people.Basel','build>=3?people.Ali:people.Reem')
 s=s.replace("const active=s.speaker.includes(button.dataset.part);","const active=activePresenter.name===people[button.dataset.part].name;")
 s=s.replace('Basel Shrief <b>Team leader / IoT / HMI</b>','Basel Shrief <b>Member 1 / Leader / Firmware + FSM</b>')
 s=s.replace('Ali Mahmoud Ahmed <b>Firmware + mobile app</b>','Ali Mahmoud Ahmed <b>Member 2 / Hardware + faults / Mobile app</b>')
 s=s.replace('Reem Khalid <b>Hardware + component choices</b>','Reem Khalid <b>Member 3 / IoT + local HMI</b>')
 a=s.index('<nav class="presenter-nav"');b=s.index('</nav>',a)+len('</nav>')
 nav='''<nav class="presenter-nav" id="presenterNav" aria-label="Jump to a presenter section"><button class="presenter-jump" data-part="Basel" data-target="0" title="Member 1 / Leader / Firmware and FSM"><i style="--person:#00a9d6"></i><b>Basel</b><span>01–02 / 05 / 07</span></button><button class="presenter-jump" data-part="Ali" data-target="2" title="Member 2 / Hardware, faults and all mobile application content"><i style="--person:#f18b63"></i><b>Ali</b><span>03–04 / 06 app</span></button><button class="presenter-jump" data-part="Reem" data-target="5" title="Member 3 / IoT and local HMI"><i style="--person:#70b847"></i><b>Reem</b><span>06 IoT / HMI</span></button></nav>'''
 s=s[:a]+nav+s[b:]
 p.write_text(s,encoding='utf-8')
 out=Path('tmp/'+p.stem+'_roles_check.js')
 out.write_text('\n'.join(b for a,b in re.findall(r'<script([^>]*)>(.*?)</script>',s,re.S) if 'application/json' not in a),encoding='utf-8')
 print('Updated',name)
