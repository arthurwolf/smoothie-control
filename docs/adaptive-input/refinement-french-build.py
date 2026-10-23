"""Rebuild an ASCII-only French spelling aid; never a claimed ISP password pool."""
from pathlib import Path
import json,re,hashlib
root=Path(__file__).parent
source=root/'refinement-french-source.dic'
words=sorted({line.split('/')[0].split()[0] for line in source.read_text().splitlines()[1:] if line.strip() and re.fullmatch('[a-z]{2,24}',line.split('/')[0].split()[0])})
manifest={'source':'Dicollecte / Grammalecte, hunspell-fr-classical, installed Debian package','license':'MPL-2.0','source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'words':len(words),'selection':'Distinct unmodified lowercase ASCII source stems, length2–24; no accent stripping, affix generation or proper names','isp_pool_verified':False,'isp_evidence':'https://assistance.free.fr/articles/1911','evidence_scope':'Free recommends four to five unrelated words for a custom key; no published factory generation pool established'}
(root/'refinement-french.txt').write_text('\n'.join(words)+'\n')
(root/'refinement-french-manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
(root/'refinement-french-data.js').write_text('/* MPL-2.0 French source-stem selection; see refinement-french-license.txt. */\nwindow.RefinementFrench='+json.dumps({'manifest':manifest,'words':' '.join(words)},ensure_ascii=False,separators=(',',':'))+';\n')
print(json.dumps({'type':'summary','words':len(words),'source_sha256':manifest['source_sha256']}))
