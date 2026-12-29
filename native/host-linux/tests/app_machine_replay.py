#!/usr/bin/env python3
"""Run the installed app entry point against a synthetic serial controller."""
import argparse
import concurrent.futures
import hashlib
import json
import os
import pathlib
import pty
import select
import subprocess
import threading
import time

SCREEN = """schema_version: "0.1"
id: replay-home
title: Controller replay
root:
  kind: container
  id: root
  layout:
    direction: column
  children:
    - kind: text
      id: temperature
      text: "Awaiting controller"
      layout:
        height: 45
      style:
        foreground: foreground
        text_role: section
{binding}"""


LIST_BUTTON = """    - kind: button
      id: list-jobs
      text: "List controller files"
      layout:
        height: 60
      events:
        activate:
          - kind: machine_request
            intent:
              kind: job_list
"""

POLL_REQUESTS = {b"M115", b"M105", b"M27", b"M27 -b", b"progress", b"$G", b"get status", b"?"}
REFRESH_BUTTON = """    - kind: button
      id: refresh-programs
      text: "Refresh programs"
      layout:
        height: 60
      events:
        activate:
          - kind: set_setting
            key: program_library.refresh
            value: true
"""
PROGRAM_LIST = """    - kind: list
      id: staged-programs
      layout:
        height: 48
{items}"""


def stage_after_start(folder, library):
    deadline = time.monotonic() + 10
    while not (folder / "frame-00.png").is_file():
        if time.monotonic() >= deadline:
            raise AssertionError("panel did not capture its startup frame")
        time.sleep(0.01)
    source = folder / "part.NC"
    source.write_text("G21\n")
    source.rename(library / source.name)


