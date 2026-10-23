"""Version chapter11 script/style URLs by content; never alter historical chapter bodies."""
from pathlib import Path
import re,hashlib,json
root=Path(__file__).parent
page=root.parent/'adaptive-input.html'
text=page.read_text()
def version(match):
 name=match[1];path=root/name
 return 'adaptive-input/'+name+'?v='+hashlib.sha256(path.read_bytes()).hexdigest()[:12]
text,count=re.subn(r'adaptive-input/(refinement-[a-z-]+\.(?:js|css))(?:\?v=[a-f0-9]+)?(?=\")',version,text)
page.write_text(text)
print(json.dumps({'type':'summary','versioned_references':count}))
