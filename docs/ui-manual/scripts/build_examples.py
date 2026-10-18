"""Package authored examples with exact immutable records and reproducible ZIPs."""
from pathlib import Path
import hashlib
import json
import zipfile
ROOT = Path(__file__).resolve().parents[1]
def restricted_yaml(value, indent=0):
 """Emit only portable block collections and JSON-quoted scalar values."""
 pad=' '*indent
 lines=[]
 if isinstance(value,dict):
  for key,item in value.items():
   if isinstance(item,(dict,list)) and item:
    lines.append(pad+key+':')
    lines.extend(restricted_yaml(item,indent+2))
   else:
    lines.append(pad+key+': '+json.dumps(item,ensure_ascii=False))
 else:
  for item in value:
   if isinstance(item,(dict,list)) and item:
    lines.append(pad+'-')
    lines.extend(restricted_yaml(item,indent+2))
   else:
    lines.append(pad+'- '+json.dumps(item,ensure_ascii=False))
 return lines
for folder in sorted((ROOT/'examples').iterdir()):
 if not folder.is_dir():
  continue
 files=[]
 for path in sorted(folder.rglob('*')):
  if not path.is_file() or path.name=='package.yaml':
   continue
  data=path.read_bytes();name=path.relative_to(folder).as_posix()
  media={'yaml':'application/yaml','png':'image/png','txt':'text/plain'}.get(path.suffix[1:],'application/octet-stream')
  files.append({'path':name,'byte_length':len(data),'sha256':hashlib.sha256(data).hexdigest(),'media_type':media})
 manifest={'schema_version':'0.1','package_id':f'manual.{folder.name}','package_version':'1.0.0','entry_screen':'home.yaml','files':files}
 (folder/'package.yaml').write_text('\n'.join(restricted_yaml(manifest))+'\n')
 target=ROOT/'assets/downloads';target.mkdir(exist_ok=True)
 with zipfile.ZipFile(target/f'{folder.name}.zip','w',zipfile.ZIP_DEFLATED) as archive:
  for path in sorted(folder.rglob('*')):
   if path.is_file():
    info=zipfile.ZipInfo(f'{folder.name}/{path.relative_to(folder).as_posix()}',(2026,10,14,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
    archive.writestr(info,path.read_bytes())
 print(json.dumps({'type':'artifact','package':folder.name,'files':len(files),'zip':str(target/f'{folder.name}.zip')}))