def capture(app, theme, workspace, case, binding, port=None, list_jobs=False, profile_version=1,
            profile_document=None, existing_profile=None, apply_profile=False):
    folder = workspace / case
    interface = folder / "data/screens/src/replay"
    interface.mkdir(parents=True)
    (interface / "interface.yaml").write_text(
        'schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Synthetic controller fixture\n'
    )
    (interface / "package.yaml").write_text(
        'schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n'
    )
    screen = SCREEN.format(binding=binding)
    if case == "expected":
        screen = screen.replace("Awaiting controller", "Temperature received")
    if list_jobs:
        if case.startswith("read-only-command"):
            screen += LIST_BUTTON.replace("List controller files", "Request home").replace(
                "kind: job_list", "kind: home\n              axes: [x]")
        else:
            screen += LIST_BUTTON
    if case == "read-only-command-expected":
        screen = screen.replace("Awaiting controller", "Host denied operation")
    if case == "request-unconfigured-expected":
        screen = screen.replace("Awaiting controller", "Configure a controller connection first")
    if case == "jobs-expected":
        screen = screen.replace("Awaiting controller", "Controller file received")
    if case == "profile-error-expected":
        screen = screen.replace("Awaiting controller", "Profile rejected")
    if case == "profile-usb-mismatch-expected":
        screen = screen.replace("Awaiting controller", "USB serial mismatch")
    if case == "profile-endstops-expected":
        screen = screen.replace("Awaiting controller", "Min open · Max triggered")
    if case == "profile-axes-expected":
        screen = screen.replace("Awaiting controller", "Work X 1, machine X 3")
    if case == "profile-job-time-expected":
        screen = screen.replace("Awaiting controller", "Elapsed 62, remaining 180")
    if case in ("program-library-expected", "program-refresh-expected"):
        screen = screen.replace("Awaiting controller", "Local program available")
    refresh_case = case in ("program-refresh", "program-refresh-expected")
    if refresh_case:
        screen += REFRESH_BUTTON
    if profile_document is not None:
        screen += """    - kind: button
      id: save-controller-profile
      text: Save profile
      layout: {height: 60}
      events:
        activate:
          - kind: set_setting
            key: controller_profile.save
            value: """ + json.dumps(profile_document) + "\n"
    if apply_profile:
        screen += """    - kind: button
      id: connect-saved-profile
      text: Connect
      visible_when: '(live.controller_profile_pending ?? false) && !(live.controller_profile_applying ?? false)'
      layout: {height: 60}
      events:
        activate:
          - {kind: set_setting, key: controller_profile.connection, value: true}
"""
    if case.startswith(("program-library", "program-refresh")):
        items = ("      items: [{key: part.NC, text: part.NC}]\n"
                 if case.endswith("-expected")
                 else "      bindings: {items: live.program_library.entries}\n")
        screen += PROGRAM_LIST.format(items=items)
    (interface / "home.yaml").write_text(screen)
    env = os.environ.copy()
    for name in ("SC_MACHINE_SERIAL", "SC_MACHINE_HTTP_ORIGIN", "SC_MACHINE_GENERATION",
                 "SC_HOST_TARGET", "SC_HOST_EMULATED"):
        env.pop(name, None)
    if profile_document is not None:
        env.update(SC_HOST_TARGET="pi", SC_HOST_EMULATED="1")
    if existing_profile is not None:
        state = folder / "state"
        state.mkdir()
        (state / "machine.yaml").write_text(existing_profile)
    if case == "program-library":
        env["SC_HOST_TARGET"] = "pi"
        library = folder / "programs"
        library.mkdir()
        (library / "part.NC").write_text("G21\n")
        (library / "ignored.txt").write_text("not a program")
        (library / "empty.nc").touch()
        (library / ".partial.nc").write_text("partial")
    if case == "program-refresh":
        env["SC_HOST_TARGET"] = "pi"
        library = folder / "programs"
        library.mkdir()
    if port and list_jobs:
        state = folder / "state"
        state.mkdir()
        profile = state / "machine.yaml"
        content = f"version: {profile_version}\ngeneration: v1\ntransport: serial\nendpoint: {port}\n"
        if case == "profile-usb-mismatch":
            content += 'usb_serial: "expected-physical-device"\n'
        if case in ("profile-axes", "profile-endstops"):
            content += 'axes: "XYZ"\n'
        if case == "profile-endstops":
            content += "observe_endstops: true\n"
        if case == "profile-fifo":
            os.mkfifo(profile)
        elif case == "profile-symlink":
            (state / "linked.yaml").write_text(content)
            profile.symlink_to("linked.yaml")
        else:
            profile.write_text(content)
    elif port:
        env.update(SC_MACHINE_SERIAL=port, SC_MACHINE_GENERATION="v1")
    command = [app, "--sd", folder, folder / "state", folder, "400", "240",
               "--theme", theme, "--wait", "5000" if case == "program-refresh" else "2400"]
    if list_jobs or refresh_case or profile_document is not None:
        command.extend(["--tap", "150,70", "--wait", "profile-save" if profile_document is not None else "1500"])
    if case == "profile-job-percent":
        command.extend(["--wait", "3000", "--wait", "5000"])
    if apply_profile:
        command.extend(["--tap", "150,130", "--wait", "3500"])
    try:
        with concurrent.futures.ThreadPoolExecutor(max_workers=1) as pool:
            staging = pool.submit(stage_after_start, folder, library) if case == "program-refresh" else None
            result = subprocess.run(command, env=env, capture_output=True, text=True, timeout=90)
            if staging:
                staging.result()
    finally:
        # The dispatcher hashes every output as a regular file.
        if case in ("profile-fifo", "profile-symlink"):
            profile.unlink()
    if result.returncode:
        raise RuntimeError(f"{case} exited {result.returncode}\n{result.stdout}\n{result.stderr}")
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith("{")]
    if not frames or any(frame["failed_reads"] or frame["missing_assets"] for frame in frames):
        raise AssertionError(f"{case} did not render cleanly: {result.stdout}\n{result.stderr}")
    return [(folder / frame["file"]).read_bytes() for frame in frames]


