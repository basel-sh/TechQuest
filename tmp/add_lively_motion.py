from pathlib import Path
import re
p=Path('OurPresenetationRAB.html')
s=p.read_text(encoding='utf-8')
Path('tmp/OurPresenetationRAB_before_lively_motion.html').write_text(s,encoding='utf-8')
css='''
/* Motion supports the explanation; all existing presenter steps stay intact. */
.slide.active>.eyebrow{animation:kickerEnter .7s var(--ease) both}
.slide.active>h2{animation:headingEnter .8s var(--ease) .08s both}
.slide.active .cover-copy> *{animation:headingEnter .9s var(--ease) both}
.slide.active .cover-copy> :nth-child(2){animation-delay:.08s}
.slide.active .cover-copy> :nth-child(3){animation-delay:.18s}
.slide.active .cover-copy> :nth-child(n+4){animation-delay:.3s}
.motion-packet{offset-distance:0%;offset-rotate:0deg;animation:packetTravel var(--duration,3s) linear var(--delay,0s) infinite;filter:drop-shadow(0 0 5px currentColor)}
.motion-packet.core{filter:none}
.slide:not(.active) *,.reveal:not(.shown) *{animation-play-state:paused!important}
.ambient-orbit{transform-origin:440px 350px;animation:orbitTurn 40s linear infinite}
.ambient-float{animation:artFloat 6s ease-in-out infinite}
.ambient-ripple{transform-box:fill-box;transform-origin:center;animation:rippleOut 4s ease-out var(--delay,0s) infinite}
.radio-wave{animation:radioSignal 3s ease-in-out var(--delay,0s) infinite}
.chip-heart{animation:chipHeartbeat 4s ease-in-out infinite}
.pin-dot{opacity:.2;animation:pinEntry 5s ease-out var(--delay,0s) infinite}
.gesture-shade{transform-origin:center;animation:gestureCover 5s ease-in-out infinite}
.latch-shackle{transition:transform .6s var(--ease)}
.shown .latch-shackle{animation:latchCycle 8s var(--ease) infinite}
.latch-ring{transform:rotate(-90deg);transform-origin:64px 64px;stroke-dasharray:339;stroke-dashoffset:339}
.shown .latch-ring{animation:latchWindow 8s linear infinite}
.power{overflow:hidden}.power::after{content:"";position:absolute;bottom:0;left:0;width:30%;height:3px;background:linear-gradient(90deg,transparent,var(--cyan),transparent);animation:energyStream 3.4s linear infinite}
.power.warm::after{background:linear-gradient(90deg,transparent,var(--orange),transparent);animation-delay:-1.7s}
.ground{position:relative}.ground::after{content:"";display:inline-block;width:8px;height:8px;margin-left:14px;border-radius:50%;background:var(--cyan);box-shadow:0 0 0 5px #00a9d615;animation:chipHeartbeat 3s ease-in-out infinite}
#slide-5[data-build="1"] [data-step="1"] rect,#slide-5[data-build="2"] [data-step="2"] rect,#slide-5[data-build="3"] [data-step="3"]>rect:first-of-type{stroke:#00a9d6;stroke-width:3;animation:stateFocus 2.8s ease-in-out infinite}
#slide-5[data-build="4"] .alarm-emphasis,#slide-5[data-build="5"] .alarm-emphasis{animation:alarmBreathe 3s ease-in-out infinite}
.dwell-fill{transform:scaleX(0);transform-origin:590px 64px}
.shown .dwell-fill{animation:dwellFill 1.4s var(--ease) forwards}
.reveal.shown .sensor-cursor{animation:sensorTravel 2.6s var(--ease) both;offset-rotate:0deg}
.track .segment{position:relative;overflow:hidden}
.track .segment::after{content:"";position:absolute;bottom:0;left:0;width:26%;height:3px;background:linear-gradient(90deg,transparent,#00a9d6,transparent);animation:energyStream 3.6s linear infinite}
.track .segment:nth-of-type(2)::after{animation-delay:1.2s}.track .segment:nth-of-type(3)::after{animation-delay:2.4s}
.guard .segment::after{background:linear-gradient(90deg,transparent,#f78b63,transparent);animation-duration:4.5s}
.verification-ring{stroke-dasharray:220;stroke-dashoffset:220}
.shown .verification-ring{animation:verifyRecord 1.2s var(--ease) both}
.power-fade{animation:powerDip 2.5s ease-in-out infinite}
.broker-halo{transform-origin:625px 255px;animation:brokerPulse 4s ease-out infinite}
.phone-wrap{isolation:isolate}.phone{z-index:1;animation:phoneHover 6s ease-in-out infinite}
.phone-halo{position:absolute;width:440px;height:440px;z-index:-1;border:1px dashed #aadfed;border-radius:50%;animation:orbitTurn 50s linear infinite}
.phone-halo::before,.phone-halo::after{content:"";position:absolute;width:13px;height:13px;border-radius:50%;background:#00a9d6;left:50%;top:-7px;box-shadow:0 0 0 7px #00a9d610}
.phone-halo::after{top:auto;bottom:-7px;background:#70b847;box-shadow:0 0 0 7px #70b84710}
.phone .appchart path:last-child{stroke-dasharray:350;stroke-dashoffset:350;animation:chartWrite 5s var(--ease) infinite}
.bonus{position:relative;overflow:hidden}.bonus::after{content:"";position:absolute;inset:-60% auto -60% -40%;width:30%;background:linear-gradient(90deg,transparent,#ffffffb3,transparent);transform:skewX(-25deg);animation:bonusSheen 6s ease-in-out infinite}
.app-feature.shown{animation:featureEmphasis .9s ease-out both}
.demo-open{display:none}#slide-11[data-build="3"] .demo-locked{display:none}#slide-11[data-build="3"] .demo-open{display:block}
#slide-11[data-build="4"] .demo-phone-highlight{animation:demoPhone 3s ease-in-out infinite}
.demo-step::before{transition:background .4s,color .4s,box-shadow .4s}
#slide-11[data-build="1"] .demo-step[data-step="1"]::before,#slide-11[data-build="2"] .demo-step[data-step="2"]::before,#slide-11[data-build="3"] .demo-step[data-step="3"]::before,#slide-11[data-build="4"] .demo-step[data-step="4"]::before{background:var(--cyan);color:white;box-shadow:0 0 0 7px #00a9d612}
.pillars .icon-disc{position:relative;background:var(--color);color:white;border-radius:50%;display:grid;place-items:center}
.pillars .icon-disc::after{content:"";position:absolute;inset:-7px;border:1px solid var(--color);border-radius:50%;opacity:.25;animation:pillarHalo 4s ease-in-out infinite}
.pillar:nth-child(2) .icon-disc::after{animation-delay:1s}.pillar:nth-child(3) .icon-disc::after{animation-delay:2s}
@keyframes kickerEnter{from{opacity:0;letter-spacing:5px;transform:translateY(8px)}to{opacity:1;transform:none}}
@keyframes headingEnter{from{opacity:0;transform:translateY(16px)}to{opacity:1;transform:none}}
@keyframes packetTravel{0%{offset-distance:0%;opacity:0}8%,85%{opacity:1}100%{offset-distance:100%;opacity:0}}
@keyframes orbitTurn{to{transform:rotate(360deg)}}
@keyframes artFloat{50%{transform:translateY(-7px)}}
@keyframes rippleOut{0%{transform:scale(.9);opacity:.35}80%,100%{transform:scale(1.15);opacity:0}}
@keyframes radioSignal{0%,100%{opacity:.25}35%,65%{opacity:1}}
@keyframes chipHeartbeat{0%,100%{opacity:.7}50%{opacity:1;filter:drop-shadow(0 0 5px #00a9d655)}}
@keyframes pinEntry{0%,10%{opacity:.2}25%,80%{opacity:1}95%,100%{opacity:.2}}
@keyframes gestureCover{0%,20%,100%{opacity:0;transform:translateY(55px)}45%,75%{opacity:.6;transform:translateY(0)}}
@keyframes latchCycle{0%,8%,88%,100%{transform:translateY(0)}18%,75%{transform:translateY(-11px)}}
@keyframes latchWindow{0%,15%{stroke-dashoffset:339;opacity:1}77%{stroke-dashoffset:0;opacity:1}89%,100%{stroke-dashoffset:0;opacity:0}}
@keyframes energyStream{from{left:-30%}to{left:110%}}
@keyframes stateFocus{50%{stroke:#70b847;stroke-width:4}}
@keyframes alarmBreathe{0%,100%{fill:#fff0f2;stroke-width:2}50%{fill:#ffe3e8;stroke:#ed5964;stroke-width:3}}
@keyframes dwellFill{to{transform:scaleX(1)}}
@keyframes sensorTravel{from{offset-distance:0%;opacity:0}8%{opacity:1}to{offset-distance:100%;opacity:1}}
@keyframes verifyRecord{to{stroke-dashoffset:0}}
@keyframes powerDip{0%,100%{opacity:1}35%,55%{opacity:.25}}
@keyframes brokerPulse{0%{transform:scale(.95);opacity:.45}100%{transform:scale(1.3);opacity:0}}
@keyframes phoneHover{0%,100%{transform:rotate(-5deg) translateY(0)}50%{transform:rotate(-3.8deg) translateY(-7px)}}
@keyframes chartWrite{0%{stroke-dashoffset:350}45%,90%{stroke-dashoffset:0}100%{stroke-dashoffset:350}}
@keyframes bonusSheen{0%,55%{left:-40%}85%,100%{left:140%}}
@keyframes featureEmphasis{from{border-bottom-color:#00a9d6;background:#f0fbfe}to{background:transparent}}
@keyframes demoPhone{50%{stroke:#70b847;stroke-width:4;fill:#e7f7ed}}
@keyframes pillarHalo{50%{inset:-12px;opacity:.5}}
@media(prefers-reduced-motion:reduce){.motion-packet,.sensor-cursor,.phone-halo{display:none}.verification-ring{stroke-dashoffset:0}.dwell-fill{transform:scaleX(1)}}
body.reduce-motion .motion-packet,body.reduce-motion .sensor-cursor,body.reduce-motion .phone-halo{display:none}body.reduce-motion .verification-ring{stroke-dashoffset:0}body.reduce-motion .dwell-fill{transform:scaleX(1)}
@media print{*,*::before,*::after{animation:none!important;transition:none!important}.motion-packet,.sensor-cursor,.phone-halo{display:none!important}.verification-ring{stroke-dashoffset:0}.dwell-fill{transform:scaleX(1)}}
'''
s=s.replace('</style>',css+'</style>')
js=r'''
function enrichMotion(){
 const NS='http://www.w3.org/2000/svg';
 const sel=(n,q)=>document.querySelector(`#slide-${n} ${q}`);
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
 const auth=document.querySelectorAll('#slide-2 .icon-disc');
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
 // 6. A cursor writes the explanatory trace, followed by the dwell indicator.
 const trace=sel(6,'g[data-step="2"] path').getAttribute('d');
 add(sel(6,'g[data-step="2"]'),`<circle class="sensor-cursor" r="8" fill="white" stroke="#00a9d6" stroke-width="4" style="offset-path:path('${trace}')"/>`);
 add(sel(6,'g[data-step="3"]'),'<rect class="dwell-fill" x="590" y="61" width="280" height="6" rx="3" fill="#70b847"/>');
 // 8. Persistent memory is highlighted between the power loss and restoration.
 document.querySelectorAll('#slide-8 .recovery .svg').forEach((art,i)=>{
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
 add(mqtt,`<g class="reveal" data-step="5"><path d="M515 292H270" stroke="#70b847" stroke-width="2" stroke-dasharray="5 7" fill="none"/><text x="393" y="322" text-anchor="middle" class="tiny" style="fill:#50882f">Broker PUBACK</text>${motion('M515 292H270','#70b847',.6,3)}</g>`);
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
'''
needle="const sections=[...stage.querySelectorAll('.slide')];"
assert needle in s
s=s.replace(needle,needle+'\n'+js)
s=s.replace("if(i===current)el.querySelectorAll('[data-step]').forEach(n=>n.classList.toggle('shown',Number(n.dataset.step)<=build));", "if(i===current){el.dataset.build=String(build);el.querySelectorAll('[data-step]').forEach(n=>n.classList.toggle('shown',Number(n.dataset.step)<=build));}")
assert s.count("{title:")==12
p.write_text(s,encoding='utf-8')
Path('tmp/presentation-check.js').write_text(s.split('<script>\n',1)[1].split('</script>',1)[0],encoding='utf-8')
print('Added richer motion to the existing 12 slides. Step counts and full-screen mode preserved.')
