"""One-shot local owner-only GH3 static-review screenshots; no product runtime."""
import hashlib,importlib.util,ipaddress,json,math,os,re,stat,subprocess,sys,time,uuid
from decimal import Decimal
from pathlib import Path
H=Path(__file__).resolve().parent;P=Path
WORK=P('/media/arthur/tmp/iris-gh3-local-r3')
ACTUAL=WORK/'actual';CAPTURE=H/'browser-capture-r2-20261228'
R10=P('/media/arthur/build/iris-printer-spool-r10')
R10_SEAL='80a9820b47f05a10ce863791514f27622c482a7fba2b5ec9e5a684b61e258c81'
PROOF=P('/media/arthur/tmp/iris-atc-r14-static-native-render-receipt-r3-20261228')
PROOF_SEAL='cc83aafe8852ad203e831e65712a03aaf97e08e23abedaf41b55a44a1721db3c'
MEDIA=P('/home/arthur/dev/smoothieware/smoothie-bench/docs/acceptance-journeys-2026-12-23/printer/original-workflow-execution')
MEDIA_SEAL='df5caa64520ad1229317065162473945dae2f0d76d02434d8da592b29b77239b'
WRAPPER=MEDIA/'media-bounded-dot-background-run'
WRAPPER_SHA='c558c7fa330161eb2b45f0401723348bd1bfaa03196ec1e4e02871c1be4ed5bf'
BUN=P('/home/arthur/.bun/bin/bun')
PLAYWRIGHT=P('/home/arthur/.bun/install/cache/playwright-core@1.56.1@@@1')
# Intentionally absent. A separate guarded actual fingerprint and independent review
# must pin both; never self-authorize unknown bytes at execution.
APPROVED_BUN_BODY_SHA=None
APPROVED_PLAYWRIGHT_CLOSURE_SHA=None
NETWORK_ROUTE_HOLD='HOLD: the existing owner-local transient wrapper is in the host network namespace; no positively qualified Chromium SUID-compatible loopback-only process boundary is available.'
RUNTIME_HOLD='HOLD: historical Bun metadata/version and three Playwright entry fingerprints are not full runtime body custody; approved Bun digest and complete local Playwright closure absent.'
QA_SHA='22cc114178a1ca7c73a9791346a58c0495138faca61963fe2f3f43de5e7f56f5'
INPUT_SHA='181331b53656460dd548d82bbce1e483e03639c43e045cfd51c90d656310c9b2'
KEY='dot-activity-71a795da8614819ba1ec701b68fc356a:gh3-r5-private-browser-r3:actual'
LEDGER=P('/media/arthur/tmp/iris-dot-task-supervisor/claims.json')
SCOPE='Actual interactive static review page screenshots only; actual loopback-only process-boundary and positive Chromium sandbox proof required; no native product validation, hardware, machine control, or user browser.'
def require(v,msg):
 if not v:raise ValueError(msg)
def approved_execution_readiness():
 # Every entrypoint remains unreachable pending independently approved process
 # namespace route and full runtime body custody. No CLI/env override.
 require(False,NETWORK_ROUTE_HOLD+' '+RUNTIME_HOLD)
def sha(p):
 require(p.is_file() and not p.is_symlink() and p.resolve(strict=True)==p,'not exact regular path: '+str(p))
 with p.open('rb') as f:
  a=os.fstat(f.fileno());h=hashlib.file_digest(f,'sha256').hexdigest();b=os.fstat(f.fileno())
 c=p.stat();require((a.st_dev,a.st_ino,a.st_size,a.st_mtime_ns)==(b.st_dev,b.st_ino,b.st_size,b.st_mtime_ns)==(c.st_dev,c.st_ino,c.st_size,c.st_mtime_ns),'body changed: '+str(p));return h
def read(p):return json.loads(p.read_bytes())
def save(p,x):
 with p.open('x') as f:json.dump(x,f,indent=2);f.write('\n');f.flush();os.fsync(f.fileno())
