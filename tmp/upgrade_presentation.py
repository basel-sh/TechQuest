from pathlib import Path
import re

p = Path('Sentinel_Vault.html')
s = p.read_text(encoding='utf-8')
Path('tmp/Sentinel_Vault_before_motion.html').write_text(s, encoding='utf-8')

# Remove the actual appendix definitions, rather than hiding them in navigation.
start = s.index("{title:'Pin map and calibrated interfaces'")
end = s.index('\n];', start)
s = s[:start].rstrip().removesuffix(',') + s[end:]
s = s.replace('12 main slides. Technical appendix follows the closing slide.', '12 slides / three speakers / 10-minute pitch + 5-minute Q&amp;A')
s = s.replace('<p><kbd>Q</kbd> Open technical appendix</p>', '<p><kbd>R</kbd> Replay the current slide from its first step</p>')
s = s.replace('Press Q for the appendix, O for overview, or Page Down to continue into detailed reference slides.', 'Press O for overview. Use the speaker notes for technical detail during questions.')
s = s.replace("case'q':case'Q':show(12);break;", "case'r':show(current);break;")
s = s.replace('class="slide ${i>=12?\'appendix\':\'\'}"', 'class="slide"')
s = s.replace("${i>=12?'TECHNICAL APPENDIX':'TECHQUEST 2026'}", 'TECHQUEST 2026')
s = s.replace("${s.speaker==='Q&A'?'Technical appendix':`Speaker ${s.speaker} / ${s.seconds} seconds`}", '${`Speaker ${s.speaker} / ${s.seconds} seconds`}')
s = re.sub(r'\.appendix \.body\{[^}]*\}', '', s)
s = re.sub(r'\.appendix h2\{[^}]*\}\.appendix \.sub\{[^}]*\}', '', s)

lines=s.splitlines()
def edit(title, fn, steps=None):
    i=next(i for i,l in enumerate(lines) if l.startswith("{title:'"+title+"'"))
    line=lines[i]
    if steps is not None: line=re.sub(r'steps:\d+',f'steps:{steps}',line,count=1)
    lines[i]=fn(line)

def hardware(l):
    a=l.index('${svg(`'); b=l.index("`,'Buttons, light",a)
    l=l[:a]+'''${svg(`<g fill="none" stroke="#b9dfe9" stroke-width="3"><g class="reveal" data-step="1"><path d="M470 95h115v160h45M470 260h160M470 425h115V265h45" class="signal-path"/></g><g class="reveal" data-step="2"><path d="M800 255h100V95h70M800 260h170" class="signal-path"/></g><g class="reveal" data-step="3"><path d="M800 265h100v160h70" class="flow"/></g></g><rect x="630" y="150" width="190" height="220" rx="23" fill="#173f52"/>${use('chip',682,180,85,'white')}<text x="725" y="308" font-size="32" text-anchor="middle" class="white" font-weight="800">ESP32</text><text x="725" y="342" class="small white" text-anchor="middle">Local security logic</text>${node(80,95,'buttons','Three buttons','PIN editing','#00a9d6',1)}${node(80,260,'sun','LDR on ADC1','Analog condition','#f4c83d',1)}${node(80,425,'motion','MPU-family IMU','Shock and tilt','#ed5964',1)}${node(1005,95,'servo','SG90 servo','Latch command','#70b847',2)}${node(1005,260,'display','OLED display','Local guidance','#3785d5',2)}${node(1005,425,'wifi','Wi-Fi / MQTT','Status publication','#00a9d6',3)}'''+l[b:]
    return l.replace('<div class="ribbon" style="margin-top:3px;', '<div class="ribbon reveal" data-step="4" style="margin-top:3px;')
edit('One controller, purposeful components',hardware,4)

def power(l):
    l=l.replace('<div class="power"><div class="voltage">','<div class="power reveal" data-step="1"><div class="voltage">')
    l=l.replace('<div class="ground">','<div class="ground reveal" data-step="2">')
    l=l.replace('<div class="choice"><strong>ADC1','<div class="choice reveal" data-step="3"><strong>ADC1')
    l=l.replace('data-step="1"><strong>Position','data-step="4"><strong>Position')
    l=l.replace('data-step="2"><strong>Programmable','data-step="5"><strong>Programmable')
    return l.replace('<p class="fine" style="margin-top:27px">','<p class="fine reveal" data-step="5" style="margin-top:27px">')
edit('Compatibility starts at the circuit',power,5)

