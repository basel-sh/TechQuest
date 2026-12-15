import concurrent.futures, io, json, re, urllib.request, zipfile
from pathlib import Path
import openpyxl
from pypdf import PdfReader
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'tmp' / 'submission_review'
OUT.mkdir(parents=True, exist_ok=True)
sheet = openpyxl.load_workbook(ROOT / 'TechQuest_Submissions_Scores.xlsx', data_only=False).active
records = []
for row in list(sheet.values)[1:]:
    rec = dict(zip([c.value for c in sheet[1]], row))
    records.append(rec)

def fetch(job):
    rec, kind, url = job
    ident = f"team-{rec['Team Number']}-submission-{rec['#']}-{kind}"
    result = {'team': rec['Team Number'], 'submission': rec['#'], 'name': rec['Team Name'], 'kind': kind, 'url': url}
    try:
        with urllib.request.urlopen(url, timeout=35) as response:
            data = response.read(30_000_001)
        if len(data) > 30_000_000:
            raise ValueError('File exceeds review size limit')
        result['bytes'] = len(data)
        texts = []
        if kind == 'code':
            with zipfile.ZipFile(io.BytesIO(data)) as archive:
                result['files'] = archive.namelist()
                total = 0
                for item in archive.infolist():
                    name = item.filename
                    if any(part in name.replace('\\', '/').split('/') for part in ['.pio', '.git', 'node_modules', 'build', '__MACOSX']):
                        continue
                    if Path(name).suffix.lower() not in {'.ino', '.cpp', '.c', '.h', '.hpp', '.ini', '.md', '.dart', '.yaml', '.json'}:
                        continue
                    if item.file_size > 1_000_000 or total + item.file_size > 5_000_000:
                        continue
                    total += item.file_size
                    text = archive.read(item).decode('utf-8', errors='replace')
                    texts.append('\nFILE: '+name+'\n'+text)
        elif url.lower().endswith('.pdf'):
            texts = ['PAGE '+str(i+1)+'\n'+(p.extract_text() or '') for i,p in enumerate(PdfReader(io.BytesIO(data)).pages)]
        elif url.lower().endswith('.docx'):
            with zipfile.ZipFile(io.BytesIO(data)) as z:
                tree = ET.fromstring(z.read('word/document.xml'))
                texts = ['\n'.join(''.join(p.itertext()) for p in tree.iter('{http://schemas.openxmlformats.org/wordprocessingml/2006/main}p'))]
        path = OUT / (ident+'.txt')
        path.write_text('\n'.join(texts), encoding='utf-8')
        result['text_path'] = str(path)
        result['text_chars'] = sum(map(len,texts))
    except Exception as exc:
        result['error'] = str(exc)
    return result

jobs=[]
for rec in records:
    for kind,column in [('code','Firmware Code (.zip)'),('report','Technical Report')]:
        match=re.search(r'HYPERLINK\("([^"]+)"',str(rec[column]))
        if match: jobs.append((rec,kind,match.group(1)))
with concurrent.futures.ThreadPoolExecutor(max_workers=6) as pool:
    results=list(pool.map(fetch,jobs))
(OUT/'index.json').write_text(json.dumps(results,indent=2,ensure_ascii=False),encoding='utf-8')
for r in results:
    print(json.dumps({k:v for k,v in r.items() if k not in ['files','url','text_path']},ensure_ascii=True))
