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
operation.add_argument("--integrated", metavar="SDK_OR_FRESH_SCRATCH", help="Build and exercise both browser modules against the same source snapshot")
operation.add_argument("--navigation", action="store_true", help="Decode every package and exercise cancellation through redirects")
operation.add_argument("--check-probing", action="store_true", help="Exercise probe screens and stock fixtures using a verified engine")
operation.add_argument("--generate-contracts",action="store_true",help="Return generated bindings for review")
operation.add_argument("--check-types", action="store_true")
operation.add_argument("--check-native", action="store_true")
operation.add_argument("--build-wasm", action="store_true")
sdk = parser.add_mutually_exclusive_group()
sdk.add_argument("--emsdk-root", help="Remote Emscripten installation for --build-wasm")
sdk.add_argument("--bootstrap-emsdk", help="Fresh remote scratch directory for the pinned SDK and both Wasm builds")
parser.add_argument("--with-screen-compiler", action="store_true", help="Also build the browser screen compiler")
parser.add_argument("--with-desktop",action="store_true",help="Check and bundle the desktop shell against the integrated web build")
parser.add_argument("--with-web", action="store_true", help="Check and package the web host with the just-built engine")
parser.add_argument("--refresh-fixtures",action="store_true",help="Return regenerated component fixtures after native comparison")
parser.add_argument("--probe-captures",action="store_true",help="Render all observed Review screens in offline Chromium")
args = parser.parse_args()
if args.probe_captures and not args.check_probing:
    parser.error("--probe-captures requires --check-probing")
if args.refresh_fixtures and not args.integrated:
    parser.error("--refresh-fixtures requires --integrated")
if args.with_desktop and not args.with_web:
    parser.error("--with-desktop requires --with-web")
if args.with_web and not args.integrated:
    parser.error("--with-web requires --integrated")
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
         "examples/component-lab", "examples/shared-screens", "examples/interface-sets", "examples/i18n",
         "demos/3d-printer", "demos/plugin-hello"]
if args.build_wasm:
    trees = ["contracts/native/include", "native/core", "native/wasm"]
files = [] if args.build_wasm else ["package.json", "tsconfig.json", "tools/screen-compiler/targets.txt", "packages/plugins/src/abi/abi.ts"]
if not args.build_wasm:
    files.append("distribution/pi-image/overlay/usr/share/smoothie-control/storage-unavailable.yaml")
    # The contract freshness check validates both hosts, including the plugin grant tables.
    files.extend(["native/plugins/src/capability_tables.hpp", "packages/plugins/src/capability_tables.ts"])
    for directory, suffix in (("native/machine/src/protocol", "cpp"), ("packages/machine/src/protocol", "ts")):
        files.extend(f"{directory}/{name}.{suffix}" for name in ("supported_operations", "smoothieware_v1", "smoothieware_v2"))
    files.extend(["sdk/c/include/smoothie_control_abi.h","sdk/assemblyscript/assembly/abi.ts","sdk/rust/src/abi.rs"])
if args.integrated or args.check_probing:
    trees.append("native/wasm")
    files.append("tools/screen-compiler/cli_support.hpp")
if args.build_wasm or args.integrated or args.check_probing:
    trees.extend(["native/machine/include", "native/machine/src"])
    files = [entry for entry in files if not entry.startswith("native/machine/src/")]
if args.bootstrap_emsdk or args.with_screen_compiler:
    files = ["tools/screen-compiler/cli_support.hpp", "tools/screen-compiler/targets.txt"]
if args.with_web or args.check_probing:
    trees.extend(["web", "ui", "packages/browser-platform", "packages/machine", "packages/plugins", "packages/screen-compiler"])
    files = [entry for entry in files if not entry.startswith(("packages/plugins/", "packages/machine/"))]
    files.extend(["bun.lock", "desktop/src/shared/ipc.ts", "firmware/components/sc_platform/include/sc_platform/network.hpp"])