def controller(master, stop, requests, request_times, firmware_name, firmware_version=b"replay", *,
               playing=False, expire_progress=False, probe_signal=None):
    buffered = b""
    started = time.monotonic()
    while not stop.is_set():
        readable, _, _ = select.select([master], [], [], 0.05)
        if not readable:
            continue
        incoming = os.read(master, 4096)
        buffered += incoming
        while b"\n" in buffered:
            command, buffered = buffered.split(b"\n", 1)
            command = command.rstrip(b"\r")
            requests.append(command)
            request_times.append(time.monotonic())
            if command == b"M115":
                response = (b"FIRMWARE_NAME:" + firmware_name + b", FIRMWARE_VERSION:" +
                            firmware_version + b", PROTOCOL_VERSION:1.0\nok\n")
            elif command == b"M119":
                probe = b""
                contact = probe_signal() if callable(probe_signal) else probe_signal
                if contact is not None:
                    marker = b" (Probe)PB10!^:%d" if firmware_name == b"Smoothieware2" else b" Probe: %d"
                    probe = marker % contact
                response = b"X_min:0 X_max:1 pins- (X)0" + probe + b"\nok\n"
            elif command == b"G28.6":
                response = b"X:1 Y:0 Z:0\nok\n"
            elif command == b"M105":
                response = b"ok T:21.5 /0 @0\n"
            elif command.startswith(b"M27"):
                response = b"SD printing byte 25/100\nok\n" if playing else b"Not SD printing\nok\n"
            elif command == b"progress":
                response = (b"file: /sd/part.gcode, 25 % complete, elapsed time: 00:01:02, est time: 00:03:00\nok\n"
                            if playing else b"Not currently playing\nok\n")
            elif command == b"$G":
                response = b"[GC:G0 G54 G17 G21 G90 G94 M5 M9 T0 F0 S0]\nok\n"
            elif command == b"get status" and firmware_name == b"Smoothieware2":
                response = b"Idle|WPos:1,2,3|MPos:3,4,5\nok\n"
            elif command in {b"get status", b"?"}:
                response = b"<Idle|WPos:1,2,3|MPos:3,4,5>\n"
            elif command == b"M20":
                response = b"Begin file list\npart.gcode\nEnd file list\nok\n"
            else:
                response = b"ok\n"
            if expire_progress and (command.startswith(b"M27") or command == b"progress"):
                # Keep command acknowledgements and other telemetry live.
                if 3 <= time.monotonic() - started < 9:
                    response = b"ok\n"
            os.write(master, response)


def capture_with_controller(args, case, binding, list_jobs=False, profile_version=1):
    master, slave = pty.openpty()
    stop = threading.Event()
    requests = []
    request_times = []
    firmware_name = b"Smoothieware2" if case == "wrong-firmware" else b"Smoothieware"
    thread = threading.Thread(target=controller, args=(master, stop, requests, request_times, firmware_name),
                              kwargs={"playing": case in {"profile-job-time", "profile-job-percent"},
                                      "expire_progress": case == "profile-job-percent"})
    thread.start()
    try:
        frames = capture(args.app, args.theme, args.workspace, case, binding,
                         os.ttyname(slave), list_jobs, profile_version)
    finally:
        stop.set()
        thread.join()
        os.close(master)
        os.close(slave)
    if case == "wrong-firmware":
        for attempt, (previous, current) in enumerate(zip(request_times, request_times[1:])):
            minimum = min(2 ** attempt, 15) - 0.1
            if current - previous < minimum:
                raise AssertionError(f"firmware verification retried after {current - previous:.3f}s, expected at least {minimum:.1f}s")
    return frames, requests


