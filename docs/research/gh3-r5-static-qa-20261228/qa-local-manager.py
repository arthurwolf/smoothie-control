"""Strict prospective reaper runway, exact manager policy and later terminal evidence."""
import hashlib,json,math,os,re,stat,subprocess,sys,time
from pathlib import Path
HERE=Path(__file__).resolve().parent
BOOT=Path('/proc/sys/kernel/random/boot_id')
ORIGINAL=Path('/home/arthur/.local/bin/dot-background-run')
ORIGINAL_SHA='e942e36d22956974c6fb1a7da9b736d40c577c7d3ff110e6c18fced7842a12a8'
RUNTIME=300_000_000;START=15_000_000;STOP=10_000_000;MARGIN=30_000_000
PRECLAIM=360_000_000
def require(ok,msg):
    if not ok:raise ValueError(msg)
def now():return time.monotonic_ns()//1000
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def group_path():
    return next(l[3:] for l in Path('/proc/self/cgroup').read_text().splitlines() if l.startswith('0::'))
def lane1():
    return Path(f'/sys/fs/cgroup/user.slice/user-{os.getuid()}.slice/user@{os.getuid()}.service/background.slice/background-work.slice/background-work-dot1.slice')
def exact_unit(group):
    m=re.fullmatch(rf'{re.escape(str(lane1()).removeprefix("/sys/fs/cgroup"))}/(run-p[0-9]+-i[0-9]+\.service)',group)
    require(m is not None,'not exact lane1 service')
    return m[1]
def command(argv):
    q=subprocess.run(argv,capture_output=True,text=True,timeout=5)
    require(q.returncode==0,'manager query failed')
    return q.stdout
def show(unit,props):
    x=command(['/usr/bin/systemctl','--user','show',unit,*[a for p in props for a in ('-p',p)]])
    d=dict(l.split('=',1) for l in x.splitlines() if '=' in l)
    require(set(d)==set(props),'manager property inventory differs')
    return d
def unit_path(unit):
    return '/org/freedesktop/systemd1/unit/'+''.join(c if c.isascii() and c.isalnum() else '_'+format(ord(c),'02x') for c in unit)
def uint(unit,intf,prop):
    x=command(['/usr/bin/busctl','--user','get-property','org.freedesktop.systemd1',unit_path(unit),'org.freedesktop.systemd1.'+intf,prop])
    m=re.fullmatch(r't ([0-9]+)\s*',x)
    require(m is not None,'unsigned monotonic/property representation unknown')
    result=int(m[1]);require(0<=result<2**63,'invalid monotonic/property integer')
    return result
def reaper():
    p=show('scratch-reaper.service',('MainPID','ActiveState','SubState'))
    timer=show('scratch-reaper.timer',('ActiveState','SubState','Unit'))
    require(p=={'MainPID':'0','ActiveState':'inactive','SubState':'dead'} and timer=={'ActiveState':'active','SubState':'waiting','Unit':'scratch-reaper.service'},'reaper not safely inactive/waiting')
    t=uint('scratch-reaper.timer','Timer','NextElapseUSecMonotonic')
    n=now()
    require(n<t<n+24*3600*10**6,'reaper next activation invalid or overdue')
    return {'observed_us':n,'next_reaper_us':t,'runway_us':t-n,'boot_id':BOOT.read_text().strip()}
def validate_preclaim(x):
    require(type(x['observed_us']) is int and type(x['next_reaper_us']) is int and x['runway_us']==x['next_reaper_us']-x['observed_us']>=PRECLAIM,'less than 360s natural reaper runway')
def pressure():
    def psi(k):return float(re.search(r'avg10=([0-9.]+)',Path('/proc/pressure',k).read_text()).group(1))
    s={'load':float(Path('/proc/loadavg').read_text().split()[0]),'cpu_psi':psi('cpu'),'io_psi':psi('io')}
    require(all(math.isfinite(x) and x>=0 for x in s.values()) and s['load']<=18 and s['cpu_psi']<=10 and s['io_psi']<=10,'fresh original pressure threshold refused')
    return s
def preclaim():
    require(sha(ORIGINAL)==ORIGINAL_SHA,'installed original wrapper source drift')
    require(lane1().is_dir() and all(not x.read_text().strip() for x in lane1().rglob('cgroup.procs')),'lane1 already occupied')
    p=pressure();x=reaper();validate_preclaim(x)
    return dict(x,pressure=p,original_wrapper_sha256=ORIGINAL_SHA)
