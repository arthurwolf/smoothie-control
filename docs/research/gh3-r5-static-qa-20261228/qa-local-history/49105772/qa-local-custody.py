"""Read-only browser custody diagnostics; strict no remapping or affinity changes."""
from pathlib import Path
import hashlib
import importlib.util
import json
import os
import subprocess
import sys

ORIGINAL=Path(__file__).resolve().parent/"qa-local-guard.py"
GUARD_SHA="4341e64e481be18de762bb1e5189a4db7efb849451a770e8ef89c03e1fd46f7a"
CHROMIUM=Path("/snap/chromium/3622/usr/lib/chromium-browser/chrome")
PYTHON="/usr/bin/python3"
PYTHON_FLAGS=("-I","-S","-B")
KNOWN_CDP_TYPES={"browser","GPU","renderer","network.mojom.NetworkService","storage.mojom.StorageService","audio.mojom.AudioService"}


def classify(rows, lane, metadata):
    """Classify exact CDP IDs against the actual owned kernel service; aliases are evidence, never substitutions."""
    failures=[]
    observations=[]
    used=set()
    if not isinstance(rows,list) or not rows:
        return {"passed":False,"failures":["missing_process_rows"],"observations":[]}
    for row in rows:
        if not isinstance(row,dict) or type(row.get("id")) is not int or row["id"]<=0 or not isinstance(row.get("type"),str) or row.get("type") not in KNOWN_CDP_TYPES:
            failures.append("invalid_cdp_process_row")
            continue
        pid=row["id"]; kind=row["type"]
        if pid in used:
            failures.append("duplicate_cdp_id")
            continue
        used.add(pid)
        result={"cdp_pid":pid,"type":kind}
        aliases=sorted(host_pid for host_pid,nsids in lane.items() if host_pid!=pid and pid in nsids[1:])
        result["owned_namespace_aliases"]=aliases
        fact=metadata(pid,pid in lane)
        result.update(fact)
        # A direct host PID is not sufficient when another owned process has that same
        # nested namespace ID. Never choose a winner or accept an inferred translation.
        if aliases:
            result["status"]="namespace_alias_collision" if pid in lane else "namespace_alias_unresolved"
        elif pid not in lane:
            if fact.get("pid_exists") is False:
                result["status"]="missing_or_exited_pid"
            elif fact.get("same_service") is False:
                result["status"]="cgroup_mismatch"
            else:
                result["status"]="membership_unverified"
        elif fact.get("error"):
            result["status"]=fact["error"]
        elif fact.get("same_service") is not True:
            result["status"]="cgroup_mismatch"
        elif kind=="browser" and fact.get("browser_executable_matches") is not True:
            result["status"]="browser_root_executable_unverified"
        elif fact.get("affinity")!=[0]:
            result["status"]="main_affinity_mismatch"
        elif fact.get("other_thread_affinities"):
            result["status"]="thread_affinity_mismatch"
        elif fact.get("identity_stable") is not True:
            result["status"]="identity_unverified"
        else:
            result["status"]="exact_id_cgroup_cpu0_verified"
        if result["status"]!="exact_id_cgroup_cpu0_verified":
            failures.append(result["status"])
        observations.append(result)
    browser_rows=[o for o in observations if o["type"]=="browser"]
    if len(browser_rows)!=1:failures.append("exactly_one_browser_root_required")
    # If any live service member has an unverified namespace identity, competing aliases
    # cannot be excluded. A disappearing process is not a pass.
    if any(not nsids or nsids[0]!=host_pid for host_pid,nsids in lane.items()):
        failures.append("owned_namespace_map_incomplete")
    return {"passed":not failures,"failures":failures,"observations":observations}


def verify_python_isolation():
    flags=sys.flags
    if not (flags.isolated==1 and flags.no_site==1 and flags.dont_write_bytecode==1
            and flags.ignore_environment==1 and flags.optimize==0):
        raise RuntimeError("Python requires -I -S -B and optimization disabled")
    if Path(sys.executable).resolve()!=Path(PYTHON).resolve():
        raise RuntimeError("Unexpected Python executable")


def original_guard():
    if hashlib.sha256(ORIGINAL.read_bytes()).hexdigest()!=GUARD_SHA:
        raise RuntimeError("Original resource guard identity changed")
    spec=importlib.util.spec_from_file_location("r5_guard",ORIGINAL)
    guard=importlib.util.module_from_spec(spec);spec.loader.exec_module(guard)
    return guard


def cgroup(path):
    return next(line[3:] for line in path.read_text().splitlines() if line.startswith("0::"))


def namespace_ids(pid):
    return tuple(map(int,next(line.split()[1:] for line in (Path("/proc")/str(pid)/"status").read_text().splitlines() if line.startswith("NSpid:"))))


def start_tick(pid):
    # The process name is delimited by parentheses and may itself contain spaces/parentheses.
    return int((Path("/proc")/str(pid)/"stat").read_text().rsplit(")",1)[1].split()[19])


