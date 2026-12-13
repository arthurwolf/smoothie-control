#!/usr/bin/env python3
"""Snapshot only qualification inputs, then use the installed remote compiler service."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument("--out", required=True)
parser.add_argument("--sanitize", action="store_true")
operation = parser.add_mutually_exclusive_group()
operation.add_argument("--check-types", action="store_true")
operation.add_argument("--check-native", action="store_true")
operation.add_argument("--build-wasm", action="store_true")
sdk = parser.add_mutually_exclusive_group()
sdk.add_argument("--emsdk-root", help="Remote Emscripten installation for --build-wasm")
sdk.add_argument("--bootstrap-emsdk", help="Fresh remote scratch directory for the pinned SDK and both Wasm builds")
parser.add_argument("--with-screen-compiler", action="store_true", help="Also build the browser screen compiler")
args = parser.parse_args()
if (args.emsdk_root or args.bootstrap_emsdk) and not args.build_wasm:
    parser.error("SDK options require --build-wasm")
if args.with_screen_compiler and not args.build_wasm:
    parser.error("--with-screen-compiler requires --build-wasm")
root = Path(__file__).resolve().parents[3]
out = Path(args.out).resolve()
if out.parent != Path("/media/arthur/build") or not out.name.startswith("smoothie-control-qualification-"):
    raise SystemExit("Output must be a fresh task-owned build scratch directory")
out.mkdir(exist_ok=False)
(out / ".scratch-reaper").touch()
job_id = out.name
boot_id = Path("/proc/sys/kernel/random/boot_id").read_text().strip()
def report(status, percent, message, **extra):
    record = dict(job_id=job_id,status=status,percent=percent,message=message,
                  details="What: Shared C++17/TypeScript runtime qualification\nWhy: Compile and execute the newly authored contract tests\nNow: " + message + "\nNext: Inspect results and repair failures\nWatch: Isolated remote execution; no machine connection", **extra)
    temporary = out / "progress.next"
    temporary.write_text(json.dumps(record) + "\n")
    temporary.replace(out / "progress.json")
(out / "owner.json").write_text(json.dumps(dict(pid=os.getpid(),boot_id=boot_id,job_id=job_id)))
report("running",10,"Snapshotting shared runtime qualification inputs - step 1 of 3")
snapshot = out / "source"
snapshot.mkdir()
trees = ["contracts", "packages/contracts", "packages/core", "native/core", "themes", "examples/change-triggers",
         "examples/component-lab", "examples/shared-screens", "examples/interface-sets", "examples/i18n", "demos/3d-printer"]
if args.build_wasm:
    trees = ["contracts/native/include", "native/core", "native/wasm"]
files = [] if args.build_wasm else ["package.json", "tsconfig.json", "tools/screen-compiler/targets.txt", "packages/plugins/src/abi/abi.ts"]
if args.bootstrap_emsdk or args.with_screen_compiler:
    files = ["tools/screen-compiler/cli_support.hpp", "tools/screen-compiler/targets.txt"]
for relative in trees:
    destination = snapshot / relative
    destination.parent.mkdir(parents=True,exist_ok=True)
    shutil.copytree(root / relative,destination,ignore=shutil.ignore_patterns("target","node_modules","__pycache__"))
for relative in files:
    (snapshot / relative).parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(root / relative,snapshot / relative)
artifacts = out / "artifacts"
artifacts.mkdir()
command = ["ni-build","arm","--root",str(snapshot),"--out",str(artifacts)]
for relative in trees + files:
    command += ["--include",relative]
if args.build_wasm:
    if args.bootstrap_emsdk:
        command += ["--", "bash", "native/wasm/build_with_isolated_sdk.sh", args.bootstrap_emsdk]
    elif args.with_screen_compiler:
        command += ["--", "bash", "-c",
                    'bash native/wasm/build.sh "$@" && bash native/wasm/build_screen_compiler.sh "$@"',
                    "build-wasm"]
        if args.emsdk_root:
            command.append(args.emsdk_root)
    else:
        command += ["--", "bash", "native/wasm/build.sh"]
        if args.emsdk_root:
            command.append(args.emsdk_root)
    report("running",35,"Building the browser screen engine remotely - step 2 of 3")
else:
    script = "check_types.sh" if args.check_types else "check_native.sh" if args.check_native else "run.sh"
    command += ["--","bash","-c",("SC_SANITIZE=ON " if args.sanitize else "") + "bash native/core/qualification/" + script]
    report("running",35,"Checking shared runtime TypeScript types remotely - step 2 of 3" if args.check_types else "Checking native core without exceptions or RTTI - step 2 of 3" if args.check_native else "Compiling and testing shared runtime remotely - step 2 of 3")
try:
    with (out / "output.log").open("w") as output:
        completed = subprocess.run(command,cwd=snapshot,stdout=output,stderr=subprocess.STDOUT,check=False)
    (out / "result.json").write_text(json.dumps(dict(command=command,exit_code=completed.returncode)) + "\n")
    if completed.returncode:
        report("error",100,"Shared runtime qualification failed - inspect compiler/test results",error="Remote qualification exited " + str(completed.returncode))
    else:
        report("done",100,"Browser screen engine build completed" if args.build_wasm else "Shared runtime strict TypeScript check passed" if args.check_types else "Native core compiled without exceptions or RTTI" if args.check_native else "Shared runtime qualification passed - compile and both suites completed")
    sys.exit(completed.returncode)
except Exception as error:
    report("error",100,"Shared runtime qualification launcher failed",error=str(error))
    raise
