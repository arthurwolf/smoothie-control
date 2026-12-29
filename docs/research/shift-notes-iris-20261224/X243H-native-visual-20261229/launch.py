import os,re,subprocess,time,pathlib,hashlib,json,sys
ROOT=pathlib.Path(__file__).resolve().parent
LIMIT=145
MARGIN=105

def run(*args):return subprocess.check_output(args,text=True,timeout=5).strip()
def state(unit,prop):return run('/usr/bin/systemctl','--user','show',unit,'--property='+prop,'--value')
def guard():
 p={name:{k:dict(t.split('=') for t in args) for k,*args in (line.split() for line in pathlib.Path('/proc/pressure/'+name).read_text().splitlines())} for name in ('cpu','io','memory')}
 if any(float(p[x]['some']['avg10'])>=10 for x in ('cpu','io')) or float(p['io']['full']['avg60'])>10 or float(p['io']['full']['avg10'])>5:raise RuntimeError('Local pressure guard refused')
 load=float(pathlib.Path('/proc/loadavg').read_text().split()[0]);
 if load>=18:raise RuntimeError('Load guard refused')
 if state('scratch-reaper.service','ActiveState')!='inactive' or state('scratch-reaper.timer','ActiveState')!='active':raise RuntimeError('maintenance gate refused')
 path=run('/usr/bin/busctl','--user','call','org.freedesktop.systemd1','/org/freedesktop/systemd1','org.freedesktop.systemd1.Manager','GetUnit','s','scratch-reaper.timer')
 path=re.fullmatch(r'o "([^"]+)"',path).group(1)
 n=run('/usr/bin/busctl','--user','get-property','org.freedesktop.systemd1',path,'org.freedesktop.systemd1.Timer','NextElapseUSecMonotonic')
 n=int(re.fullmatch(r't (\d+)',n).group(1))/1e6
 remaining=n-time.monotonic()
 if remaining<LIMIT+MARGIN:raise RuntimeError('Insufficient natural maintenance runway')
 # The default slice shares the exact same CPU0. Respect explicit owner release.
 if state('background-work-dot.slice','TasksCurrent')!='0':raise RuntimeError('Default CPU0 lane occupied')
 if os.sched_getaffinity(0)!={0}:raise RuntimeError('Assigned kernel CPU affinity missing')
 group=pathlib.Path('/proc/self/cgroup').read_text().strip().split(':',2)[2]
 if '/background-work.slice/background-work-dot1.slice/' not in group or not group.endswith('.service'):raise RuntimeError('Assigned lane1 missing')
 owned=group.rsplit('/',1)[1]
 lane=pathlib.Path('/sys/fs/cgroup')/group.rsplit('/',1)[0].lstrip('/')
 for child in lane.iterdir():
  if child.is_dir() and child.name!=owned and any(x.strip() for x in (child/'cgroup.procs').read_text().splitlines()):raise RuntimeError('Another assigned lane service active')
 if n-time.monotonic()<LIMIT+MARGIN:raise RuntimeError('Maintenance runway changed during preflight')
 return {'psi':{k:{j:float(v[j]['avg10']) for j in v} for k,v in p.items()},'load':load,'next_reaper_monotonic':n,'remaining':remaining,'group':group,'started':time.time()}

def main():
 if os.environ.get('X243H_ALLOCATED')!='1':raise RuntimeError('Parent allocation required')
 if hashlib.sha256((ROOT/'capture.py').read_bytes()).hexdigest()!='1c3d6ac73b85d31e9d225006b28b47541f716d6a051456278c2e6131f8be4a52':raise RuntimeError('Exact capture source changed')
 receipt=guard(); out=ROOT/'actual';out.mkdir(mode=0o700,exist_ok=False);(out/'launch.json').write_text(json.dumps(receipt,indent=2))
 start=time.time()
 result=subprocess.run(['/usr/bin/timeout','--kill-after=8s',f'{LIMIT}s',sys.executable,'-B',str(ROOT/'capture.py'),str(out)],cwd=ROOT,check=False)
 end=time.time(); (out/'terminal.json').write_text(json.dumps({'actual_start_epoch':start,'actual_end_epoch':end,'exit':result.returncode},indent=2))
 raise SystemExit(result.returncode)
if __name__=='__main__':main()