def check_job_percent(args):
    def binding(expression):
        return f"      bindings:\n        text: '{expression}'\n"

    guarded = binding(
        '(machine.job.percent.validity ?? "unknown") == "known" ? '
        'concat(text(machine.job.percent.value ?? "—"), " %") : "—"'
    )
    frames, requests = capture_with_controller(args, "profile-job-percent", guarded, list_jobs=True)
    fresh = capture(args.app, args.theme, args.workspace, "profile-job-percent-fresh",
                    binding('"25 %"'), list_jobs=True)[-1]
    stale = capture(args.app, args.theme, args.workspace, "profile-job-percent-stale",
                    binding('"—"'), list_jobs=True)[-1]
    if frames[-3:] != [fresh, stale, fresh] or not any(request.startswith(b"M27") for request in requests):
        raise AssertionError(f"Playback percentage did not expire and recover: {requests!r}")
    print(json.dumps({"type": "result", "test": "playback percentage expires and recovers in rendered frames"}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=pathlib.Path)
    parser.add_argument("theme", type=pathlib.Path)
    parser.add_argument("workspace", type=pathlib.Path)
    args = parser.parse_args()
    binding = (
        "      bindings:\n"
        "        text: '(machine.temperatures.T.value ?? 0) == 21.5 && "
        'live.controller_profile.transport == "Serial" && '
        'live.controller_profile.generation == "v1" && '
        'contains(live.controller_profile.endpoint, "/dev/pts/") && '
        'live.controller_identity.status == "verified" && '
        'live.controller_identity.device_binding == "endpoint_only" && '
        'live.controller_identity.firmware_version == "replay" ? '
        '"Temperature received" : "Awaiting controller"\'\n'
    )
    actual, requests = capture_with_controller(args, "actual", binding)

    baseline = capture(args.app, args.theme, args.workspace, "baseline", binding)
    expected = capture(args.app, args.theme, args.workspace, "expected", "")
    if not requests or requests[0] != b"M115" or b"M105" not in requests or not set(requests) <= POLL_REQUESTS:
        raise AssertionError(f"unexpected controller transcript: {requests!r}")
    if actual[0] != baseline[-1] or actual[-1] == baseline[-1] or actual[-1] != expected[-1]:
        raise AssertionError("controller telemetry did not produce the expected rendered screen")
    print(json.dumps({"type": "result", "test": "production app temperature replay",
                      "wire_requests": len(requests), "frames": len(actual)}))
    rejected, requests = capture_with_controller(args, "wrong-firmware", binding)
    if not requests or set(requests) != {b"M115"} or rejected[-1] == expected[-1]:
        raise AssertionError(f"mismatched firmware entered the telemetry session: {requests!r}")
    print(json.dumps({"type": "result", "test": "production app rejects wrong firmware",
                      "wire_requests": len(requests)}))
    request_error_binding = (
        "      bindings:\n"
        "        text: 'live.machine_request_result.delivery == \"not_sent\" && "
        'live.machine_request_result.code == "machine_not_configured" ? '
        'live.machine_request_result.message : "Awaiting controller"\'\n'
    )
    rejected = capture(args.app, args.theme, args.workspace, "request-unconfigured",
                       request_error_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace, "request-unconfigured-expected",
                       "", list_jobs=True)
    if rejected[-1] == rejected[0] or rejected[-1] != expected[-1]:
        raise AssertionError("unconfigured request did not render the expected failure")
    print(json.dumps({"type": "result", "test": "production app displays requests rejected before transmission"}))

    denied_binding = (
        "      bindings:\n"
        "        text: 'live.machine_request_result.code == \"permission_denied\" && "
        'live.machine_request_result.delivery == "not_sent" ? '
        'live.machine_request_result.message : "Awaiting controller"\'\n'
    )
    denied, requests = capture_with_controller(args, "read-only-command", denied_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace, "read-only-command-expected", "", list_jobs=True)
    if (denied[-1] == denied[0] or denied[-1] != expected[-1] or
            not requests or requests[0] != b"M115" or b"M105" not in requests or
            not set(requests) <= POLL_REQUESTS):
        raise AssertionError(f"Read-only command was not denied before transmission: {requests!r}")
    print(json.dumps({"type": "result", "test": "production app denies machine mutations under the read-only grant"}))

    jobs_binding = (
        "      bindings:\n"
        "        text: 'machine.job_listing.complete == true && "
        '(len(machine.job_listing.entries) ?? 0) == 1 && '
        'at(machine.job_listing.items, 0).key == "/sd/part.gcode" && '
        'at(machine.job_listing.selectable, "/sd/part.gcode") == true && '
        'live.machine_request_result.ok == true && '
        'live.machine_request_result.delivery == "acknowledged" ? '
        '"Controller file received" : "Awaiting controller"\'\n'
    )
    jobs, requests = capture_with_controller(args, "jobs-actual", jobs_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace, "jobs-expected", "", list_jobs=True)
    if requests.count(b"M20") != 1:
        raise AssertionError(f"file-list tap did not send exactly one request: {requests!r}")
    if not set(requests) <= POLL_REQUESTS | {b"M20"}:
        raise AssertionError(f"unexpected command during file listing: {requests!r}")
    if jobs[-1] == jobs[0]:
        raise AssertionError("file listing left the initial frame unchanged")
    if jobs[-1] != expected[-1]:
        raise AssertionError("file listing did not match the reference frame after the same tap")
    print(json.dumps({"type": "result", "test": "production app file-list tap",
                      "wire_requests": len(requests), "frames": len(jobs)}))
    future_profile, requests = capture_with_controller(
        args, "future-profile", jobs_binding, list_jobs=True, profile_version=2)
    if requests:
        raise AssertionError(f"future profile did not fail closed: {requests!r}")
    saved_profile = args.workspace / "future-profile/state/machine.yaml"
    if not saved_profile.read_text().startswith("version: 2\n"):
        raise AssertionError("production app replaced the future profile")
    print(json.dumps({"type": "result", "test": "production app rejects future profiles",
                      "wire_requests": len(requests)}))
    for case in ("profile-fifo", "profile-symlink"):
        rejected, requests = capture_with_controller(args, case, jobs_binding, list_jobs=True)
        if requests or rejected[-1] != future_profile[-1]:
            raise AssertionError(f"{case} did not fail closed: {requests!r}")
        print(json.dumps({"type": "result", "test": case, "wire_requests": len(requests)}))

    status_binding = (
        "      bindings:\n"
        "        text: 'machine.connection_state == \"error\" && "
        'live.controller_identity.status == "unavailable" && '
        'live.controller_identity.error == "invalid_machine_profile" && '
        'live.controller_profile_error == "Unsupported controller profile version" ? '
        '"Profile rejected" : "Awaiting controller"\'\n'
    )
    rejected, requests = capture_with_controller(
        args, "profile-status", status_binding, list_jobs=True, profile_version=2)
    missing = capture(args.app, args.theme, args.workspace,
                      "profile-missing", status_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace,
                       "profile-error-expected", "", list_jobs=True)
    if requests or rejected[-1] == missing[-1] or rejected[-1] != expected[-1]:
        raise AssertionError(f"rejected profile did not publish a connection error: {requests!r}")
    print(json.dumps({"type": "result", "test": "production app publishes profile error",
                      "wire_requests": len(requests)}))

    usb_binding = (
        "      bindings:\n"
        "        text: 'live.controller_identity.status == \"rejected\" && "
        'live.controller_identity.error == "controller_identity_mismatch" ? '
        '"USB serial mismatch" : "Awaiting controller"\'\n'
    )
    rejected, requests = capture_with_controller(args, "profile-usb-mismatch", usb_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace, "profile-usb-mismatch-expected", "", list_jobs=True)
    if requests or rejected[-1] != expected[-1]:
        raise AssertionError(f"USB identity mismatch did not fail before wire access: {requests!r}")
    print(json.dumps({"type": "result", "test": "production app rejects a mismatched USB identity before wire access"}))

    axes_binding = (
        "      bindings:\n"
        "        text: '(machine.work_axes.x.value ?? -1) == 1 && "
        '(machine.machine_axes.x.value ?? -1) == 3 ? '
        '"Work X 1, machine X 3" : "Awaiting controller"\'\n'
    )
    axes, requests = capture_with_controller(args, "profile-axes", axes_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace, "profile-axes-expected", "", list_jobs=True)
    if axes[-1] != expected[-1]:
        raise AssertionError(f"Configured axes did not display separate work and machine coordinates: {requests!r}")
    print(json.dumps({"type": "result", "test": "production app renders configured work and machine axes"}))

    time_binding = (
        "      bindings:\n"
        "        text: '(machine.job.elapsed_s.value ?? -1) == 62 && "
        '(machine.job.remaining_s.value ?? -1) == 180 ? '
        '"Elapsed 62, remaining 180" : "Awaiting controller"\'\n'
    )
    observed, requests = capture_with_controller(args, "profile-job-time", time_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace, "profile-job-time-expected", "", list_jobs=True)
    if observed[-1] != expected[-1] or b"progress" not in requests or not set(requests) <= POLL_REQUESTS | {b"M20"}:
        raise AssertionError(f"Configured job timing did not render from read-only queries: {requests!r}")
    print(json.dumps({"type": "result", "test": "production app renders controller-reported playback time"}))
    check_job_percent(args)

    endstops_binding = (
        "      bindings:\n"
        "        text: '(machine.homed.x ?? \"\") == \"known_homed\" ? "
        'concat("Min ", at(machine.endstops, concat("X", "_min")) ?? "—", '
        '" · Max ", at(machine.endstops, concat("X", "_max")) ?? "—") '
        ': "Awaiting controller"\'\n'
    )
    observed, requests = capture_with_controller(args, "profile-endstops", endstops_binding, list_jobs=True)
    expected = capture(args.app, args.theme, args.workspace, "profile-endstops-expected", "", list_jobs=True)
    read_only = {b"G28.6", b"M119"}
    if observed[-1] != expected[-1] or not read_only <= set(requests) <= POLL_REQUESTS | read_only | {b"M20"}:
        raise AssertionError(f"Configured endstop observations did not render: {requests!r}")
    print(json.dumps({"type": "result", "test": "production app observes homing and endstop reports"}))

    form = "v1\nserial\n/dev/ttyFixture\n\n\nXYZ\noff"
    profile = 'version: 1\ngeneration: "v1"\ntransport: "serial"\nendpoint: "/dev/ttyFixture"\naxes: "XYZ"\n'
    future = profile.replace("version: 1", "version: 2")
    invalid = form.replace("/dev/ttyFixture", "invalid")
    pause_form = form.replace("\n\n\nXYZ", "\n\nfixture-usb\nXYZ") + "\non"
    pause_profile = profile.replace('axes: "XYZ"', 'usb_serial: "fixture-usb"\naxes: "XYZ"')
    installation_id = "626f1b82d25d354c2080f7ca681e0855"
    network_form = f"v2\nhttp\nhttp://127.0.0.1:1\n\n\nXYZ\noff\noff\n{installation_id}"
    network_profile = ('version: 1\ngeneration: "v2"\ntransport: "http"\n'
                       f'endpoint: "http://127.0.0.1:1"\ninstallation_id: "{installation_id}"\naxes: "XYZ"\n')
    for case, candidate, original, expected in (
        ("profile-save-installation", network_form, profile, network_profile),
        ("profile-save-installation-invalid", network_form[:-1] + "Z", network_profile, network_profile),
        ("profile-save-installation-serial", form + "\noff\n" + installation_id, profile, profile),
        ("profile-save", form, None, profile),
        ("profile-save-invalid", invalid, profile, profile),
        ("profile-save-duplicate-axes", form.replace("XYZ", "XX"), profile, profile),
        ("profile-save-endstops", form.removesuffix("off") + "on", profile,
         profile + "observe_endstops: true\n"),
        ("profile-save-endstops-without-axes", form.replace("XYZ\noff", "\non"), profile, profile),
        ("profile-save-future", form, future, future),
        ("profile-save-pause", pause_form, profile, pause_profile + "allow_job_pause: true\n"),
        ("profile-save-pause-no-usb", form + "\non", profile, profile),
        ("profile-save-pause-v2", pause_form.replace("v1", "v2"), profile, profile),
        ("profile-save-pause-off", pause_form.removesuffix("on") + "off",
         pause_profile + "allow_job_pause: true\n", pause_profile),
    ):
        capture(args.app, args.theme, args.workspace, case, "",
                profile_document=candidate, existing_profile=original)
        state = args.workspace / case / "state"
        if (state / "machine.yaml").read_text() != expected or list(state.glob(".machine-profile-*")):
            raise AssertionError(f"{case} did not leave the expected controller profile")
    print(json.dumps({"type": "result", "test": "production app saves only valid controller profiles"}))

    saved_network = (args.workspace / "profile-save-installation" / "state" / "machine.yaml").read_text()
    readback = (
        "      bindings:\n"
        f"        text: 'live.controller_profile.installation_id == \"{installation_id}\" ? "
        '"Installation ID restored" : "Awaiting controller"\'\n'
    )
    restored = capture(args.app, args.theme, args.workspace, "profile-installation-readback", readback,
                       existing_profile=saved_network)
    expected = capture(args.app, args.theme, args.workspace, "profile-installation-expected",
                       '      bindings: {text: \'"Installation ID restored"\'}\n')
    if restored[-1] != expected[-1]:
        raise AssertionError("Saved Smoothieware V2 installation ID did not render after reload")
    print(json.dumps({"type": "result", "test": "production app reloads the saved network installation ID"}))

    first_master, first_slave = pty.openpty()
    second_master, second_slave = pty.openpty()
    first_requests, second_requests, first_times, second_times = [], [], [], []
    stop = threading.Event()
    peers = [
        threading.Thread(target=controller, args=(first_master, stop, first_requests, first_times, b"Smoothieware", b"initial")),
        threading.Thread(target=controller, args=(second_master, stop, second_requests, second_times, b"Smoothieware", b"replacement")),
    ]
    for peer in peers:
        peer.start()
    try:
        switch_binding = (
            "      bindings:\n"
            "        text: 'live.controller_profile_save.message ?? "
            'live.controller_identity.firmware_version ?? "Awaiting controller"\'\n'
        )
        switch_frames = capture(args.app, args.theme, args.workspace, "profile-switch", switch_binding,
                                profile_document=form.replace("/dev/ttyFixture", os.ttyname(second_slave)),
                                existing_profile=profile.replace("/dev/ttyFixture", os.ttyname(first_slave)),
                                apply_profile=True)
        saved_profile = args.workspace / "profile-switch" / "state" / "machine.yaml"
        if saved_profile.read_text() != profile.replace("/dev/ttyFixture", os.ttyname(second_slave)):
            raise AssertionError("The replacement controller profile was not saved")
        if switch_frames[3] == switch_frames[2]:
            raise AssertionError("The app did not show the saved profile before Connect: "
                                 f"{first_requests!r} -> {second_requests!r}")
    finally:
        stop.set()
        for peer in peers:
            peer.join()
        for fd in (first_master, first_slave, second_master, second_slave):
            os.close(fd)
    if (not first_requests or first_requests[0] != b"M115" or not second_requests or
            second_requests[0] != b"M115" or first_times[-1] >= second_times[0] or
            not set(first_requests + second_requests) <= POLL_REQUESTS):
        raise AssertionError(f"Unexpected controller switch transcript: {first_requests!r} -> {second_requests!r}")
    if b"M105" not in second_requests:
        raise AssertionError("Replacement controller did not receive telemetry requests after verification")
    print(json.dumps({"type": "result", "test": "production app switches controller profiles",
                      "old_requests": len(first_requests), "new_requests": len(second_requests)}))

    library_binding = (
        "      bindings:\n"
        "        text: 'live.program_library.available == true && "
        'len(live.program_library.entries) == 1 && '
        'at(live.program_library.bytes_by_name, "part.NC") == 4 ? '
        '"Local program available" : "Awaiting controller"\'\n'
    )
    library = capture(args.app, args.theme, args.workspace, "program-library", library_binding)
    expected = capture(args.app, args.theme, args.workspace, "program-library-expected", "")
    if library[-1] != expected[-1]:
        raise AssertionError("local program library did not match the reference frame")
    print(json.dumps({"type": "result", "test": "production app publishes staged programs"}))
    refreshed = capture(args.app, args.theme, args.workspace, "program-refresh", library_binding)
    refresh_reference = capture(args.app, args.theme, args.workspace, "program-refresh-expected", "")
    if refreshed[0] == refresh_reference[0]:
        raise AssertionError("refresh replay displayed a file before the fixture staged it")
    if refreshed[-1] != refresh_reference[-1]:
        hashes = lambda frames: [hashlib.sha256(frame).hexdigest()[:12] for frame in frames]
        raise AssertionError(f"program refresh rendered different frames: actual {hashes(refreshed)}, "
                             f"reference {hashes(refresh_reference)}")
    print(json.dumps({"type": "result", "test": "production app refreshes staged programs"}))


if __name__ == "__main__":
    main()
