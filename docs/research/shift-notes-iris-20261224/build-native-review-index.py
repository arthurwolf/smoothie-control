"""Build the Dot native evidence directory from durable case reports."""
from pathlib import Path
from bs4 import BeautifulSoup
import json,html
d=Path(__file__).resolve().parent
items=[]
for p in sorted(d.glob('*/index.html')):
 if 'visual' not in p.parent.name:continue
 s=BeautifulSoup(p.read_text(),'html.parser');h=s.find('h1');title=h.get_text(' ',strip=True)if h else (s.title.get_text(' ',strip=True)if s.title else p.parent.name)
 ref=h.get('id','')if h else ''
 stable=ref.removeprefix('ref-')if ref.startswith('ref-')else p.parent.name.rsplit('-20261229',1)[0]
 if not stable:stable=p.parent.name
 first_p=s.find('p');summary=first_p.get_text(' ',strip=True)if first_p else ''
 items.append((stable,title,str(p.relative_to(d))+('#'+ref if ref else ''),summary))
assert len(items)>=15 and len({x[0]for x in items})==len(items)
k=json.loads((d/'reconciliation-2026-12-29-visual-coverage.json').read_text())
h='''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Smoothie Control · Native evidence index</title><style>body{background:#10151d;color:#e2e8f0;font:16px/1.5 system-ui;max-width:1100px;margin:32px auto;padding:0 20px}a{color:#8dd1ff}section{background:#18212d;padding:16px;margin:16px 0;border-radius:7px}h2{margin:0}code{color:#a5dcff}details{margin-top:8px}input{font:inherit;color:inherit;background:#18212d;border:1px solid #64748b;border-radius:6px;padding:10px;width:100%;box-sizing:border-box}</style><body><h1 id="ref-INDEX">Native usability evidence</h1><p>Current-screen and owner-unapplied candidate reports. Each link contains actual native images and its own evidence limits; this is not a list of integrated fixes.</p>'''
h+=f'<p><strong>Original comparison register:</strong> {k["matched_original_total"]}/{k["original_proposals_total"]} original proposals with relevant matched visual evidence. <a href="reconciliation-2026-12-29-visual-coverage.json">Exact register</a>. The reports also include newer cases not assigned an original ID.</p><label>Find a case, screen or term <input id="find" type="search" placeholder="e.g. NQ2, Prusa, Stop"></label><main>'
for stable,title,href,summary in items:
 h+=f'<section id="ref-{html.escape(stable)}"><h2><a href="{html.escape(href)}">{html.escape(title)}</a></h2><p>{html.escape(summary[:280])}</p><code>{html.escape(stable)}</code></section>'
h+='''</main><script>document.querySelector('#find').addEventListener('input',e=>{const q=e.target.value.toLowerCase();for(const s of document.querySelectorAll('main section')) s.hidden=!s.textContent.toLowerCase().includes(q)})</script></body></html>'''
(d/'index.html').write_text(h)
print(len(items))
