#!/usr/bin/env python3
"""Source-only private clone. Run after review and resource admission, never on live source."""
import pathlib, json, hashlib, shutil, subprocess, sys, os
p=pathlib.Path(__file__).resolve().parent
old=pathlib.Path('/media/arthur/build/iris-bench-plotter-priority-v2-20261229')
new=pathlib.Path('/media/arthur/build/iris-bench-plotter-priority-v3-20261229')
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def verify_manifest(root,manifest):
 j=json.loads(manifest.read_text())
 for n,h in j.items():
  item=root/n
  assert item.is_file() and not item.is_symlink() and sha(item)==h, str(item)
 return j
assert not new.exists()
assert sha(old/'panel-sources.json')=='3e6a2ec9209fbaa16eb6dea1072f4ec02c75e32ed410eaaa53c461243e71a60b'
assert sha(old/'desktop-sources.json')=='a679304be82886ae30b41ecdd77845a887d6a95094cbcfdae7738c695de7ef08'
pan=verify_manifest(old/'panel-source',old/'panel-sources.json')
desk=verify_manifest(old,old/'desktop-sources.json')
assert len(pan)==1118 and len(desk)==1530
core=json.loads((p/'F01-V3-realtime-source-receipt.PRIVATE.json').read_text())
native=json.loads((p/'F01-V3-private-package-opt-in-source-receipt.PRIVATE.json').read_text())
corepatch=p/'F01-V3-realtime-status-opt-in-proposed.patch'
nativepatch=p/'F01-V3-private-package-opt-in-proposed.patch'
assert sha(corepatch)==core['patch_sha256'] and sha(nativepatch)==native['patch_sha256']
for root,j in [(old/'panel-source',core),(old,native)]:
 for n,h in j['files'].items():assert sha(root/n)==h['before'], n
os.umask(0o077)
shutil.copytree(old,new,symlinks=True)
os.chmod(new,0o700)
subprocess.run(['git','apply','--check',str(corepatch)],cwd=new/'panel-source',check=True)
subprocess.run(['git','apply',str(corepatch)],cwd=new/'panel-source',check=True)
subprocess.run(['git','apply','--check',str(nativepatch)],cwd=new,check=True)
subprocess.run(['git','apply',str(nativepatch)],cwd=new,check=True)
panel_changed={}
desktop_changed={}
for root,j in [(new/'panel-source',core),(new,native)]:
 for n,h in j['files'].items():
  assert sha(root/n)==h['after'],n
  rel=(root/n).relative_to(new)
  if rel.parts[0]=='panel-source':panel_changed[str(rel.relative_to('panel-source'))]=h['after']
  else:desktop_changed[str(rel)]=h['after']
assert len(panel_changed)==6 and len(desktop_changed)==4
assert set(panel_changed).issubset(pan) and set(desktop_changed).issubset(desk)
newpan=dict(pan);newpan.update(panel_changed)
(new/'panel-sources.json').write_text(json.dumps(newpan,indent=2,sort_keys=True)+'\n')
desktop_changed['panel-sources.json']=sha(new/'panel-sources.json')
newdesk=dict(desk);newdesk.update(desktop_changed)
(new/'desktop-sources.json').write_text(json.dumps(newdesk,indent=2,sort_keys=True)+'\n')
(new/'desktop-sources.sha256').write_text(sha(new/'desktop-sources.json')+'\n')
assert verify_manifest(new/'panel-source',new/'panel-sources.json')==newpan
assert verify_manifest(new,new/'desktop-sources.json')==newdesk
assert verify_manifest(old/'panel-source',old/'panel-sources.json')==pan
assert verify_manifest(old,old/'desktop-sources.json')==desk
assert {str(x.relative_to(new)) for x in new.rglob('*') if x.is_file()}=={str(x.relative_to(old)) for x in old.rglob('*') if x.is_file()}
j={'status':'private isolated V3 source stage complete, no build/capture','old':str(old),'new':str(new),'core_patch':sha(corepatch),'native_patch':sha(nativepatch),'panel_count':len(newpan),'desktop_count':len(newdesk),'panel_changed':panel_changed,'desktop_changed':desktop_changed,'panel_manifest_sha':sha(new/'panel-sources.json'),'desktop_manifest_sha':sha(new/'desktop-sources.json'),'original_unchanged':True,'exact_file_set':True,'mode':oct(new.stat().st_mode&0o777)}
out=p/'F01-V3-private-package-source-stage.PRIVATE.json';out.write_text(json.dumps(j,indent=2)+'\n')
print(json.dumps(j,indent=2))
