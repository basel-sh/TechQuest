from pathlib import Path
import re

changes={
'Basel → Ali: “The connected view is useful because the embedded controller stays in charge.”':'Local decisions stay on the controller. Connected views make those decisions visible.',
'Ali → Reem: “Reem will show how the physical component choices support that behavior.”':'The firmware defines the behavior. The hardware makes it real.',
'Next: one normal cycle on the real prototype, with the mobile view beside it.':'One integrated sequence: authenticate → open → relock → observe.',
'Core 0 snapshots / 150 ms latch guard*':'Core 0 snapshots / 150 ms configured guard',
'Engineering selection criteria. Identify a particular supplied decoy only when verified.':'Chosen for ESP32 GPIO, Wi-Fi and USB-powered operation.'}
for filename in ['OurPresenetationRAB.html','OurPresenetationRAB_Dark.html']:
 p=Path(filename);s=p.read_text(encoding='utf-8');dark='_Dark' in filename
 for before,after in changes.items():s=s.replace(before,after)
 s=s.replace('aria-hidden="true" style="--accent:', 'aria-hidden="true" style="--presenter-accent:${s.presenter.color};--accent:')
 s=s.replace('</style>', '.slide{--accent:var(--presenter-accent,var(--cyan))!important}\n</style>')
 if dark:
  s=s.replace("color:'#00a9d6'", "color:'#36d4ef'").replace("color:'#f18b63'", "color:'#ffac83'").replace("color:'#70b847'", "color:'#9bd776'")
 p.write_text(s,encoding='utf-8')
 Path('tmp/'+p.stem+'_presenter_check.js').write_text(re.findall(r'<script>([\s\S]*?)</script>',s)[-1],encoding='utf-8')
 print(filename, 'chapter styling and visible copy polished.')
