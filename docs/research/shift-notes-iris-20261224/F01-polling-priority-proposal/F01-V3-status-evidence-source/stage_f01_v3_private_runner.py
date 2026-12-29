#!/usr/bin/env python3
"""Clone exactly the prior runner manifest; no live source edit or execution."""
import pathlib, json, hashlib, shutil, subprocess, os
p=pathlib.Path(__file__).resolve().parent
original=pathlib.Path.home()/'dev/smoothieware/smoothie-bench/native-client'
base=pathlib.Path('/media/arthur/build/iris-bench-plotter-priority-v3-runner-20261229')
new=base/'native-client'
old_m=pathlib.Path('/media/arthur/build/iris-bench-plotter-current-20261229/f01-capture-r3')
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
r=json.loads((p/'F01-V3-private-runner-opt-in-source-receipt.PRIVATE.json').read_text())
assert sha(old_m/'runner-inputs.json')==r['original_manifest_sha']
assert sha(old_m/'runner-extra-inputs.json')==r['extra_manifest_sha']
j=json.loads((old_m/'runner-inputs.json').read_text())
manifest={**j['assets'],**j['scripts'],**json.loads((old_m/'runner-extra-inputs.json').read_text())}
assert len(manifest)==429
for n,h in manifest.items():
 item=original/n
 assert item.is_file() and not item.is_symlink() and sha(item)==h,n
assert sha(original.parent/'firmware.lock')==r['firmware_lock_sha']
for n,h in r['files'].items():assert manifest[n]==h['before'],n
patch=p/'F01-V3-private-runner-opt-in-proposed.patch'
assert sha(patch)==r['patch_sha256']
os.umask(0o077)
base.mkdir(mode=0o700)
(base/'.scratch-reaper').touch()
new.mkdir(mode=0o700)
for n in manifest:
 dst=new/n;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(original/n,dst)
shutil.copy2(original.parent/'firmware.lock',base/'firmware.lock')
subprocess.run(['git','apply','--check',str(patch)],cwd=new,check=True)
subprocess.run(['git','apply',str(patch)],cwd=new,check=True)
final=dict(manifest)
for n,h in r['files'].items():final[n]=h['after']
for n,h in final.items():assert sha(new/n)==h,n
for n,h in manifest.items():assert sha(original/n)==h,n
assert len(list(x for x in new.rglob('*') if x.is_file()))==429
(base/'runner-final-manifest.json').write_text(json.dumps(final,indent=2,sort_keys=True)+'\n')
receipt={'status':'private exact runner source clone staged, no local build or capture','original_manifest':r['original_manifest_sha'],'extra_manifest':r['extra_manifest_sha'],'files':429,'exact_delta':r['files'],'new_manifest_sha':sha(base/'runner-final-manifest.json'),'patch_sha':sha(patch),'firmware_lock_sha':sha(base/'firmware.lock'),'live_original_unchanged':True,'runner':str(new)}
(p/'F01-V3-private-runner-source-stage.PRIVATE.json').write_text(json.dumps(receipt,indent=2)+'\n')
print(json.dumps(receipt,indent=2))
