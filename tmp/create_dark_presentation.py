from pathlib import Path
import hashlib,re
source=Path('OurPresenetationRAB.html')
original=source.read_bytes()
s=original.decode('utf-8')
s=s.replace('<title>Sentinel Vault — RAB / Team 16</title>','<title>Sentinel Vault — Dark / RAB Team 16</title>')
s=s.replace('<meta name="theme-color" content="#00a9d6">','<meta name="theme-color" content="#101e30">')
# Recolor pale SVG surfaces and their matching UI surfaces at the source.
# Keep white icon strokes and bright packet cores; this is not image inversion.
palette={
'#eaf1f4':'#070e19','#e8f8fc':'#153348','#edfafd':'#122b40',
'#dbf0f6':'#24475c','#bce6f2':'#2d536a','#bbebf5':'#193e53',
'#c0e7f1':'#2f6077','#dff5ee':'#1b3f35','#c6e7f2':'#306278',
'#e7f7fc':'#18394d','#e6f8fc':'#143448','#e8f7ef':'#1b4035',
'#fffae5':'#3b3421','#edf8e8':'#203d2c','#fff0f2':'#3d2534',
'#f6fbfd':'#14283b','#fff9f2':'#33291f','#f3fbfd':'#142c40',
'#fff4f5':'#372432','#fffcf0':'#352f20','#eaf8fc':'#163448',
'#fff4ed':'#352a26','#effafd':'#142f43','#d0eaf2':'#295168',
'#e4f6fc':'#17384e','#dff3f8':'#16364b','#edf8e8':'#233f2b',
'#437b24':'#b1e58b','#217b54':'#a5e3c2','#429969':'#7fe0b3',
'#50882f':'#a9df82','#bc3448':'#ff9bac','#957407':'#f4d16f',
'#0087aa':'#55d9ef','#caa025':'#e7c45f','#c7653e':'#ffad83',
'#b86636':'#ffb88c','#a45b2e':'#ffb88c','#c63f51':'#ff97a7',
'#dce8ed':'#2b4256','#dfebef':'#294154','#dce8ed':'#294154',
'#e2edf1':'#294154','#e1edf1':'#294154','#d9edf4':'#294154',
'#dae9ef':'#294154','#dbe9ee':'#294154','#dfebef':'#294154',
'#dff3f9':'#1c3449','#cde2eb':'#2a4359','#c9e5ee':'#31526a',
'#d7e7ed':'#37536a','#71838d':'#94abc1','#7a909a':'#94abc1',
'#afc6d0':'#4a697e','#b9dfe9':'#3b7189','#acdbe8':'#427d95',
'#b4e0eb':'#427d95','#f1bec7':'#92546b','#8cc8da':'#58afcc',
'#a5dbe9':'#427d95','#f5a7b1':'#a95a72','#087fa4':'#66d8ee',
'#087d9d':'#66d8ee','#0888ad':'#66d8ee','#d2683f':'#ffad83',
}
for a,b in palette.items():s=s.replace(a,b)
# SVG white rectangles are canvas/device surfaces, not white icon glyphs.
s=re.sub(r'(<rect\b[^>]*?\bfill=")white(")',r'\g<1>#14293d\2',s)
s=re.sub(r'(<rect\b[^>]*?\bfill=")#fff(")',r'\g<1>#14293d\2',s)
css='''
/* Dark edition: dedicated contrast, illustration, control, and print colors. */
:root{color-scheme:dark;--cyan:#36d4ef;--navy:#d8efff;--ink:#edf5ff;--muted:#abc0d3;--light:#17364b;--orange:#ffac83;--yellow:#ffda68;--green:#9bd776;--red:#ff8291;--blue:#78b8ff;--paper:#101e30}
body,body.presenting{background:#070e19;color:var(--ink)}
.stage,.slide{background:var(--paper)}.stage{box-shadow:0 20px 80px #0007}
.slide{--accent:#36d4ef!important}.slide:nth-child(n+5):nth-child(-n+8){--accent:#ffac83!important}.slide:nth-child(n+9){--accent:#9bd776!important}
.slide::after{border-color:#234057}
.brand,.preview-actions>.tool{background:#12243aeb;color:#d7eafa;box-shadow:0 3px 15px #0002}
.preview-actions>.primary,.tool.primary{background:#23b8d5;color:#05151f}
.tools,.notes{background:#12243a;border-color:#31495f;box-shadow:0 15px 50px #0007}
.tool{color:#bdd0e1}.tool:hover,.tool.on{background:#1b3d53;color:#71e1f2}
.tools .timer{border-color:#31495f;color:#d8efff}.timer.warn{color:#ffbf85}.timer.over{color:#ff98a5}
.foot{color:#94abc1}.foot .mark{color:#4cd8ef}
.ribbon{background:#142d42;color:#deefff;border-color:#36d4ef}
.ribbon.red{background:#362534}.ribbon.gold{background:#352f20}
.power{background:#142d42;border-color:#36d4ef}.power.warm{background:#30271f;border-color:#ffac83}
.power .voltage{color:#4edcf2}.power.warm .voltage{color:#ffb18d}
.ground{color:#b3c9db}.track .segment{background:#163448;color:#e6f3ff}.guard .segment{background:#352a26}
.guard .lane-title{color:#ffb38f}
.phone{background:#10253a;border-color:#355f77;box-shadow:17px 23px 0 #17384a}
.phone::before{background:#355f77}.phone .appstatus{background:#1b4035;color:#a5e3c2}
.phone .appchart{background:#142f43}.phone .real-screen{background:#10253a}
.phone .apphead{color:#e5f3ff}.phone .approw b{color:#e5f3ff}
.phone-halo{border-color:#315c73}.bonus{background:#233d2a;color:#b2e48c}
.demo-stage{border-color:#31526a;background:#101f31}.demo-step::before{background:#18394f;color:#64def1}
.evidence-strip b{color:#ffc096}.notes .source{color:#9bb3ca}
.overlay{background:#071320f7}.overlay p{color:#b2c9dc}.overview-card{background:#142a40;color:#e5f1ff;border:1px solid #2b4960}.overview-card span{color:#6adaef}
.overlay-close{border-color:#50728c}.help-grid p{background:#ffffff08}
.notes button,.nav button{background:#1b3d53;color:#d4edff}
.toast{background:#203e56;color:#e9f5ff;border:1px solid #41627a}
.svg .white{fill:#f3f9ff}
#slide-5[data-build="1"] [data-step="1"] rect,#slide-5[data-build="2"] [data-step="2"] rect,#slide-5[data-build="3"] [data-step="3"]>rect:first-of-type{stroke:#55dcef}
@keyframes stateFocus{50%{stroke:#a6de85;stroke-width:4}}
@keyframes alarmFocus{40%{fill:#552d40;stroke:#ff8291;stroke-width:4}}
@keyframes alarmBreathe{0%,100%{fill:#3d2534;stroke-width:2}50%{fill:#502c3c;stroke:#ff8291;stroke-width:3}}
@keyframes guardFocus{40%{background:#51382b;box-shadow:0 0 0 4px #ffad8333}}
@keyframes featureEmphasis{from{border-bottom-color:#36d4ef;background:#17364b}to{background:transparent}}
@keyframes demoPhone{50%{stroke:#a5df85;stroke-width:4;fill:#203d30}}
@media print{html,body,.stage,.slide{background:#101e30!important;color:#edf5ff!important;print-color-adjust:exact;-webkit-print-color-adjust:exact}}
'''
s=s.replace('</style>',css+'</style>')
# The custom authentication drawings sit on bright colored discs.
# Use dark glyphs there to retain clear contrast, preserving all motion.
extra='''
document.querySelectorAll('#slide-2 .icon-disc svg [stroke="white"],#slide-2 .icon-disc svg [fill="white"],#slide-2 .icon-disc svg [color="white"]').forEach(el=>{if(el.getAttribute('stroke')==='white')el.setAttribute('stroke','#122438');if(el.getAttribute('fill')==='white')el.setAttribute('fill','#122438');if(el.getAttribute('color')==='white')el.setAttribute('color','#122438');});
document.querySelectorAll('#slide-3 circle[fill="#f4c83d"]').forEach(el=>{el.parentElement.querySelectorAll('g[color="#fff"]').forEach(g=>g.setAttribute('color','#16283b'));});
'''
s=s.replace('enrichMotion();','enrichMotion();\n'+extra)
s=s.replace("a.download='Sentinel_Vault_With_App.html'","a.download='Sentinel_Vault_Dark_With_App.html'")
target=Path('OurPresenetationRAB_Dark.html')
target.write_text(s,encoding='utf-8')
Path('tmp/presentation-dark-check.js').write_text(re.findall(r'<script>([\s\S]*?)</script>',s)[-1],encoding='utf-8')
assert source.read_bytes()==original
assert s.count("{title:")==12
print(f'Created {target.name} ({target.stat().st_size:,} bytes). Light version unchanged: {hashlib.sha256(original).hexdigest()[:16]}')