def seal(root,name,expected):
 require(sha(root/name)==expected,'source seal drift: '+str(root/name));members=set()
 for ln in (root/name).read_text().splitlines():
  d,n=ln.split('  ',1);require('/' not in n and n not in members and sha(root/n)==d,'exact source member drift');members.add(n)
 return members
def load(name,path):
 sp=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(sp);sp.loader.exec_module(m);return m
def modules(seal_sha):
 seal(H,'QA-LOCAL-R5-SOURCE.sha256',seal_sha)
 seal(R10,'STAGE.sha256',R10_SEAL);seal(PROOF,'STAGE.sha256',PROOF_SEAL);seal(MEDIA,'MEDIA-SOURCE.sha256',MEDIA_SEAL)
 require(sha(H/'qa-screenshot-r2.mjs')==QA_SHA and sha(H/'QA-INPUT.json')==INPUT_SHA and sha(WRAPPER)==WRAPPER_SHA,'exact QA/manager source drift')
 require(stat.S_IMODE(WRAPPER.stat().st_mode)==0o700 and WRAPPER.stat().st_uid==1000 and WRAPPER.stat().st_nlink==1,'approved wrapper custody differs')
 m=load('gh3_local_lane1_manager',H/'qa-local-manager.py')
 sys.path.insert(0,str(PROOF));import fixture_binding as f,outer_atc
 # Separate module instance so exact terminal readback uses lane1, never mutate shared imported ATC source.
 o=load('gh3_local_terminal_helper',PROOF/'outer_atc.py');o.m=type('Lane1Terminal',(object,),dict(lane2=staticmethod(m.lane1),show=staticmethod(m.show)))
 g=load('gh3_local_lane1_guard',H/'qa-local-guard.py')
 require((m.RUNTIME,m.START,m.STOP,m.MARGIN,m.PRECLAIM)==(300_000_000,15_000_000,10_000_000,30_000_000,360_000_000),'exact lane1 manager config')
 return m,f,o,g
def fixture(f):
 # Verify actual old current-boot harmless manager proof; same wrapper policy except
 # tighter tested media bound and lane argument. Actual lane1 properties still required.
 actual=f.verify();old=(R10/'bounded-dot-background-run').read_bytes()
 require(old.replace(b'RuntimeMaxSec=480s',b'RuntimeMaxSec=300s',1)==WRAPPER.read_bytes(),'manager wrapper delta drift')
 require(WRAPPER.read_bytes().replace(b'RuntimeMaxSec=300s',b'RuntimeMaxSec=3s',1).replace(b'TimeoutStopSec=10s',b'TimeoutStopSec=2s',1)==(f.F/'fixture-dot-background-run').read_bytes(),'actual harmless fixture wrapper mismatch')
 fresh=load('gh3_prior_current_inert',R10/'current_inert_binding.py').verify_current_inert()
 require(fresh['receipt_sha256']=='19cc6942134e96b6bc1dafcd2f0f9722182882008aede7e8f5001eef2027b26a' and fresh['boot_id']==mboot(),'same-boot browser isolation proof absent')
 return dict(manager_fixture=actual,current_inert=fresh,new_lane1_unverified_until_actual=True)
def mboot():return P('/proc/sys/kernel/random/boot_id').read_text().strip()
def claim(token):
 require(re.fullmatch('[a-f0-9]{32}',token) is not None,'exact actual claim token required')
 x=json.loads(LEDGER.read_text(),parse_float=Decimal).get(KEY)
 require(type(x) is dict and x.get('key')==KEY and x.get('token')==token and x.get('state')=='claimed','exact claim absent')
 e=x.get('expires_at');require(type(e) in (int,Decimal) and Decimal(e).is_finite() and Decimal(e)>Decimal(str(time.time())),'claim expired');return x
def exclusive(m):
 p=m.lane1().parent
 require(all((p/n).is_dir() and all(not x.read_text().strip() for x in (p/n).rglob('cgroup.procs')) for n in ('background-work-dot.slice','background-work-dot1.slice','background-work-dot2.slice')),'default/lane1/lane2 not exclusive')