def fsm(l):
    l=l.replace('<path d="M245 143h115m220 0h115m220 0h115" fill="none" stroke="#8cc8da" stroke-width="4" marker-end="url(#arrow)"/>','')
    l=l.replace('<g class="reveal" data-step="1"><rect x="360"','<g class="reveal" data-step="1"><path d="M245 143h115" class="signal-path" fill="none" stroke="#8cc8da" stroke-width="4" marker-end="url(#arrow)"/><rect x="360"')
    l=l.replace('<rect x="695" y="83"','</g><g class="reveal" data-step="2"><path d="M580 143h115" class="signal-path" fill="none" stroke="#8cc8da" stroke-width="4" marker-end="url(#arrow)"/><rect x="695" y="83"')
    l=l.replace('<g class="reveal" data-step="2"><rect x="1030"','<g class="reveal" data-step="3"><path d="M915 143h115" class="signal-path" fill="none" stroke="#8cc8da" stroke-width="4" marker-end="url(#arrow)"/><rect x="1030"')
    l=l.replace('<g class="reveal" data-step="3"><path d="M470','<g class="reveal" data-step="4"><path class="signal-path" d="M470')
    l=l.replace('<rect x="388" y="381"','<rect class="alarm-emphasis" x="388" y="381"')
    return l.replace('<p class="note-line">Every new alarm','<p class="note-line reveal" data-step="5">Every new alarm')
edit('Faults override the opening path',fsm,5)

def ldr(l):
    l=l.replace('<path d="M105 165h1030"','<g class="reveal" data-step="1"><path d="M105 165h1030"')
    l=l.replace('<text x="90" y="28"','</g><text x="90" y="28"')
    l=l.replace('<path d="M115 310','<g class="reveal" data-step="2"><path d="M115 310')
    l=l.replace('class="draw"/><g class="reveal" data-step="1">','class="signal-path"/></g><g class="reveal" data-step="3">')
    l=l.replace('<g class="reveal" data-step="2"><circle cx="890"','<g class="reveal" data-step="4"><circle cx="890"')
    return l.replace('<div class="metrics" style=', '<div class="metrics reveal" data-step="4" style=')
edit('A deliberate gesture beats a noisy reading',ldr,4)

def lanes(l):
    l=l.replace('<div class="ribbon" style="margin-top:15px">','<div class="ribbon reveal" data-step="3" style="margin-top:15px">')
    l=l.replace('<p class="fine" style="margin-top:10px">','<p class="fine reveal" data-step="3" style="margin-top:10px">')
    return l.replace('<div class="segment">Command LOCK</div>', '<div class="segment guard-command">Command LOCK</div>')
edit('Network delays stay outside local control',lanes,3)

def recovery(l):
    l=l.replace('<div class="sequence">','<div class="sequence reveal" data-step="1">')
    l=l.replace('<path d="M40 80h400"','<g class="reveal" data-step="1"><path d="M40 80h400"')
    l=l.replace("${use('storage',200,50,60)}", "</g><g class=\"reveal\" data-step=\"2\">${use('storage',200,50,60)}</g><g class=\"reveal\" data-step=\"3\">")
    l=l.replace("${use('storage',200,50,60,'#ed5964')}", "</g><g class=\"reveal\" data-step=\"2\">${use('storage',200,50,60,'#ed5964')}</g><g class=\"reveal\" data-step=\"3\">")
    l=l.replace("${use('open',380,50,60,'#70b847')}`", "${use('open',380,50,60,'#70b847')}</g>`")
    l=l.replace("${use('lock',380,50,60,'#ed5964')}`", "${use('lock',380,50,60,'#ed5964')}</g>`")
    l=l.replace('${reveal(1,`<div class="outcome">','${reveal(3,`<div class="outcome">').replace('${reveal(2,`<div class="outcome">','${reveal(3,`<div class="outcome">')
    # Keep the whole outcome visible above the persistent-record band.
    l=l.replace('Sensor checks gate opening.<br>Faults override restoration.', 'Opening requires healthy sensors.')
    l=l.replace('Failed attempts persist.<br>The keypad stays disabled.', 'Attempts persist; keypad disabled.')
    return l.replace('<div class="ribbon" style="position:absolute;bottom:115px;', '<div class="ribbon reveal" data-step="4" style="position:absolute;bottom:115px;')
edit('Power loss keeps the saved obligation',recovery,4)

