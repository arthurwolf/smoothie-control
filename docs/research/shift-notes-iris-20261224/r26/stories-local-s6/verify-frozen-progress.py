import hashlib,json
from pathlib import Path
root=Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/source-r26-stories-main')
manifest_path=root.parent/'r26-stories-main-source-manifest.json'
assert hashlib.sha256(manifest_path.read_bytes()).hexdigest()=='7378d176decb94bda5cb3e0e09d99bcb591ec13431eb3252112833c9531afce0'
manifest=json.loads(manifest_path.read_bytes())
print("Frozen input verification started: "+str(len(manifest)),flush=True)
for index,(path,sha) in enumerate(manifest.items(),1):
 p=root/path
 if not p.is_file() or hashlib.sha256(p.read_bytes()).hexdigest()!=sha:
  raise RuntimeError('Frozen source drift: '+path)
 if index % 25 == 0 or index == len(manifest):
  print('Verified '+str(index)+'/'+str(len(manifest))+' frozen inputs',flush=True)
print('Verified all frozen input hashes: '+str(len(manifest)),flush=True)