def pressure(m):
 x=m.pressure()
 x['memory_psi']=float(re.search(r'avg10=([0-9.]+)',P('/proc/pressure/memory').read_text()).group(1))
 x['mem_avail_bytes']=int(re.search(r'^MemAvailable:\s+(\d+)',P('/proc/meminfo').read_text(),re.M).group(1))*1024
 for path,name in ((WORK.parent,'work_free_bytes'),(H,'capture_free_bytes')):
  s=os.statvfs(path);x[name]=s.f_bavail*s.f_frsize
 require(0<=x['memory_psi']<=10 and x['mem_avail_bytes']>=4*1024**3 and min(x['work_free_bytes'],x['capture_free_bytes'])>=512*1024**2,'memory/free disk pressure refused')
 return x
def identity(p):
 q=p.lstat();require(stat.S_ISREG(q.st_mode) and p.resolve()==p,'runtime file alias/type');return [q.st_dev,q.st_ino,q.st_size,q.st_mtime_ns,q.st_uid,q.st_mode]
def loopback_boundary(host_net):
 # Read the actual current namespace; no creation, reconfiguration, interface
 # activation, socket probing, or privilege change. Fail closed on any unknown.
 require(re.fullmatch(r'net:\[[0-9]+\]',host_net) is not None,'actual outer host network namespace identity absent')
 here=os.readlink('/proc/self/ns/net')
 require(re.fullmatch(r'net:\[[0-9]+\]',here) is not None and here!=host_net,'host network namespace; no browser allowed')
 def ip(args):
  q=subprocess.run(['/usr/bin/ip','-j',*args],capture_output=True,text=True,timeout=5)
  require(q.returncode==0 and not q.stderr.strip(),'actual network inventory unavailable');r=json.loads(q.stdout);require(type(r) is list,'unknown network inventory');return r
 links=ip(['link','show']);addrs=ip(['addr','show']);routes=ip(['route','show','table','all']);routes6=ip(['-6','route','show','table','all'])
 require(len(links)==len(addrs)==1 and links[0]['ifname']==addrs[0]['ifname']=='lo' and links[0]['ifindex']==addrs[0]['ifindex'] and {'UP','LOOPBACK'}<=set(links[0]['flags']),'not exact sole active loopback')
 values=addrs[0]['addr_info']
 require(values and any(x['family']=='inet' and x['local']=='127.0.0.1' and x['prefixlen']==8 for x in values) and all(x['family'] in ('inet','inet6') and ipaddress.ip_address(x['local']).is_loopback and x['scope']=='host' for x in values),'unexpected loopback address')
 for row in routes+routes6:
  require(row['dev']=='lo' and row['dst']!='default' and ipaddress.ip_network(row['dst'],strict=False).is_loopback and 'gateway' not in row and 'via' not in row,'non-loopback or unknown route')
 return dict(state='actual_loopback_only_process_namespace_verified',hostNet=host_net,sessionNet=here,links=links,addresses=addrs,routes=routes,routes6=routes6)
def approved_runtime_body():
 require(isinstance(APPROVED_BUN_BODY_SHA,str) and re.fullmatch('[a-f0-9]{64}',APPROVED_BUN_BODY_SHA) and isinstance(APPROVED_PLAYWRIGHT_CLOSURE_SHA,str) and re.fullmatch('[a-f0-9]{64}',APPROVED_PLAYWRIGHT_CLOSURE_SHA),RUNTIME_HOLD)
 pin=H/'QA-LOCAL-PLAYWRIGHT-APPROVED.json';require(sha(pin)==APPROVED_PLAYWRIGHT_CLOSURE_SHA and sha(BUN)==APPROVED_BUN_BODY_SHA,'approved runtime body pin differs')
 rows=read(pin);require(type(rows) is list and rows,'approved package closure absent')
 expected={}
 for x in rows:
  n=x['path'];p=PLAYWRIGHT/n
  require(type(n) is str and p.is_relative_to(PLAYWRIGHT) and p.resolve()==p and p.relative_to(PLAYWRIGHT).as_posix()==n and n not in expected and type(x['bytes']) is int and x['bytes']>=0 and re.fullmatch('[a-f0-9]{64}',x['sha256']) is not None,'package path/custody invalid')
  require(p.stat().st_size==x['bytes'] and sha(p)==x['sha256'],'approved package body drift')
  expected[n]={'sha256':x['sha256'],'identity':identity(p)}
 actual={f.relative_to(PLAYWRIGHT).as_posix() for f in PLAYWRIGHT.rglob('*') if f.is_file() or f.is_symlink()}
 require(actual==set(expected),'complete Playwright package closure inventory differs')
 return {str(PLAYWRIGHT/n):v for n,v in expected.items()}