if not (args.build_wasm or args.with_web or args.check_probing):
    files.append("packages/browser-platform/src/display_presets.ts")
if args.with_desktop:
    files.remove("desktop/src/shared/ipc.ts")
    trees.append("desktop/src")
    files.extend(["desktop/package.json","desktop/tsconfig.json","desktop/bun.lock","desktop/build/icon.png"])
for relative in trees:
    destination = snapshot / relative
    destination.parent.mkdir(parents=True,exist_ok=True)
    shutil.copytree(root / relative,destination,ignore=shutil.ignore_patterns("target","node_modules","__pycache__", "dist"))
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
elif args.integrated:
    command += ["--","bash","native/core/qualification/integrated.sh",args.integrated]
    if args.with_web:
        command.append("--with-web")
    if args.with_desktop:
        command.append("--with-desktop")
    if args.refresh_fixtures:
        command.append("--refresh-fixtures")
    report("running",35,"Rebuilding both browser modules and testing native and browser runtimes together")
elif args.generate_contracts:
    command += ["--","bash","-euc", """
        /home/arthur/.bun/bin/bun contracts/types/generate.ts --out=contract-output
        /home/arthur/.bun/bin/bun contracts/types/generate.ts --check --out=contract-output
    """]
    report("running",35,"Generating and checking shared bindings in isolation")
elif args.probe_captures:
    command += ["--","bash","-euc", """
        test "$(cat packages/core/generated/engine.source-sha256)" = "$(bash native/wasm/source_hash.sh)"
        root=$PWD
        work="$(dirname "$PWD")/probe-render"
        mkdir "$work"
        cp -R "$root/." "$work/"
        cd "$work"
        export PATH="/home/arthur/.bun/bin:$PATH" BUN_INSTALL_CACHE_DIR="$work/.bun-cache" SC_PROBE_TRACES="$work/traces"
        mkdir traces probe-output
        bun install --ignore-scripts --frozen-lockfile
        bun node_modules/typescript/bin/tsc --noEmit -p web/scripts/tsconfig.probing.json
        bun test packages/core/src/test/272-probing-catalogue-integration.test.ts
        bun build web/scripts/probe-render.ts --target browser --external node:module --outfile probe.js
        bun build web/scripts/probe-replay.ts --target browser --external node:module --outfile replay.js
        bun web/scripts/qualify-probing.ts
        mkdir "$root/probe-output"
        tar czf "$root/probe-output/screens.tgz" -C probe-output .
    """]
    report("running",35,"Replaying controller traces on twelve displays in an offline browser")
elif args.check_probing:
    command += ["--","bash","-euc", """
        test "$(cat packages/core/generated/engine.source-sha256)" = "$(bash native/wasm/source_hash.sh)"
        mkdir -p node_modules/@smoothie-control
        for pkg in core contracts; do ln -s "../../packages/$pkg" "node_modules/@smoothie-control/$pkg"; done
        /home/arthur/.bun/bin/bun test packages/core/src/test/*-probing-*.test.ts packages/browser-platform/src/test/{050-transport,170-host-preview,200-probe-archive}-unit.test.ts packages/browser-platform/src/test/{182-bench-probe,192-probe-stock}-integration.test.ts
    """]
    report("running",35,"Checking the saved probe screens against controller and stock fixtures")
elif args.navigation:
    command += ["--", "bash", "-c", "SC_CORPUS_MODE=--navigation bash native/core/qualification/interface_corpus.sh"]
    report("running",35,"Checking saved screens and cancellation on the remote builder")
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
        report("done",100,"Saved screen and cancellation checks passed" if args.navigation else "Browser screen engine build completed" if args.build_wasm else "Shared runtime strict TypeScript check passed" if args.check_types else "Native core compiled without exceptions or RTTI" if args.check_native else "Shared runtime qualification passed - compile and both suites completed")
    sys.exit(completed.returncode)
except Exception as error:
    report("error",100,"Shared runtime qualification launcher failed",error=str(error))
    raise
