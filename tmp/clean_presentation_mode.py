from pathlib import Path
import re
p=Path('OurPresenetationRAB.html')
s=p.read_text(encoding='utf-8')
Path('tmp/OurPresenetationRAB_before_fullscreen.html').write_text(s,encoding='utf-8')
css='''
/* Preview controls float above the canvas; presentation mode is slide-only. */
.toolbar{top:10px;left:18px;right:18px;height:38px;bottom:auto;padding:0;background:transparent;border:0;pointer-events:none}
.toolbar .brand,.preview-actions{pointer-events:auto}
.brand{font-size:12px;letter-spacing:1px;background:#ffffffeb;padding:9px 12px;border-radius:8px}
.brand small{display:none}.brand svg{width:20px;height:20px}
.preview-actions{display:flex;align-items:center;gap:7px}
.preview-actions>.tool{background:#fff;box-shadow:0 2px 12px #1734470a}
.preview-actions>.primary{background:var(--cyan);color:white}
.tools{display:none;position:fixed;right:18px;top:56px;width:225px;padding:10px;background:#fff;border:1px solid #dce8ed;border-radius:12px;box-shadow:0 12px 40px #17344722;flex-direction:column;align-items:stretch;pointer-events:auto}
.tools.open{display:flex}.tools .tool{text-align:left;padding:12px}.tools .tool-label{display:inline}.tools .timer{border-left:0;border-top:1px solid #dce8ed;margin:4px 0 0;padding:12px}.bottom,.progress{display:none}
.stage{top:calc(50% + 19px)}
body.presenting{background:white;cursor:none}
body.presenting .toolbar,body.presenting .bottom,body.presenting .progress,body.presenting .notes,body.presenting .overlay,body.presenting .toast{display:none!important}
body.presenting .stage{top:50%;left:50%;box-shadow:none;transform:translate(-50%,-50%) scale(var(--screen-x),var(--screen-y))}
@media print{.preview-actions,.tools,.brand{display:none!important}body.presenting .stage{transform:none;position:static}}
'''
s=s.replace('</style>',css+'</style>')
s=s.replace('SENTINEL VAULT<small>RAB / TECHQUEST 2026</small></div><div class="tools">','RAB / SENTINEL VAULT</div><div class="preview-actions"><button class="tool" id="menuBtn" title="Presentation tools" aria-label="Presentation tools" aria-expanded="false" aria-controls="toolsMenu">•••</button><button class="tool primary" id="fullscreenBtn" title="Slide-only full screen (F)"><svg fill="none" stroke="currentColor" stroke-width="1.8"><use href="#i-expand"/></svg><span>Present</span></button></div><div class="tools" id="toolsMenu">')
s=s.replace('<button class="tool primary" id="fullscreenBtn" title="Full screen (F)"><svg fill="none" stroke="currentColor" stroke-width="1.8"><use href="#i-expand"/></svg><span class="tool-label">Present</span></button>','')
s=s.replace('function fit(){document.documentElement.style.setProperty(\'--scale\',Math.min((innerWidth-32)/1600,(innerHeight-124)/900));}', '''function fit(){const root=document.documentElement;root.style.setProperty('--scale',Math.min((innerWidth-32)/1600,(innerHeight-82)/900));root.style.setProperty('--screen-x',innerWidth/1600);root.style.setProperty('--screen-y',innerHeight/900);}''')
old="async function fullscreen(){try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen();}catch{toast('Use your browser full-screen shortcut (F11).');}}"
new='''function closeTools(){$('toolsMenu').classList.remove('open');$('menuBtn').setAttribute('aria-expanded','false');}
$('menuBtn').onclick=()=>{const open=$('toolsMenu').classList.toggle('open');$('menuBtn').setAttribute('aria-expanded',String(open));};
document.addEventListener('click',e=>{if(!e.target.closest('.toolbar'))closeTools();});
$('toolsMenu').addEventListener('click',e=>{if(e.target.closest('button')&&e.target.closest('button').id!=='timerBtn')closeTools();});
function presentationMode(on){document.body.classList.toggle('presenting',on);closeTools();if(on){closeOverlay();if(notesOpen)toggleNotes();document.activeElement?.blur();}fit();}
async function fullscreen(){if(document.fullscreenElement){await document.exitFullscreen();return;}if(document.body.classList.contains('presenting')){presentationMode(false);return;}presentationMode(true);try{await document.documentElement.requestFullscreen();}catch{/* Clean slide-only mode also works when browser fullscreen is unavailable. */}}
document.addEventListener('fullscreenchange',()=>presentationMode(Boolean(document.fullscreenElement)));'''
assert old in s
s=s.replace(old,new)
s=s.replace("case'Escape':if(notesOpen)toggleNotes();break;", "case'Escape':if(document.body.classList.contains('presenting')){if(document.fullscreenElement)document.exitFullscreen();else presentationMode(false);}else if(notesOpen)toggleNotes();else closeTools();break;")
# Tools intentionally remain off the projected screen, even if a shortcut is pressed.
s=s.replace("case'n':case'N':toggleNotes();break;", "case'n':case'N':if(!document.body.classList.contains('presenting'))toggleNotes();break;")
s=s.replace("case'o':case'O':openOverlay('overview');break;", "case'o':case'O':if(!document.body.classList.contains('presenting'))openOverlay('overview');break;")
s=s.replace("case'?':openOverlay('help');break;", "case'?':if(!document.body.classList.contains('presenting'))openOverlay('help');break;")
s=s.replace('<kbd>F</kbd> Toggle full screen','<kbd>F / Esc</kbd> Slide-only presentation / exit')
s=s.replace('The timer changes to a 5-minute Q&amp;A countdown after the pitch.', 'Present hides every control and fills the screen with the slide. Use arrows or Space to advance, F or Esc to exit. Open the ••• menu for tools in preview. The timer changes to a 5-minute Q&amp;A countdown after the pitch.')
# Never export a copy that starts with presenter tools hidden or an old screen scale.
s=s.replace("copy.style.removeProperty('--scale');", "copy.style.removeProperty('--scale');copy.style.removeProperty('--screen-x');copy.style.removeProperty('--screen-y');copy.querySelector('body').classList.remove('presenting');copy.querySelector('#toolsMenu').classList.remove('open');copy.querySelector('#menuBtn').setAttribute('aria-expanded','false');")
assert s.count('id="fullscreenBtn"')==1
p.write_text(s,encoding='utf-8')
Path('tmp/presentation-check.js').write_text(re.findall(r'<script(?: [^>]*)?>([\\s\\S]*?)</script>',s)[-1] if False else s.split("<script>\n",1)[1].split('</script>',1)[0],encoding='utf-8')
print('Updated slide-only fullscreen and minimal preview controls.')
