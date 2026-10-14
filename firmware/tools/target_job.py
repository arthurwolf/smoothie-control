#!/usr/bin/env python3
"""Pinned ESP32-S3 build inside a hash-verified ni-build whole-job snapshot.

Dependency and compiler work occurs on ni-vm only. Never opens a device, flashes,
connects to a controller, or edits the authoritative source tree.
"""
import hashlib
import fcntl
import json
import os
from pathlib import Path
import shutil
import signal
import shlex
import threading
import subprocess
import sys
import tarfile
import urllib.request
import zipfile


def event(step, **fields):
    print(json.dumps({"type": "progress", "step": step, **fields}), flush=True)


def download(url, path, expected=None):
    if not path.exists():
        partial = path.with_suffix(path.suffix + ".partial")
        with urllib.request.urlopen(url, timeout=120) as source, partial.open("wb") as target:
            shutil.copyfileobj(source, target, 1024 * 1024)
        partial.replace(path)
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    actual = digest.hexdigest()
    if expected is not None and actual != expected:
        raise ValueError("Dependency archive checksum mismatch: " + str(path))
    event("dependency_archive", url=url, sha256=actual, bytes=path.stat().st_size)


def run(argv, env=None, cwd=None):
    subprocess.run(argv, env=env, cwd=cwd, check=True)


