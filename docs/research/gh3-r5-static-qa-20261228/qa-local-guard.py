#!/usr/bin/env python3
"""Local provenance/CPU and resource checks. No remote identity substitution."""
import os, pathlib, re, sys, json, time
P=pathlib.Path
def cgroup(pid):
    return next(x.split(':',2)[2] for x in (P('/proc')/str(pid)/'cgroup').read_text().splitlines() if x.startswith('0::'))
def owned_lane():
    group=cgroup(os.getpid())
    if not re.search(r'/background-work\.slice/background-work-dot1\.slice/[^/]+\.service$',group):raise ValueError('not actual lane1 systemd child')
    p=P('/sys/fs/cgroup')/group.lstrip('/')
    quotas=[]
    for path,cap in [(p,1),(p.parent,1),(p.parent.parent,6)]:
        a,b=(path/'cpu.max').read_text().split();a,b=int(a),int(b)
        if not 0<a<=b*cap:raise ValueError('CPU quota absent or exceeds authorized cap')
        quotas.append(dict(path=str(path),quota=a,period=b,maximum=cap))
    if os.sched_getaffinity(0)!={0}:raise ValueError('not actual CPU0 affinity')
    if 'NI_BUILD_REMOTE_JOB' in os.environ:raise ValueError('remote provenance forbidden in local runner')
    return dict(provenance='local systemd lane1 only',cgroup=group,affinity=[0],quotas=quotas)
def sample():
    def psi(name):return float(re.search(r'avg10=([0-9.]+)',P('/proc/pressure',name).read_text()).group(1))
    return dict(load=float(P('/proc/loadavg').read_text().split()[0]),cpu_psi=psi('cpu'),io_psi=psi('io'),epoch=time.time())
def healthy(s):return s['load']<=18 and s['cpu_psi']<=10 and s['io_psi']<=10
def main():
    mode=sys.argv[1];info=owned_lane()
    if mode=='lane':
        print(json.dumps(info));return
    if mode=='admit':
        s=[sample()]
        if not healthy(s[0]):raise ValueError('first resource reading refused '+str(s[0]))
        time.sleep(30);s.append(sample())
        if not healthy(s[1]):raise ValueError('second resource reading refused '+str(s[1]))
        print(json.dumps(dict(info,samples=s)));return
    if mode=='browser-pids':
        # Actual own Browser CDP reported PIDs only. No unrelated browser inspection.
        ids=[int(x) for x in sys.argv[2:]]
        if not ids:raise ValueError('missing browser process IDs')
        for pid in ids:
            if cgroup(pid)!=info['cgroup'] or os.sched_getaffinity(pid)!={0}:raise ValueError('browser process outside authorized CPU0 service')
        print(json.dumps(dict(info,browser_pids=ids)));return
    raise ValueError('unknown guard mode')
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,StopIteration,IndexError) as e:
        print('Local guard refused:',e,file=sys.stderr);sys.exit(75)