class KernelRead:
    """Only inspect full proc metadata for current members of the single task-owned service."""
    def __init__(self,group):
        self.group=group
        self.service=Path("/sys/fs/cgroup")/group.lstrip("/")

    def owned_ids(self):
        return {int(x) for f in self.service.rglob("cgroup.procs") for x in f.read_text().split()}

    def namespace_map(self):
        result={}
        for pid in sorted(self.owned_ids()):
            try:result[pid]=namespace_ids(pid)
            except (OSError,ValueError,StopIteration):result[pid]=()
        return result

    def metadata(self,pid,owned):
        proc=Path("/proc")/str(pid)
        try:
            same=cgroup(proc/"cgroup")==self.group
        except (FileNotFoundError,ProcessLookupError):
            return {"pid_exists":False,"error":"missing_or_exited_pid"}
        except (OSError,ValueError,StopIteration) as exc:
            return {"error":"cgroup_unreadable","exception":type(exc).__name__}
        fact={"pid_exists":True,"same_service":same}
        if not owned or not same:
            # Outside the authorized service: do not read cmdline/environment/affinity or touch the process.
            return fact
        try:
            before=start_tick(pid)
            nsids=namespace_ids(pid)
            # A sandboxed child may deny exe read; keep the original cgroup/CPU check observable.
            # The mandatory browser-root identity remains fail-closed when the exe is unreadable.
            try:
                exe=(proc/"exe").stat()
                expected=CHROMIUM.stat()
                executable_matches=(exe.st_dev,exe.st_ino)==(expected.st_dev,expected.st_ino)
            except OSError:
                executable_matches=None
            affinity=sorted(os.sched_getaffinity(pid))
            mismatches=[]
            for task in sorted((proc/"task").iterdir()):
                tid=int(task.name)
                actual=sorted(os.sched_getaffinity(tid))
                if actual!=[0]:
                    mismatches.append({"tid":tid,"affinity":actual})
            after=start_tick(pid)
            fact.update(start_tick=before,namespace_ids=nsids,affinity=affinity,browser_executable_matches=executable_matches,
                        other_thread_affinities=mismatches,identity_stable=(before==after
                            and pid in self.owned_ids() and cgroup(proc/"cgroup")==self.group))
        except (FileNotFoundError,ProcessLookupError):
            fact["error"]="owned_pid_or_thread_exited"
        except (OSError,ValueError,StopIteration,IndexError) as exc:
            fact.update(error="owned_metadata_unreadable",exception=type(exc).__name__)
        return fact


def main():
    verify_python_isolation()
    guard=original_guard()
    owner=guard.owned_lane()
    reader=KernelRead(owner["cgroup"])
    boundary=json.loads(Path("/media/arthur/tmp/iris-gh3-local-r3/NETWORK-BOUNDARY.json").read_bytes())
    if boundary.get("state")!="actual_loopback_only_process_namespace_verified" or boundary["hostNet"]==boundary["sessionNet"] or os.readlink("/proc/self/ns/net")!=boundary["sessionNet"]:raise RuntimeError("actual private process network boundary absent")
    if len(sys.argv)!=2:
        raise RuntimeError("One exact task-owned CDP evidence file required")
    path=Path(sys.argv[1])
    if path.is_symlink() or path.resolve().parent != Path("/media/arthur/tmp/iris-gh3-local-r3/actual"):
        raise RuntimeError("CDP evidence outside task-owned output")
    rows=json.loads(path.read_bytes())
    if path.name not in {"cdp-before.json","cdp-pre-capture.json","cdp-post-capture.json"}:raise RuntimeError("unknown CDP capture label")
    lane=reader.namespace_map()
    report=classify(rows,lane,reader.metadata)
    if path.name!="cdp-before.json" and not any(r.get("type")=="renderer" for r in report["observations"]):
        report["passed"]=False;report["failures"].append("actual_capture_renderer_absent")
    for r in report["observations"]:
        if r["status"]!="exact_id_cgroup_cpu0_verified":continue
        try:
            p=r["cdp_pid"];net=os.readlink(Path("/proc")/str(p)/"ns/net")
            if start_tick(p)!=r["start_tick"] or net==boundary["hostNet"] or (r["type"] in {"browser","network.mojom.NetworkService"} and net!=boundary["sessionNet"]):raise RuntimeError("network namespace or PID drift")
            r["observed_network_namespace"]=net
        except (OSError,RuntimeError,ValueError):
            report["passed"]=False;report["failures"].append("owned_browser_network_namespace_unverified")
    # Preserve the exact original per-CDP-ID process check as a second, independent readback.
    if isinstance(rows,list) and rows and all(isinstance(row,dict) and type(row.get("id")) is int and row["id"]>0 for row in rows):
        ids=[str(row["id"]) for row in rows]
        old=subprocess.run([PYTHON,*PYTHON_FLAGS,str(ORIGINAL),"browser-pids",*ids],capture_output=True,text=True)
        report["original_guard"]={"exit":old.returncode,"stdout":old.stdout,"stderr":old.stderr}
        if old.returncode:
            report["passed"]=False
            report["failures"].append("original_guard_readback_refused")
    report["owner"]=owner
    report["owned_lane_pid_namespace_map"]={str(p):list(nsids) for p,nsids in lane.items()}
    print(json.dumps(report))
    return 0 if report["passed"] else 75


if __name__=="__main__":
    try:sys.exit(main())
    except Exception as error:
        print(json.dumps({"passed":False,"failures":["guard_preflight_failed"],"exception":type(error).__name__,"message":str(error)}))
        sys.exit(75)