def exact_runtime():
 # Existing actual R10 binary/package and Python/DBus fingerprints; heavy body reads only in lane.
 require(P('/snap/chromium/current').resolve()==P('/snap/chromium/3622'),'Chromium snap revision changed')
 q=subprocess.run(['/usr/bin/findmnt','-no','FSTYPE,OPTIONS','/snap/chromium/3622'],capture_output=True,text=True,timeout=5)
 require(q.returncode==0 and q.stdout.split()[0]=='squashfs' and 'ro' in q.stdout.split()[1].split(','),'exact read-only Chromium mount missing')
 found={}
 for file in ('R5-runtime-fingerprint.sha256','R2-python-fingerprint.sha256','R3-dbus-fingerprint.sha256'):
  for ln in (R10/file).read_text().splitlines():
   d,n=ln.split('  ',1);require(n not in found and P(n).is_absolute() and sha(P(n))==d,'runtime fingerprint drift: '+n);found[n]={'sha256':d,'identity':identity(P(n))}
 require(len(found)==13,'runtime closure differs')
 st=BUN.stat();require(BUN.resolve()==BUN and st.st_uid==1000 and stat.S_IMODE(st.st_mode)==0o755 and (st.st_dev,st.st_ino,st.st_size,st.st_mtime_ns//10**9)==(66308,145513369,80761952,1787464947),'same installed Bun path metadata absent')
 require(subprocess.run([str(BUN),'--version'],capture_output=True,text=True,timeout=5).stdout.strip()=='1.4.0','Bun version drift')
 full=approved_runtime_body();require(all(n not in found or found[n]==v for n,v in full.items()),'historical/approved dependency pin disagreement');found.update(full);found[str(BUN)]={'identity':identity(BUN),'version':'1.4.0','sha256':APPROVED_BUN_BODY_SHA};return found
def runtime_stable(found):
 require(P('/snap/chromium/current').resolve()==P('/snap/chromium/3622') and all(identity(P(n))==v['identity'] for n,v in found.items()),'runtime path/identity drift')
def inlane(m,g,s):
 group=m.group_path();mgr=m.manager_properties(group);r=m.reaper();m.validate_inlane(s,mgr,r)
 require(g.owned_lane()['cgroup']==group,'independent lane1 proof differs')
 prior=m.show(mgr['unit'],('ActiveState','SubState','MainPID'))
 require(prior['ActiveState']=='active' and prior['SubState']=='running' and prior['MainPID'].isdigit(),'actual owner absent')
 return dict(manager=mgr,reaper=r,main_identity={'pid':os.getpid(),'start_tick':int(P('/proc/self/stat').read_text().rsplit(')',1)[1].split()[19])},nonce=s['nonce'],boot_id=s['boot_id'],stage_sha256=s['stage_sha256'],state='actual_inlane_manager_bounded_before_fingerprints')
def late(m,s,receipt,seconds):
 r=m.reaper();mgr=m.manager_properties(m.group_path())
 m.validate_inlane(s,mgr,r)
 require(mgr['active_enter_us']==receipt['manager']['active_enter_us'] and mgr['unit']==receipt['manager']['unit'] and mgr['active_enter_us']+m.RUNTIME-m.now()>=seconds*10**6,'insufficient current hard manager time before private session')
 return dict(manager=mgr,reaper=r,pressure=pressure(m))
def session(seal_sha,token):
 approved_execution_readiness()
 m,f,o,g=modules(seal_sha);claim(token);g.owned_lane()
 boundary=read(WORK/'NETWORK-BOUNDARY.json');fresh=loopback_boundary(boundary['hostNet']);require(fresh==boundary,'private namespace changed before actual browser')
 base=[sys.executable,'-I','-S','-B',str(H/'qa-local-bus.py')]
 before=subprocess.run([*base,'before'],capture_output=True,text=True,timeout=10)
 require(before.returncode==0,'private bus before refused '+before.stdout[-500:]);save(ACTUAL/'private-bus-before.json',json.loads(before.stdout))
 env=dict(os.environ,IRIS_GH3_PRIVATE_SESSION='1')
 try:
  q=subprocess.run([str(BUN),str(H/'qa-local-caller.mjs')],cwd=H,env=env,stdin=subprocess.DEVNULL)
 finally:
  after=subprocess.run([*base,'after'],capture_output=True,text=True,timeout=10)
  require(after.returncode==0,'private bus after refused '+after.stdout[-500:]);save(ACTUAL/'private-bus-after.json',json.loads(after.stdout))
 require(q.returncode==0,'actual browser caller refused')
def worker(seal_sha,token):
 approved_execution_readiness()
 m,f,o,g=modules(seal_sha);claim(token);s=read(WORK/'START.json')
 require(s['key']==KEY and s['stage_sha256']==seal_sha and s['boot_id']==mboot(),'outer exact identity missing')
 admission=inlane(m,g,s);save(WORK/'MANAGER-START.json',admission)
 boundary=loopback_boundary(s['host_network_namespace']);save(WORK/'NETWORK-BOUNDARY.json',boundary)
 first=pressure(m);time.sleep(30);require(g.owned_lane()['cgroup']==admission['manager']['cgroup'],'lane1 changed')
 second=pressure(m);claim(token);runtime=exact_runtime();save(WORK/'RUNTIME.json',runtime)
 runtime_stable(runtime);lateproof=late(m,s,admission,190);save(WORK/'LATE-ADMISSION.json',dict(lateproof,first=first,second=second))
 require(not os.path.lexists(ACTUAL) and not os.path.lexists(CAPTURE),'one-shot output exists')
 ACTUAL.mkdir(mode=0o700);CAPTURE.mkdir(mode=0o700)
 for n in ('home','tmp','config','cache','data','runtime'):(ACTUAL/n).mkdir(mode=0o700)
 env=dict(PATH='/usr/bin:/bin:/home/arthur/.bun/bin',LANG='C.UTF-8',HOME=str(ACTUAL/'home'),TMPDIR=str(ACTUAL/'tmp'),XDG_CONFIG_HOME=str(ACTUAL/'config'),XDG_CACHE_HOME=str(ACTUAL/'cache'),XDG_DATA_HOME=str(ACTUAL/'data'),XDG_RUNTIME_DIR=str(ACTUAL/'runtime'),IRIS_GH3_LOCAL_APPROVED='1')
 require(len(os.fsencode(ACTUAL/'browser-bus.sock'))<108,'private bus socket path too long')
 require(loopback_boundary(boundary['hostNet'])==boundary,'private namespace changed before session')
 q=subprocess.run(['/usr/bin/timeout','--kill-after=5s','180s','/usr/bin/dbus-run-session','--dbus-daemon=/usr/bin/dbus-daemon','--config-file='+str(H/'qa-private-bus.conf'),'--',sys.executable,'-I','-S','-B',str(H/'qa-local-runner.py'),'session',seal_sha,token],cwd=H,env=env,stdin=subprocess.DEVNULL)
 require(q.returncode==0 and not os.path.lexists(ACTUAL/'browser-bus.sock'),'private session failed/owned socket remains')
 claim(token);require(loopback_boundary(boundary['hostNet'])==boundary,'private namespace changed after session');runtime_stable(runtime);require(g.owned_lane()['cgroup']==admission['manager']['cgroup'],'final lane1 identity drift')
 r=verify_result();save(WORK/'INNER-RECEIPT.json',dict(state='actual_static_screenshots_pending_outer_terminal',scope=SCOPE,result_sha=sha(ACTUAL/'RESULT.json'),screenshots=r))
def verify_result():
 r=read(ACTUAL/'RESULT.json');require(r['captureRoot']==str(CAPTURE),'actual output path drift')
 o=re.fullmatch(r'http://127\.0\.0\.1:([0-9]+)',r['origin']);require(o is not None and 1<=int(o[1])<=65535,'private server origin absent')
 q=subprocess.run(['/usr/bin/ss','-H','-ltn','sport = :'+o[1]],capture_output=True,text=True,timeout=5);require(q.returncode==0 and not q.stdout.strip(),'owned static listener not proved absent')
 require(r['privateContext'] is r['browserClosed'] is r['serverClosed'] is True and r['refused']==r['errors']==r['unexpected']==r['serverRefused']==[] and len(r['observations'])==2,'actual browser/scope proof absent')
 expected={'desktop-1440x900-viewport.png','desktop-1440x900-full.png','mobile-390x844-viewport.png','mobile-390x844-full.png'}
 rows={}
 for ob in r['observations']:
  require(ob['dialog_checks']==12 and len(ob['rows'])==6 and len(ob['screenshots'])==2,'incomplete actual view/dialog checks')
  for x in ob['screenshots']:
   n=x['filename'];p=CAPTURE/n;require(n in expected and n not in rows and sha(p)==x['sha256'] and p.stat().st_size==x['bytes'] and p.stat().st_uid==1000 and stat.S_IMODE(p.stat().st_mode)==0o600 and p.stat().st_nlink==1,'actual screenshot custody/identity drift');rows[n]=x
 require(set(rows)==expected=={p.name for p in CAPTURE.iterdir()},'exact capture inventory differs')
 return rows
def terminal(s,t,m,o,f,token):
 svc=o.terminal_manager(s,t,WORK,t['exit_code']==0);save(WORK/'MANAGER-TERMINAL.json',svc)
 if t['exit_code']:return t['exit_code']
 require(not os.path.lexists(ACTUAL/'browser-bus.sock') and all(not p.read_text().strip() for p in m.lane1().rglob('cgroup.procs')),'owned socket or lane1 remains')
 identities=set();net=read(WORK/'NETWORK-BOUNDARY.json')
 require(net['state']=='actual_loopback_only_process_namespace_verified' and net['hostNet']==s['host_network_namespace'] and net['sessionNet']!=net['hostNet'],'verified loopback process namespace receipt absent')
 for n in ('before','pre-capture','post-capture'):
  x=read(ACTUAL/('custody-'+n+'.json'));require(x['passed'] is True and x['original_guard']['exit']==0,'browser custody receipt absent')
  for i in x['observations']:
   require(i['status']=='exact_id_cgroup_cpu0_verified' and type(i['cdp_pid']) is int and type(i['start_tick']) is int,'owned identity proof absent')
   require(re.fullmatch(r'net:\[[0-9]+\]',i['observed_network_namespace']) is not None and i['observed_network_namespace']!=net['hostNet'] and (i['type'] not in ('browser','network.mojom.NetworkService') or i['observed_network_namespace']==net['sessionNet']),'actual browser namespace evidence drift')
   identities.add((i['cdp_pid'],i['start_tick']))
 for n in ('before','after'):
  v=read(ACTUAL/('private-bus-'+n+'.json'));identities.add((v['daemon_pid'],v['daemon_start_tick']))
 require(identities and all(f.tick(p)!=tick for p,tick in identities),'one or more actual owned identities still live')
 proof=m.check_terminal(s,t,read(WORK/'MANAGER-START.json'),svc);r=verify_result();claim(token)
 save(WORK/'OUTER-RECEIPT.json',dict(state='actual_static_review_screenshots_and_outer_terminal_verified_pending_visual_QC',scope=SCOPE,inner_sha=sha(WORK/'INNER-RECEIPT.json'),screenshots=r,manager_bound=proof,manager_start_sha=sha(WORK/'MANAGER-START.json'),owned_identities_terminal=len(identities),private_socket_absent=True,network_boundary_sha=sha(WORK/'NETWORK-BOUNDARY.json')))
 print(json.dumps(dict(state='actual_static_review_screenshots_verified',receipt_sha=sha(WORK/'OUTER-RECEIPT.json'),capture=str(CAPTURE))),flush=True);return 0
def outer(seal_sha,token):
 # This precise wrapper has no private network boundary. Do not create a task
 # directory, claim a route, or launch a browser until a distinct qualified
 # process-boundary route and reviewed runtime body pins exist.
 approved_execution_readiness()
 m,f,o,g=modules(seal_sha);x=claim(token);require(Decimal(550)<Decimal(x['expires_at'])-Decimal(str(time.time()))<=1800,'full fresh reviewed claim required')
 fixtureproof=fixture(f);exclusive(m)
 require(not os.path.lexists(WORK) and not os.path.lexists(CAPTURE),'actual output already present')
 pre=m.preclaim();prior_pressure=pressure(m);claim(token)
 WORK.mkdir(mode=0o700);(WORK/'.scratch-reaper').touch(mode=0o600)
 nonce=uuid.uuid4().hex
 argv=[str(WRAPPER),'--task-lane','1','env','IRIS_GH3_LOCAL_APPROVED=1','/usr/bin/timeout','--kill-after=10s','290s',sys.executable,'-I','-S','-B',str(H/'qa-local-runner.py'),'worker',seal_sha,token]
 s=dict(nonce=nonce,boot_id=mboot(),host_network_namespace=os.readlink('/proc/self/ns/net'),stage_sha256=seal_sha,start_ns=time.time_ns(),start_monotonic_us=m.now(),manager_preclaim=pre,key=KEY,facility=fixtureproof,pressure=prior_pressure,argv=argv)
 save(WORK/'START.json',s)
 with (WORK/'STDOUT.txt').open('xb') as out,(WORK/'STDERR.txt').open('xb') as err:
  child=subprocess.Popen(argv,cwd=WORK,stdin=subprocess.DEVNULL,stdout=out,stderr=err);save(WORK/'LAUNCHER.json',dict(pid=child.pid,nonce=nonce))
  try:child.wait(timeout=350)
  except subprocess.TimeoutExpired:
   save(WORK/'OUTER-WAIT-UNCERTAIN.json',dict(state='client wait uncertain no signal no retry',pid=child.pid));return 75
 t=dict(nonce=nonce,launcher_pid=child.pid,boot_id=mboot(),end_ns=time.time_ns(),end_monotonic_us=m.now(),exit_code=child.returncode)
 save(WORK/'TERMINAL.json',t);time.sleep(1)
 try:require(t['boot_id']==s['boot_id'],'boot drift');return terminal(s,t,m,o,f,token)
 except Exception as e:save(WORK/'TERMINAL-REFUSED.json',dict(state='no positive terminal, no retry',error=str(e),outer_exit=t['exit_code']));raise
if __name__=='__main__':
 try:
  require(sys.flags.isolated and sys.flags.no_site and sys.flags.dont_write_bytecode and not sys.flags.optimize and os.getuid()==1000 and os.environ.get('IRIS_GH3_LOCAL_APPROVED')=='1' and len(sys.argv)==4 and sys.argv[1] in ('run','worker','session'),'explicit reviewed allocation required')
  approved_execution_readiness()
  os.umask(0o077)
  action,seal_sha,token=sys.argv[1:];sys.exit(outer(seal_sha,token) if action=='run' else ((worker if action=='worker' else session)(seal_sha,token) or 0))
 except Exception as e:print(str(e),file=sys.stderr);sys.exit(75)