def main():
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--sdk-tests-only", action="store_true")
    args = parser.parse_args()
    identity = os.environ.get("NI_BUILD_REMOTE_JOB")
    if not identity or Path("/etc/hostname").read_text().strip() != "ubuntu-vm":
        raise SystemExit("Target compilation requires a ni-build remote job on ni-vm")
    source = Path.cwd()
    # Compiler outputs belong to this dispatcher job. Versioned dependencies
    # are task-owned scratch, locked across attempts and removed at handoff.
    job = source.parent
    cache = Path("/data/smoothie-control-esp32-validation-deps-20261013")
    cache.mkdir(exist_ok=True)
    (cache / ".scratch-reaper").touch()
    dependency_lock = (cache / "dependencies.lock").open("a")
    fcntl.flock(dependency_lock, fcntl.LOCK_EX)
    dependencies = cache / "dependencies"
    dependencies.mkdir(exist_ok=True)
    archive = dependencies / "esp-idf-v5.5.2.zip"
    event("download_sdk", version="5.5.2")
    download("https://dl.espressif.com/github_assets/espressif/esp-idf/releases/download/v5.5.2/esp-idf-v5.5.2.zip", archive,
        "2c7b0f38185a74eac04f1a7c7e09786cac5e271f76ffc4e672c2e5735e626e1d")
    sdk_ready = dependencies / "sdk-extracted"
    if not sdk_ready.exists():
        with zipfile.ZipFile(archive) as bundle:
            for entry in bundle.infolist():
                destination = (dependencies / entry.filename).resolve()
                if not destination.is_relative_to(dependencies.resolve()):
                    raise ValueError("SDK archive path escapes dependency directory")
            bundle.extractall(dependencies)
        sdk_ready.touch()
    sdk_candidates = list(dependencies.glob("*/tools/idf.py"))
    if len(sdk_candidates) != 1:
        raise ValueError("Expected exactly one ESP-IDF source root")
    sdk = sdk_candidates[0].parents[1]
    python_archive = dependencies / "cpython-3.12.15.tar.gz"
    download("https://github.com/astral-sh/python-build-standalone/releases/download/20261009/cpython-3.12.15%2B20261009-x86_64-unknown-linux-gnu-install_only.tar.gz", python_archive,
        "5864001bf969db329fadc2b654c4878c6027d170c6bd77e28f88666260bcaf63")
    python_ready = dependencies / "python-extracted"
    if not python_ready.exists():
        with tarfile.open(python_archive) as bundle:
            bundle.extractall(dependencies, filter="data")
        python_ready.touch()
    bootstrap_python = dependencies / "python/bin/python3"
    tools = cache / "idf-tools"
    temporary = job / "temporary"
    temporary.mkdir()
    env = dict(os.environ, TMPDIR=str(temporary), IDF_PATH=str(sdk), IDF_TOOLS_PATH=str(tools), IDF_PYTHON_CHECK_CONSTRAINTS="yes", IDF_COMPONENT_CACHE_PATH=str(cache / "managed-components-cache"), PIP_NO_CACHE_DIR="1", CMAKE_BUILD_PARALLEL_LEVEL="16")
    event("install_target_tools", target="esp32s3")
    idf_tools = [str(bootstrap_python), str(sdk / "tools/idf_tools.py"), "--non-interactive"]
    run(idf_tools + ["install", "--targets=esp32s3"], env)
    run(idf_tools + ["install-python-env", "--features=core"], env)
    exports = subprocess.check_output(idf_tools + ["export", "--format=key-value"], env=env, text=True)
    for line in exports.splitlines():
        name, separator, value = line.partition("=")
        if separator and name in {"PATH", "IDF_PYTHON_ENV_PATH", "OPENOCD_SCRIPTS", "ESP_ROM_ELF_DIR"}:
            env[name] = value.replace("$PATH", env["PATH"]).replace("${PATH}", env["PATH"])
    python = Path(env["IDF_PYTHON_ENV_PATH"]) / "bin/python"
    run([str(python), "-m", "pip", "install", "cmake==3.30.5", "ninja==1.11.1.4"], env)
    env["PATH"] = str(python.parent) + os.pathsep + env["PATH"]
    real_ninja = shutil.which("ninja", path=env["PATH"])
    if real_ninja is None:
        raise RuntimeError("Pinned Ninja installation did not provide a command")
    build_tools = job / "build-tools"
    build_tools.mkdir()
    ninja = build_tools / "ninja"
    ninja.write_text("#!/bin/sh\nexec " + shlex.quote(real_ninja) + " -j16 -k0 \"$@\"\n")
    ninja.chmod(0o755)
    env["PATH"] = str(build_tools) + os.pathsep + env["PATH"]
    wamr_archive = dependencies / "wamr-2.4.4.tar.gz"
    event("download_wamr", version="2.4.4")
    download("https://github.com/bytecodealliance/wasm-micro-runtime/archive/refs/tags/WAMR-2.4.4.tar.gz", wamr_archive, "03ad51037f06235577b765ee042a462326d8919300107af4546719c35525b298")
    with tarfile.open(wamr_archive) as bundle:
        bundle.extractall(dependencies, filter="data")
    wamr = dependencies / "wasm-micro-runtime-WAMR-2.4.4"
    env["WAMR_ROOT"] = str(wamr)
    work = job / "build-source"
    shutil.copytree(source, work, symlinks=True)
    for component, target in {"sc_contracts": "../../contracts/native", "sc_core": "../../native/core", "sc_plugins": "../../native/plugins", "sc_machine": "../../native/machine"}.items():
        alias = work / "firmware/components" / component
        if not alias.exists():
            alias.symlink_to(target, target_is_directory=True)
    out = source / "target-output"
    out.mkdir()
    if not args.sdk_tests_only:
        event("configure_and_build", target="esp32s3", sdk="5.5.2")
        build = job / "idf-build"
        run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(work / "firmware"), "-B", str(build), "-D", "WAMR_ROOT=" + str(wamr), "build"], env)
        for name in ("smoothie_control_panel.elf", "smoothie_control_panel.bin", "smoothie_control_panel.map", "project_description.json", "size.json"):
            artifact = build / name
            if artifact.exists():
                shutil.copy2(artifact, out / name)
        event("target_build_complete", target="esp32s3", flashed=False)
    # Ubuntu's shared libslirp dependency is absent on the build host. Keep its
    # checksum-pinned package private to this task; never install system packages.
    qemu_deb = dependencies / "libslirp0_4.9.1-1ubuntu1.1_amd64.deb"
    download("https://archive.ubuntu.com/ubuntu/pool/main/libs/libslirp/libslirp0_4.9.1-1ubuntu1.1_amd64.deb", qemu_deb,
        "bfc8e5afed3287ecd28675fd683913e6b3c9d73bd16a63bc8f45cc3b7e6f83fb")
    qemu_libraries = cache / "qemu-libraries"
    qemu_libraries.mkdir(exist_ok=True)
    run(["dpkg-deb", "--extract", str(qemu_deb), str(qemu_libraries)], env)
    env["LD_LIBRARY_PATH"] = str(qemu_libraries / "usr/lib/x86_64-linux-gnu") + os.pathsep + env.get("LD_LIBRARY_PATH", "")
    run(idf_tools + ["install", "qemu-xtensa"], env)
    exports = subprocess.check_output(idf_tools + ["export", "--format=key-value"], env=env, text=True)
    for line in exports.splitlines():
        name, separator, value = line.partition("=")
        if separator and name == "PATH":
            env[name] = value.replace("$PATH", env["PATH"]).replace("${PATH}", env["PATH"])
    event("build_sdk_tests", target="esp32s3")
    test_build = job / "idf-test-build"
    test_project = work / "firmware/tests/idf"
    run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(test_project), "-B", str(test_build), "build"], env)
    event("run_sdk_tests_in_qemu", target="esp32s3", hardware=False)
    process = subprocess.Popen([str(python), str(sdk / "tools/idf.py"), "-C", str(test_project), "-B", str(test_build), "qemu"],
        env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1, start_new_session=True)
    timed_out = threading.Event()
    def terminate_owned_test():
        timed_out.set()
        try:
            os.killpg(process.pid, signal.SIGTERM)
        except ProcessLookupError:
            pass
    # This is a bounded boot/test requirement, not a guard on another job.
    deadline = threading.Timer(120, terminate_owned_test)
    deadline.start()
    transcript = []
    finished = False
    try:
        for line in process.stdout:
            transcript.append(line)
            print(line, end="", flush=True)
            if "SC_PLATFORM_UNITY_FINISHED" in line:
                finished = True
                os.killpg(process.pid, signal.SIGTERM)
                break
        try:
            process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
    finally:
        deadline.cancel()
        process.stdout.close()
        if process.returncode is None:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
    text = "".join(transcript)
    (out / "qemu-tests.log").write_text(text)
    if timed_out.is_set() or not finished or "0 Failures" not in text:
        raise RuntimeError("ESP32-S3 QEMU SDK tests did not finish with zero Unity failures")
    event("sdk_qemu_tests_complete", target="esp32s3", hardware=False)


if __name__ == "__main__":
    main()
