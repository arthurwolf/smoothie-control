"""Validate the actual task-private D-Bus session, never the host desktop session."""
import json
import os
from pathlib import Path
import re
import stat
import subprocess
import sys

ROOT=Path("/media/arthur/tmp/iris-gh3-local-r3")
ACTUAL=ROOT/"actual"
SOCKET=ACTUAL/"browser-bus.sock"
FORBIDDEN=("org.freedesktop.systemd1","org.freedesktop.portal.Desktop")
DBUS_NAME="org.freedesktop.DBus"
DAEMON=Path("/usr/bin/dbus-daemon")
SEND="/usr/bin/dbus-send"

def require(value, reason):
    if not value:
        raise RuntimeError(reason)

def exact_address(address, socket):
    """Reject any host/abstract/TCP/fallback or multi-address transport."""
    require(re.fullmatch(r'unix:path='+re.escape(str(socket))+r'(?:,guid=[0-9a-f]{32})?',address) is not None,
            "Not the exact task-private Unix socket address")
    return address

def reply_value(text, kind):
    """Strict parser for exact dbus-send typed replies; no shell interpolation."""
    lines=text.strip().splitlines()
    require(len(lines)==2 and lines[0].startswith("method return ") and "sender=org.freedesktop.DBus" in lines[0],
            "Unexpected D-Bus reply envelope")
    result=re.fullmatch(kind+r' (.+)',lines[1].strip())
    require(result is not None,"Unexpected D-Bus reply signature")
    return result.group(1)

def reply_names(text):
    lines=[line.strip() for line in text.strip().splitlines()]
    require(len(lines)>=3 and lines[0].startswith("method return ") and "sender=org.freedesktop.DBus" in lines[0]
            and lines[1]=="array [" and lines[-1]=="]","Unexpected D-Bus names reply envelope")
    names=[]
    for value in lines[2:-1]:
        match=re.fullmatch(r'string "([A-Za-z0-9_\-.]+)"',value)
        require(match is not None,"Unknown D-Bus activatable-name format")
        names.append(match.group(1))
    require(set(names)<={DBUS_NAME} and len(names)==len(set(names)),"Unexpected service activation available")
    return names

def validate_snapshot(value, before=None):
    require(value["daemon_same_service"] is True and value["daemon_affinity"]==[0]
            and value["daemon_inode_verified"] is True and value["socket_owner_verified"] is True,"Private broker custody not verified")
    require(value["owners"]=={name:False for name in FORBIDDEN},"Desktop service present")
    require(set(value["activatable_names"])<={DBUS_NAME},"Unexpected service activation available")
    require(re.fullmatch(r"[0-9a-f]{32}",value["bus_id"]) is not None,"Bus identity missing")
    if before is not None:
        for name in ("bus_id","daemon_pid","daemon_start_tick","address","cgroup"):
            require(value[name]==before[name],"Private bus identity changed during probe: "+name)

def dbus_call(address, method, argument=None, literal=False):
    # Only these broker-local read-only methods; never activation or systemd/portal method calls.
    require(method in {"GetId","GetConnectionUnixProcessID","NameHasOwner","ListActivatableNames"},"Unsupported broker observation")
    args=[SEND,"--bus="+address,"--dest="+DBUS_NAME,
          "--print-reply=literal" if literal else "--print-reply","--reply-timeout=2000",
          "/org/freedesktop/DBus",DBUS_NAME+"."+method]
    if argument is not None:args.append("string:"+argument)
    completed=subprocess.run(args,capture_output=True,text=True,timeout=4)
    require(completed.returncode==0,"Private broker observation failed: "+method)
    return completed.stdout

def cgroup(path):
    return next(line[3:] for line in path.read_text().splitlines() if line.startswith("0::"))

def snapshot():
    flags=sys.flags
    require(flags.isolated==1 and flags.no_site==1 and flags.dont_write_bytecode==1
            and flags.ignore_environment==1 and flags.optimize==0,"Expected isolated unoptimized Python")
    group=cgroup(Path("/proc/self/cgroup"));cg=Path("/sys/fs/cgroup")/group.lstrip("/")
    require(cg.parent.name=="background-work-dot1.slice" and cg.parent.parent.name=="background-work.slice"
            and os.sched_getaffinity(0)=={0},"Not exact local lane1")
    for current,limit in ((cg,1),(cg.parent,1),(cg.parent.parent,6)):
        quota,period=(current/"cpu.max").read_text().split()
        require(quota!="max" and 0<int(quota)<=int(period)*limit,"Unexpected lane CPU quota")
    owner=ACTUAL.stat()
    sock=SOCKET.lstat()
    require(ACTUAL.resolve()==ACTUAL and owner.st_uid==os.getuid() and owner.st_mode & 0o077==0
            and stat.S_ISSOCK(sock.st_mode) and sock.st_uid==os.getuid(),"Private socket ownership not verified")
    address=exact_address(os.environ.get("DBUS_SESSION_BUS_ADDRESS",""),SOCKET)
    bus_id=dbus_call(address,"GetId",literal=True).strip()
    pid=int(reply_value(dbus_call(address,"GetConnectionUnixProcessID",DBUS_NAME),"uint32"))
    require(pid>1,"Invalid private daemon PID")
    proc=Path("/proc")/str(pid)
    require(cgroup(proc/"cgroup")==group,"Private daemon escaped authorized service")
    expected=DAEMON.stat(); observed=(proc/"exe").stat()
    start_tick=int((proc/"stat").read_text().rsplit(")",1)[1].split()[19])
    owners={}
    for name in FORBIDDEN:
        answer=reply_value(dbus_call(address,"NameHasOwner",name),"boolean")
        require(answer in {"true","false"},"Unknown owner response")
        owners[name]=(answer=="true")
    return {"address":address,"bus_id":bus_id,"daemon_pid":pid,"daemon_start_tick":start_tick,
            "cgroup":group,"daemon_same_service":True,"daemon_affinity":sorted(os.sched_getaffinity(pid)),
            "daemon_inode_verified":(expected.st_dev,expected.st_ino)==(observed.st_dev,observed.st_ino),
            "socket_owner_verified":True,"owners":owners,
            "activatable_names":reply_names(dbus_call(address,"ListActivatableNames"))}

def main():
    label=sys.argv[1:] 
    require(label in (["before"],["after"]),"Exact before/after label required")
    before_file=ACTUAL/"private-bus-before.json"
    result=snapshot()
    prior=json.loads(before_file.read_text()) if label==["after"] else None
    validate_snapshot(result,prior)
    print(json.dumps(result,indent=2))
    return 0

if __name__=="__main__":
    try:sys.exit(main())
    except Exception as exc:
        print(json.dumps({"passed":False,"error":str(exc)}))
        sys.exit(75)