def mqtt(l):
    l=l.replace('<path d="M265 255h250"', '<g class="reveal" data-step="1"><path d="M265 255h250"')
    l=l.replace('<path d="M730 255h170V115h120m-120 140v150h120" marker-end="url(#arrow)" class="flow"/>', '</g><g class="reveal" data-step="2"><path d="M730 255h170V115h120" marker-end="url(#arrow)" class="flow"/></g><g class="reveal" data-step="3"><path d="M900 255v150h120" marker-end="url(#arrow)" class="flow"/></g>')
    l=l.replace('<circle cx="625"', '<g class="reveal" data-step="1"><circle cx="625"')
    l=l.replace('<g class="reveal" data-step="1"><circle cx="1090"', '</g><g class="reveal" data-step="2"><circle cx="1090"')
    l=l.replace('<g class="reveal" data-step="2"><circle cx="1090" cy="405"', '<g class="reveal" data-step="3"><circle cx="1090" cy="405"')
    l=l.replace('<div class="ribbon"><strong>Status', '<div class="ribbon reveal" data-step="4"><strong>Status')
    return l.replace('<div class="ribbon" style="border-color:var(--green)"><strong>Recovery', '<div class="ribbon reveal" data-step="5" style="border-color:var(--green)"><strong>Recovery')
edit('One status stream, two useful views',mqtt,5)

def app(l):
    l=l.replace('<div class="app-feature"><h3>A dedicated', '<div class="app-feature reveal" data-step="1"><h3>A dedicated')
    l=l.replace('data-step="2"><h3>Local', 'data-step="3"><h3>Local')
    return l.replace('data-step="1"><h3>Recovery', 'data-step="2"><h3>Recovery')
edit('We gave the safe a mobile companion',app,3)

def demo(l):
    for i,text in enumerate(['Enter the PIN locally','Expose, then cover the LDR','Observe opening and relocking','Follow the state on the phone'],1):
        l=l.replace(f'<div class="demo-step">{text}', f'<div class="demo-step reveal" data-step="{i}">{text}')
    return l.replace('${reveal(1,`<div class="evidence-strip">', '${reveal(5,`<div class="evidence-strip">').replace('Advance once to disclose', 'After the four demonstration actions, advance to disclose')
edit('See the complete sequence on the bench',demo,5)

def closing(l):
    for i,id in enumerate(['key','storage','phone'],1):
        l=l.replace('<div class="pillar">${disc(\''+id+'\'', '<div class="pillar reveal" data-step="'+str(i)+'">${disc(\''+id+'\'')
    return l
edit('Sentinel Vault',lambda l:l) # cover remains immediate
i=next(i for i,l in enumerate(lines) if "section:'Questions'" in l and l.startswith('{title:'))
lines[i]=closing(lines[i]).replace('steps:0','steps:3')

s='\n'.join(lines)+'\n'
# SVG paths draw only when their explanatory step is revealed; reversing hides
# and rearms them. CSS transforms never replace the SVG geometry transforms.
css='''
.signal-path{stroke-dasharray:1800;stroke-dashoffset:1800}
.reveal.shown .signal-path{animation:signalDraw 1.25s var(--ease) both}
.reveal:not(.shown) .flow{animation-play-state:paused}
.reveal.shown .alarm-emphasis{animation:alarmFocus 1.2s ease-out 1}
.reveal.shown .guard-command{animation:guardFocus 1.2s ease-out 1}
.track .segment{transition:box-shadow .4s,background .4s}
@keyframes signalDraw{to{stroke-dashoffset:0}}
@keyframes alarmFocus{40%{fill:#ffd6dc;stroke:#ed5964;stroke-width:4}}
@keyframes guardFocus{40%{background:#ffdcc8;box-shadow:0 0 0 4px #f78b6366}}
@media(prefers-reduced-motion:reduce){.signal-path{stroke-dashoffset:0}}
body.reduce-motion .signal-path{stroke-dashoffset:0}
@media print{.signal-path{stroke-dashoffset:0!important}}
'''
s=s.replace('</style>',css+'</style>')
s=s.replace("`${build} / ${s.steps} builds`", "`${build} / ${s.steps} steps`")
s=s.replace("case'End':show(11)", "case'End':show(slides.length-1)")
# Keep the removed reference content out of the file entirely.
assert "section:'Appendix" not in s
assert 'technical appendix' not in s.lower()
assert s.count("{title:")==12
p.write_text(s,encoding='utf-8')
scripts=re.findall(r'<script(?: [^>]*)?>([\s\S]*?)</script>',s)
Path('tmp/presentation-check.js').write_text(scripts[-1],encoding='utf-8')
print('Updated 12 slides; appendix removed; animation steps: 0,3,4,5,5,4,3,4,5,3,5,3')