def manager_properties(group,*,runtime=RUNTIME,stop=STOP):
    unit=exact_unit(group)
    props=show(unit,('Type','ActiveState','SubState','ControlGroup','KillMode','KillSignal','FinalKillSignal','SendSIGKILL','TimeoutStopFailureMode','Restart','NotifyAccess'))
    expected={'Type':'exec','ActiveState':'active','SubState':'running','ControlGroup':group,'KillMode':'control-group','KillSignal':'15','FinalKillSignal':'9','SendSIGKILL':'yes','TimeoutStopFailureMode':'kill','Restart':'no','NotifyAccess':'none'}
    require(props==expected,'actual manager safety properties differ: '+str(props))
    values={k:uint(unit,'Service',k) for k in ('RuntimeMaxUSec','RuntimeRandomizedExtraUSec','TimeoutStartUSec','TimeoutStopUSec')}
    require(values=={'RuntimeMaxUSec':runtime,'RuntimeRandomizedExtraUSec':0,'TimeoutStartUSec':START,'TimeoutStopUSec':stop},'actual manager timeout properties differ')
    active=uint(unit,'Unit','ActiveEnterTimestampMonotonic')
    n=now();require(0<active<=n<active+runtime,'manager activation timestamp/deadline invalid')
    # Independent same kernel lane ownership check, plus sibling exclusion and exact I/O class.
    p=Path('/sys/fs/cgroup')/group.lstrip('/')
    require(os.sched_getaffinity(0)=={0} and os.getpriority(os.PRIO_PROCESS,0)==19,'CPU0/Nice19 missing')
    for path,cap in ((p,1),(p.parent,1),(p.parent.parent,6)):
        a,b=(path/'cpu.max').read_text().split();require(a.isdecimal() and b.isdecimal() and 0<int(a)<=int(b)*cap,'kernel CPU quota differs')
    require(all(not x.read_text().strip() for sib in p.parent.iterdir() if sib.is_dir() and sib!=p for x in sib.rglob('cgroup.procs')),'other lane1 service active')
    require(command(['/usr/bin/ionice','-p',str(os.getpid())]).strip()=='idle','kernel idle I/O class missing')
    return dict(unit=unit,cgroup=group,props=props,values=values,active_enter_us=active,observed_us=n,manager_expected_termination_us=active+runtime+stop,boot_id=BOOT.read_text().strip())
def validate_inlane(start,mgr,current):
    pre=start['manager_preclaim'];validate_preclaim(pre)
    require(start['boot_id']==pre['boot_id']==mgr['boot_id']==current['boot_id'],'boot identity changed')
    require(type(start['start_monotonic_us']) is int and pre['observed_us']<=start['start_monotonic_us']<=mgr['active_enter_us']<=mgr['observed_us']<=current['observed_us'],'manager/outer/reaper monotonic order invalid')
    expected_props={'Type':'exec','ActiveState':'active','SubState':'running','ControlGroup':mgr['cgroup'],'KillMode':'control-group','KillSignal':'15','FinalKillSignal':'9','SendSIGKILL':'yes','TimeoutStopFailureMode':'kill','Restart':'no','NotifyAccess':'none'}
    require(mgr['props']==expected_props and exact_unit(mgr['cgroup'])==mgr['unit'],'manager policy receipt differs')
    require(mgr['values']=={'RuntimeMaxUSec':RUNTIME,'RuntimeRandomizedExtraUSec':0,'TimeoutStartUSec':START,'TimeoutStopUSec':STOP},'manager timeout values not exact')
    require(all(type(v) is int for v in (mgr['active_enter_us'],mgr['observed_us'],mgr['manager_expected_termination_us'],current['observed_us'],current['next_reaper_us'],current['runway_us'])) and current['runway_us']==current['next_reaper_us']-current['observed_us']>0 and 0<=current['observed_us']-mgr['observed_us']<=10_000_000,'manager/reaper receipt timestamps invalid')
    require(mgr['manager_expected_termination_us']==mgr['active_enter_us']+RUNTIME+STOP,'manager bound arithmetic mismatch')
    require(pre['next_reaper_us']==current['next_reaper_us'] and current['next_reaper_us']-mgr['manager_expected_termination_us']>=MARGIN,'whole owned manager bound plus cleanup does not fit unchanged natural reaper')
    require(mgr['observed_us']<mgr['active_enter_us']+RUNTIME,'runtime deadline elapsed before actual startup')
def check_terminal(start,terminal,receipt,svc):
    m=receipt['manager'];r=receipt['reaper'];validate_inlane(start,m,r)
    require(receipt['state']=='actual_inlane_manager_bounded_before_fingerprints' and receipt['nonce']==start['nonce']==terminal['nonce'] and receipt['stage_sha256']==start['stage_sha256'] and receipt['boot_id']==terminal['boot_id']==start['boot_id'],'manager admission receipt scope mismatch')
    require(m['unit']==svc['unit'] and m['cgroup']==svc['cgroup'] and svc['active']=='inactive' and svc['substate']=='dead' and svc['cgroup_processes']==0,'owned manager terminal not exact')
    require(type(terminal['end_monotonic_us']) is int and m['observed_us']<=terminal['end_monotonic_us']<r['next_reaper_us'],'actual outer terminal not before natural reaper deadline')
    require(terminal['end_monotonic_us']<=m['manager_expected_termination_us']+MARGIN,'actual outer terminal did not settle within bounded manager plus margin')
    return dict(manager_runtime_limit_us=RUNTIME,manager_stop_limit_us=STOP,planned_reaper_us=r['next_reaper_us'],actual_outer_terminal_us=terminal['end_monotonic_us'],actual_unit=svc['unit'],manager_start_sha256=None,manager_policy_not_absolute_uninterruptible_kernel_guarantee=True)
