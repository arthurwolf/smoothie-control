from pathlib import Path
import subprocess,concurrent.futures as cf,hashlib,json,time,sys,os
root=Path("panel-source").resolve();out=Path("out").resolve()
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
manifest=json.loads(Path("panel-sources.json").read_text())
def listed(n):
 xs=(root/n).read_text().splitlines()
 assert all(x and x in manifest for x in xs)
 return xs
cs=listed("c.sources");cpps=listed("cpp.sources")
assert len(cs)==205 and len(cpps)==133
c_inc=["lvgl-9.2.2","native/host-linux","lvgl-9.2.2/src"]
cpp_inc=["lvgl-9.2.2","native/host-linux","firmware/tests/host/include","firmware/components/sc_platform/include","contracts/native/include","native/core/include","native/core/src","native/machine/include","native/machine/src","native/wasm/src"]
cf_flags=["-std=gnu11","-O0","-g0","-DNDEBUG","-DLV_CONF_INCLUDE_SIMPLE"]+["-I"+str(root/n) for n in c_inc]
cpp_flags=["-std=gnu++17","-O0","-g0","-DNDEBUG","-DLV_CONF_INCLUDE_SIMPLE","-DCONFIG_SC_DEBUG_USB=1","-pthread"]+["-I"+str(root/n) for n in cpp_inc]
items=[("c",i,n) for i,n in enumerate(cs)]+[("cpp",i,n) for i,n in enumerate(cpps)]
def build(item):
 lang,i,n=item;obj=out/f"{lang}-{i:03}.o";log=out/f"{lang}-{i:03}.log"
 args=(["gcc"]+cf_flags if lang=="c" else ["g++"]+cpp_flags)+["-c",str(root/n),"-o",str(obj)]
 with log.open("wb") as f:r=subprocess.run(args,cwd=root,stdout=f,stderr=subprocess.STDOUT)
 return (lang,i,n,r.returncode,log.name,obj.name)
start=time.time();results=[];pending={}
with cf.ThreadPoolExecutor(max_workers=2) as pool:
 it=iter(items);failed=False
 for _ in range(2):
  item=next(it,None)
  if item:pending[pool.submit(build,item)]=item
 while pending:
  done,_=cf.wait(pending,return_when=cf.FIRST_COMPLETED)
  for fut in done:
   pending.pop(fut);r=fut.result();results.append(r)
   with (out/"build-progress.jsonl").open("a") as log:log.write(json.dumps(r)+"\n")
   if r[3]:failed=True;print("FAILED",r,flush=True)
  if not failed:
   while len(pending)<2:
    item=next(it,None)
    if not item:break
    pending[pool.submit(build,item)]=item
 if failed:sys.exit(1)
assert len(results)==338
def run(args,log):
 with (out/log).open("wb") as f:r=subprocess.run(args,cwd=root,stdout=f,stderr=subprocess.STDOUT)
 if r.returncode:raise SystemExit(r.returncode)
run(["ar","rcs",str(out/"libpainter.a")]+[str(out/f"c-{i:03}.o") for i in range(len(cs))],"archive.log")
run(["g++","-pthread","-o",str(out/"smoothie-bench-panel")]+[str(out/f"cpp-{i:03}.o") for i in range(len(cpps))]+[str(out/"libpainter.a")],"link.log")
f=out/"smoothie-bench-panel";assert f.is_file() and f.stat().st_size>0
for n,h in manifest.items():assert sha(root/n)==h
receipt={"status":"actual exact panel component compile/link PASS, no app run or connection","source_manifest_sha256":sha(Path("panel-sources.json")),"source_files":1118,"c_units":205,"cpp_units":133,"archive":"libpainter.a","artifact_sha256":sha(f),"artifact_bytes":f.stat().st_size,"compile_flags":{"c":cf_flags,"cpp":cpp_flags},"limits":"Cloud CMake unavailable; exact C/CPP source lists and equivalent CMake include/define/link flags reproduced using gcc/g++ GNU C11/C++17 O0/g0, DNDEBUG, threads, static painter. Not the production linux_panel Rust builder or release artifact; no invocation, no network/device/film. No substitutions or owner changes.","elapsed_s":time.time()-start,"build_progress_sha":sha(out/"build-progress.jsonl"),"link_log_sha":sha(out/"link.log")}
(out/"F01-V3-PANEL-CLOUD-COMPONENT-RECEIPT.PRIVATE.json").write_text(json.dumps(receipt,indent=2)+"\n")
print(json.dumps(receipt,indent=2))
