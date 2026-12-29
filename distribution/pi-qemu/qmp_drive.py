#!/usr/bin/env python3
"""Headless driver for run.sh --test: boots (already started), screenshots, clicks the Print button, screenshots again.
Usage: qmp_drive.py SOCKET OUTDIR WIDTH HEIGHT. Prints one JSON line per step; exit 0 only when the click changed the screen."""
import json, os, socket, sys, time, hashlib
import csv
import re
import subprocess
from semantic_frames import valid_startup_replay, valid_desktop_return, PACK_STEPS, pack_control, PLUGIN_STEPS, valid_boot_id, plugin_control, valid_zone_replay, orientation_control, disabled_cancellation, frame_text, reviewed_publication, panel_matches_image, selected_boot, storage_capacity, visible_control

sock_path, outdir, W, H = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
s = None
for _ in range(100):
    candidate = socket.socket(socket.AF_UNIX)
    candidate.settimeout(10)
    try:
        candidate.connect(sock_path)
    except OSError:
        candidate.close()
        time.sleep(0.2)
    else:
        s = candidate
        break
if s is None:
    print(json.dumps({"type": "error", "message": "QMP socket never appeared"})); sys.exit(2)
s.settimeout(90)
f = s.makefile("rw")
try:
    greeting = f.readline()
except TimeoutError:
    sys.exit(json.dumps({"type": "error", "message": "QEMU did not send its QMP greeting within 90 seconds"}))
if not greeting:
    sys.exit(json.dumps({"type": "error", "message": "QEMU closed QMP before its greeting"}))
s.settimeout(10)

pending_events = []

def qmp(cmd, *, allow_error=False, timeout=10, **args):
    s.settimeout(timeout)
    f.write(json.dumps({"execute": cmd, "arguments": args}) + "\n"); f.flush()
    while True:
        try:
            line = f.readline()
        except TimeoutError as error:
            raise RuntimeError(f"QMP {cmd} timed out after {timeout} seconds") from error
        if not line:
            raise RuntimeError(f"QEMU closed QMP during {cmd}")
        response = json.loads(line)
        if "event" in response:
            pending_events.append(response)
            continue
        if "error" in response and not allow_error:
            raise RuntimeError(f"QMP {cmd} failed: {response['error']}")
        if "return" in response or "error" in response:
            return response

def wait_device_deleted(device, timeout=120):
    deadline = time.monotonic() + timeout
    while True:
        for index, event in enumerate(pending_events):
            if event.get("event") == "DEVICE_DELETED" and event.get("data", {}).get("device") == device:
                pending_events.pop(index)
                return
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise RuntimeError(f"QMP did not confirm removal of {device} within {timeout} seconds")
        s.settimeout(remaining)
        try:
            line = f.readline()
        except TimeoutError as error:
            raise RuntimeError(f"QMP did not confirm removal of {device} within {timeout} seconds") from error
        if not line:
            raise RuntimeError(f"QEMU closed QMP while removing {device}")
        response = json.loads(line)
        if "event" not in response:
            raise RuntimeError(f"Unexpected QMP response while removing {device}: {response}")
        pending_events.append(response)
qmp("qmp_capabilities")
def shot(name):
    path = os.path.abspath(f"{outdir}/{name}.png")
    r = qmp("screendump", allow_error=True, timeout=90, filename=path, format="png")
    if "error" in r:
        return path, "", 0, r
    time.sleep(0.5)
    data = open(path, "rb").read() if os.path.exists(path) else b""
    return path, hashlib.sha256(data).hexdigest()[:12], len(data), r
def click(x, y, hold_seconds=0.15):
    ax, ay = int(x / W * 32767), int(y / H * 32767)
    pos = [{"type": "abs", "data": {"axis": "x", "value": ax}}, {"type": "abs", "data": {"axis": "y", "value": ay}}]
    qmp("input-send-event", events=pos); time.sleep(0.2)
    qmp("input-send-event", events=[{"type": "btn", "data": {"down": True, "button": "left"}}]); time.sleep(hold_seconds)
    qmp("input-send-event", events=[{"type": "btn", "data": {"down": False, "button": "left"}}])
def key(qcode):
    for down in (True, False):
        qmp("input-send-event", events=[{"type": "key", "data": {"down": down, "key": {"type": "qcode", "data": qcode}}}]); time.sleep(0.12)
def recognize_capture(path, output_format=None):
    command = ["tesseract", path, "stdout", "--psm", "11"]
    if output_format:
        command.append(output_format)
    try:
        capture = subprocess.run(
            command,
            capture_output=True, text=True, timeout=15, check=True,
        )
    except FileNotFoundError:
        sys.exit("This visual test requires Tesseract on the QEMU host")
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
        sys.exit(f"Could not read the emulator capture: {error}")
    return capture.stdout

def capture_text(path):
    return " ".join(recognize_capture(path).casefold().split())

def click_capture_label(path, label, *, match_word=False, match_suffix=False, hold_seconds=0.03):
    lines = {}
    for word in csv.DictReader(recognize_capture(path, "tsv").splitlines(), delimiter="\t"):
        if word["level"] != "5" or not word["text"].strip():
            continue
        line = tuple(word[field] for field in ("page_num", "block_num", "par_num", "line_num"))
        lines.setdefault(line, []).append(word)
    candidates = ([word] for words in lines.values() for word in words) if match_word else lines.values()
    expected = label.casefold()
    matches = []
    for words in candidates:
        actual = " ".join(word["text"].casefold() for word in words)
        if actual == expected or (match_suffix and actual.endswith(expected)):
            matches.append(words)
    if len(matches) != 1:
        sys.exit(f"Expected one visible {label!r} control in the capture, found {len(matches)}. "
                 f"Recognized text: {capture_text(path)!r}")
    boxes = [tuple(int(word[field]) for field in ("left", "top", "width", "height"))
             for word in matches[0]]
    x = (min(left for left, _, _, _ in boxes) + max(left + width for left, _, width, _ in boxes)) / 2
    y = (min(top for _, top, _, _ in boxes) + max(top + height for _, top, _, height in boxes)) / 2
    click(x, y, hold_seconds=hold_seconds)

def wait_for_capture_text(name, expected, read_text=capture_text):
    deadline = time.monotonic() + 45
    visible_text = ""
    while time.monotonic() < deadline:
        path, _, size, _ = shot(name)
        if size:
            visible_text = read_text(path)
            if expected.casefold() in visible_text:
                return path
        time.sleep(2)
    sys.exit(f"Expected {expected!r} in {name}. Read: {visible_text!r}")

def wheel(x, y, direction, count=1):   # direction "wheel-up" | "wheel-down" at the pointer position
    ax, ay = int(x / W * 32767), int(y / H * 32767)
    qmp("input-send-event", events=[{"type": "abs", "data": {"axis": "x", "value": ax}}, {"type": "abs", "data": {"axis": "y", "value": ay}}]); time.sleep(0.2)
    for _ in range(count):
        for down in (True, False):
            qmp("input-send-event", events=[{"type": "btn", "data": {"down": down, "button": direction}}]); time.sleep(0.1)
guest_scenario = os.environ.get("SC_QEMU_TEST_SCENARIO")
if guest_scenario in {"program-intake", "desktop-return", "audio", "arm-checks"}:
    suite = f"pi-packaged-{guest_scenario}"
    marker = f'{{"type":"result","suite":"{suite}","status":"passed"}}'.encode()
    failure = f'{{"type":"result","suite":"{suite}","status":"failed"}}'.encode()
    phase_marker = f"{suite} phase: ".encode()
    deadline = time.monotonic() + 900
    phase = "guest suite had not reached its first checkpoint"
    removed_usb = reinserted_usb = False
    usb_import = None
    while time.monotonic() < deadline:
        arm_checks = set()
        desktop_steps = []
        with open(f"{outdir}/console.log", "rb") as console:
            for line in console:
                if guest_scenario == "program-intake" and b"SC_USB_IMPORT " in line:
                    usb_import = line.rsplit(b"SC_USB_IMPORT ", 1)[1].strip().decode("ascii")
                if guest_scenario == "arm-checks" and b"SC_ARM_PASSED " in line:
                    passed = line.rsplit(b"SC_ARM_PASSED ", 1)[1].strip().decode("ascii")
                    if passed in arm_checks:
                        sys.exit(f"Duplicate Arm guest result: {passed}")
                    arm_checks.add(passed)
                if guest_scenario == "desktop-return" and b"SC_DESKTOP_PASSED " in line:
                    desktop_steps.append(line.rsplit(b"SC_DESKTOP_PASSED ", 1)[1].strip().decode("ascii"))
                if phase_marker in line:
                    phase = line.split(phase_marker, 1)[1].decode(errors="replace").strip()
                    if phase == "request virtual USB removal" and not removed_usb:
                        qmp("device_del", id="sc_usb_media")
                        removed_usb = True
                    if phase == "request virtual USB reinsertion" and removed_usb and not reinserted_usb:
                        qmp("device_add", driver="usb-storage", id="sc_usb_reinserted",
                            bus="sc_usb.0", drive="sc_usb_disk")
                        reinserted_usb = True
                if marker in line:
                    if guest_scenario == "program-intake" and os.environ.get("SC_PI_INTAKE_USB_FIXTURE") in {"1", "exfat"}:
                        if not removed_usb or not reinserted_usb:
                            sys.exit("Intake finished without removing and reinserting the USB fixture")
                        filesystem = "exfat" if os.environ["SC_PI_INTAKE_USB_FIXTURE"] == "exfat" else "vfat"
                        digest = hashlib.sha256(b"G21\nG90\nG0 X1\n").hexdigest()
                        if usb_import != f"{filesystem} {digest}":
                            sys.exit("Missing verified USB import after reinsertion")
                        with open(f"{outdir}/usb-intake.json", "x") as result:
                            json.dump({"type": "result", "filesystem": filesystem, "program_sha256": digest,
                                       "removed": removed_usb, "reinserted": reinserted_usb}, result)
                    if guest_scenario == "desktop-return":
                        factory = os.environ.get("SC_PI_DESKTOP_FACTORY_SHA256")
                        fixture = os.environ.get("SC_QEMU_DISK_SHA256")
                        report = dict(type="result", test=guest_scenario, steps=desktop_steps,
                                      disk_sha256=factory, fixture_sha256=fixture)
                        if not valid_desktop_return(report, factory, fixture):
                            sys.exit("Incomplete desktop handoff or missing disk identity")
                        with open(f"{outdir}/desktop-return.json", "x") as result:
                            json.dump(report, result)
                    if guest_scenario == "arm-checks":
                        expected = {"read_only_machine_access_test", "display_input_test", "serial_transport_test", "pi_favorites_test", "pi_pack_install_test",
                                    "pi_settings_record_test", "pi_program_record_test",
                                    "network_transport_test", "program_intake", "packaged_audio",
                                    "pi_settings_persistence_replay", "pi_recovery_setup_replay", "pi_catalogue_replay", "pi_probe_panel_replay"}
                        if arm_checks != expected:
                            sys.exit(f"Unexpected Arm results: {sorted(arm_checks)}")
                        with open(f"{outdir}/arm-checks.json", "x") as result:
                            json.dump({"type": "result", "passed": sorted(arm_checks)}, result)
                    print(marker.decode(), flush=True)
                    sys.exit(0)
                if failure in line:
                    sys.exit(f"{suite} failed in the guest during {phase}")
        time.sleep(2)
    sys.exit(f"{suite} timed out in the guest during {phase}")
# wait for the UI: the screen stops being blank/boot text. Poll screenshots until two consecutive ones are identical and large.
deadline = time.monotonic() + float(os.environ.get("SC_QEMU_BOOT_TIMEOUT", "600")); prev = None; first = None
while time.monotonic() < deadline:
    path, digest, size, _ = shot("boot-poll")
    if size > 4000 and digest == prev:
        first = digest; break
    prev = digest; time.sleep(5)
os.replace(f"{outdir}/boot-poll.png", f"{outdir}/before.png") if os.path.exists(f"{outdir}/boot-poll.png") else None
if first is None:
    failures = []
    with open(f"{outdir}/console.log", errors="replace") as console:
        for line in console:
            if "Timed out waiting for device" in line or "Dependency failed for data.mount" in line:
                failures.append(line.strip()[:240])
                failures = failures[-4:]
    print(json.dumps({"type":"error", "step":"guest_boot", "scenario":os.environ.get("SC_QEMU_TEST_SCENARIO"),
                      "message":"No stable display before the boot deadline", "device_errors":failures}), flush=True)
    sys.exit(3)
print(json.dumps({"type": "step", "step": "booted", "stable_screen": first, "seconds_left": int(deadline - time.monotonic())}), flush=True)
before_size = os.path.getsize(f"{outdir}/before.png")
scenario = os.environ.get("SC_QEMU_TEST_SCENARIO")
def semantic_frame(screen, node_id=None, text=None, timeout=60, offset=0, fail_on_timeout=True, previous_boot=None, accept=None):
    deadline = time.monotonic() + timeout
    screen_hex = screen.encode().hex()
    node_hex = node_id.encode().hex() if node_id else None
    last = None
    while time.monotonic() < deadline:
        with open(f"{outdir}/console.log", "r", errors="replace") as console:
            console.seek(offset)
            for line in console:
                marker = line.find("SC_TEST_FRAME ")
                if marker >= 0:
                    try:
                        last = json.loads(line[marker + len("SC_TEST_FRAME "):])
                    except json.JSONDecodeError:
                        continue
        if isinstance(last, dict) and last.get("screen") == screen_hex and last.get("truncated") is False and isinstance(last.get("nodes"), list):
            if previous_boot and (not last.get("boot") or last["boot"] == previous_boot):
                time.sleep(1)
                continue
            nodes = [node for node in last["nodes"] if isinstance(node, dict) and node.get("id") == node_hex] if node_id else []
            if (accept is None or accept(last)) and (not node_id or (len(nodes) == 1 and (text is None or bytes.fromhex(nodes[0]["text"]).decode() == text))):
                return last
        time.sleep(1)
    if fail_on_timeout:
        sys.exit(f"Semantic frame unavailable for screen {screen!r}, control {node_id!r}; last frame: {last!r}")
    return None

def tap_control(screen, node_id, kind='button'):
    deadline = time.monotonic() + 60
    frame = None
    while time.monotonic() < deadline:
        frame = semantic_frame(screen, node_id)
        position = visible_control(frame, screen, node_id, W, H, kind=kind)
        if position is not None:
            click(*position, hold_seconds=0.03)
            return
        time.sleep(0.5)
    sys.exit(f"Control {node_id!r} did not become an enabled {kind} on {screen!r}; last frame: {frame!r}")

def expect_entry(offset, state, field):
    marker = f"SC_TEST_ENTRY {state}".encode()
    deadline = time.monotonic() + 45
    with open(f"{outdir}/console.log", "rb") as console:
        console.seek(offset)
        tail = b""
        while time.monotonic() < deadline:
            chunk = console.read(65536)
            if not chunk:
                time.sleep(0.25)
                continue
            if marker in tail + chunk:
                return
            tail = (tail + chunk)[-len(marker):]
    sys.exit(f"Editor for {field} did not report {state}")

def reveal_and_tap(page, control, kind="button", *, after=0, upward=False):
    current = semantic_frame(page, offset=after)
    for attempt in range(33):
        position = visible_control(current, page, control, W, H, kind=kind)
        if position:
            offset = os.path.getsize(f"{outdir}/console.log")
            click(*position, hold_seconds=0.05)
            if kind == "editable":
                expect_entry(offset, "open", control)
            return offset
        if attempt == 32:
            break
        before_scroll = os.path.getsize(f"{outdir}/console.log")
        wheel(W / 2, H / 2, "wheel-up" if upward else "wheel-down", 1)
        updated = semantic_frame(page, offset=before_scroll, timeout=5, fail_on_timeout=False)
        current = updated if updated is not None else semantic_frame(page, offset=after)
    visible = [bytes.fromhex(n["id"]).decode(errors="replace") for n in current["nodes"]]
    sys.exit(f"Could not reveal {control} on {page} after {attempt + 1} checks, visible={visible!r}")

def disconnect_profile(boot, offset):
    page = "pi-controller-profile"
    offset = reveal_and_tap(page, "profile_disconnect", after=offset)
    semantic_frame(page, "profile_review_warning", offset=offset)
    time.sleep(1.2)
    offset = reveal_and_tap(page, "profile_confirm_disconnect", after=offset)
    disconnected = semantic_frame(page, "profile_connect", offset=offset)
    if disconnected.get("boot") != boot:
        sys.exit("Controller disconnected across an unexpected reboot")
    return offset


def check_orientation_preview():
    page = "pi-orientation"
    entered = reveal_and_tap("shared-display-settings", "pi_display_orientation")
    initial = semantic_frame(page, "pi_orientation_title", "Display and touch · 0°", offset=entered)
    boot = initial.get("boot")

    def tap(frame, control, degrees):
        position = orientation_control(frame, control, W, H, boot, degrees)
        if position is None:
            sys.exit(f"Missing {control} at {degrees} degrees in the expected guest")
        offset = os.path.getsize(f"{outdir}/console.log")
        click(*position)
        return offset

    started = tap(initial, "pi_orientation_preview", 0)
    preview = semantic_frame(page, "pi_orientation_cancel", offset=started)
    shot("pi-orientation-preview")
    offset = tap(preview, "pi_orientation_cancel", 180)
    restored = semantic_frame(page, "pi_orientation_status", "Reverted by operator.", offset=offset)
    if frame_text(restored, page, "pi_orientation_title") != "Display and touch · 0°":
        sys.exit("Revert did not restore the initial orientation")
    shot("pi-orientation-restored")
    # Let the guest revert a second trial without any input. The first
    # reversal above must have been explicit, even on a slow emulator.
    started = tap(restored, "pi_orientation_preview", 0)
    semantic_frame(page, "pi_orientation_title", "Display and touch · 180°", offset=started)
    reverted = semantic_frame(page, "pi_orientation_status", "Previous orientation restored.", offset=started)
    if frame_text(reverted, page, "pi_orientation_title") != "Display and touch · 0°":
        sys.exit("Unconfirmed display rotation did not revert")

    # Exercise both durable settings on the disposable guest overlay.
    current = reverted
    for target in (180, 0):
        offset = tap(current, "pi_orientation_preview", 180 - target)
        trial = semantic_frame(page, "pi_orientation_keep", offset=offset)
        title = f"Display and touch · {target}°"
        # Confirmation must be a separate contact at least one second later.
        time.sleep(1.1)
        offset = tap(trial, "pi_orientation_keep", target)
        current = semantic_frame(page, "pi_orientation_status", "Orientation saved.", offset=offset)
        if frame_text(current, page, "pi_orientation_title") != title:
            sys.exit(f"Guest did not confirm the requested {target} degree setting")
        shot(f"pi-orientation-saved-{target}")
    return tap(current, "pi_orientation_back", 0)


def check_panel_diagnostics():
    reveal_and_tap("pi-data-storage", "pi_storage_diagnostics")
    semantic_frame("pi-diagnostics", "pi_diagnostics_status", "No report yet")
    offset = os.path.getsize(f"{outdir}/console.log")
    tap_control("pi-diagnostics", "pi_diagnostics_refresh")
    frame = semantic_frame("pi-diagnostics", "pi_diagnostics_services", timeout=120, offset=offset)
    if not panel_matches_image(frame):
        sys.exit("Diagnostics did not confirm the packaged executable and active panel service")
    shot(scenario + "-diagnostics")
    tap_control("pi-diagnostics", "pi_diagnostics_back")
    semantic_frame("pi-data-storage", "pi_storage_refresh", offset=offset)


if scenario == "pi-install-pack":
    if os.environ.get("SC_QEMU_DISPOSABLE_SELECTION") != "1" or (W, H) != (800, 480):
        sys.exit("Pack replay requires an offline disposable 800 by 480 guest")
    digest = os.environ["SC_PI_PACK_SHA256"]
    steps = {}
    offset = 0
    boot = None
    for phase, (page, control) in PACK_STEPS.items():
        previous = boot if phase == "restarted" else None
        def ready(frame):
            owner = frame.get("boot") if phase in ("open", "restarted") else boot
            return pack_control(frame, phase, owner, digest) is not None
        frame = semantic_frame(page, control, timeout=300, offset=offset, previous_boot=previous, accept=ready)
        boot = frame["boot"]
        steps[phase] = frame
        if phase in ("install", "refreshed", "restarted", "restored"):
            if not shot("pack-" + phase)[2]:
                sys.exit("Missing interface capture " + phase)
        offset = os.path.getsize(f"{outdir}/console.log")
        if phase == "selected":
            qmp("system_reset")
        elif phase != "restored":
            click(*pack_control(frame, phase, boot, digest), hold_seconds=0.05)
    result = dict(type="result", test=scenario, steps=steps, pack_sha256=digest,
                  disk_sha256=os.environ["SC_PI_PACK_FACTORY_SHA256"],
                  fixture_sha256=os.environ["SC_QEMU_DISK_SHA256"])
    with open(f"{outdir}/pack-replay.json", "x") as output:
        json.dump(result, output)
    print(json.dumps(dict(type="result", test=scenario, installed=True, restarted=True, restored=True)), flush=True)
    sys.exit(0)

if scenario == "pi-program-recovery":
    if os.environ.get("SC_QEMU_DISPOSABLE_SELECTION") != "1":
        sys.exit("Program recovery must use disposable storage")
    def open_library():
        tap_control("home", "standard-27")
        tap_control("files", "local-programs-link")
        return semantic_frame("local-programs")
    def expect_warning():
        frame = semantic_frame("local-programs", "local_programs_unconfirmed")
        labels = {bytes.fromhex(n["id"]).decode(): bytes.fromhex(n["text"]).decode() for n in frame["nodes"]}
        if not labels["local_programs_unconfirmed"].startswith("Unconfirmed selection (SHA-256 000000000000"):
            sys.exit("Missing interrupted selection identity")
        if "local_programs_transfer" in labels or "local_programs_select" in labels:
            sys.exit("Program controls available before inspection")
    boot = selected_boot(semantic_frame("home"), "demo")
    if not boot:
        sys.exit("Missing guest identity before inspection")
    open_library()
    expect_warning()
    shot("interrupted")
    offset = os.path.getsize(f"{outdir}/console.log")
    qmp("system_reset")
    restarted = semantic_frame("home", timeout=600, offset=offset, previous_boot=boot)
    if selected_boot(restarted, "demo") in (None, boot):
        sys.exit("Guest did not restart into demo")
    open_library()
    expect_warning()
    offset = os.path.getsize(f"{outdir}/console.log")
    tap_control("local-programs", "local_programs_inspected")
    semantic_frame("local-programs", "local_programs_transfer_status",
                   "Review the program again. No request was repeated.", offset=offset)
    shot("inspected")
    print(json.dumps({"type": "result", "test": scenario, "restored_warning": True}), flush=True)
    sys.exit(0)

if scenario == "pi-plugin-guest":
    if os.environ.get("SC_QEMU_DISPOSABLE_SELECTION") != "1":
        sys.exit("Plugin launch requires disposable storage")
    boot = None
    offset = 0
    captures = {}
    steps = []
    for phase, (page, node) in PLUGIN_STEPS.items():
        frame = semantic_frame(page, node, offset=offset)
        if phase == "home":
            boot = frame.get("boot")
        position = plugin_control(frame, phase, W, H, boot)
        if position is None:
            sys.exit(f"Invalid plugin frame at {phase}: {frame!r}")
        path, digest, size, response = shot("plugin-" + phase)
        if not size or not digest or "error" in response:
            sys.exit(f"Missing plugin screenshot at {phase}")
        captures[phase] = digest
        steps.append(dict(phase=phase, frame=frame))
        if phase != "interfaces":
            offset = os.path.getsize(f"{outdir}/console.log")
            click(*position, hold_seconds=0.05)
    if captures["scene"] in (captures["home"], captures["returned"]):
        sys.exit("Plugin scene did not change the displayed pixels")
    if captures["interfaces"] in (captures["home"], captures["scene"], captures["returned"]):
        sys.exit("The installed interface chooser was not displayed")
    result = dict(type="result", test=scenario, steps=steps, fixture_sha256=os.environ["SC_QEMU_DISK_SHA256"],
                  disk_sha256=os.environ["SC_PI_PLUGIN_FACTORY_SHA256"])
    with open(f"{outdir}/plugin-replay.json", "x") as output:
        json.dump(result, output)
    print(json.dumps({"type":"result", "test":scenario, "returned":True, "opened_interfaces":True}), flush=True)
    sys.exit(0)

if scenario and scenario.startswith("pi-first-"):
    family = scenario[len("pi-first-"):]
    if family not in {"cnc", "printer", "laser", "demo"} or os.environ.get("SC_QEMU_DISPOSABLE_SELECTION") != "1":
        sys.exit("Expected a factory interface choice on disposable storage")
    for choice in ("cnc", "printer", "laser", "demo"):
        semantic_frame("pi-first-boot", "pi_first_" + choice)
    tap_control("pi-first-boot", "pi_first_" + family)
    destination = "home" if family == "demo" else "system_connection_recovery"
    control = None if family == "demo" else "open_controller_setup"
    selected = semantic_frame(destination, control)
    boot = selected_boot(selected, family)
    if not boot:
        sys.exit("Wrong interface or missing guest boot identity")
    _, digest, size, _ = shot("selected")
    if not size or digest == first:
        sys.exit("Interface selection did not repaint")
    offset = os.path.getsize(f"{outdir}/console.log")
    qmp("system_reset")
    restored = semantic_frame(destination, control, timeout=600, offset=offset, previous_boot=boot)
    if selected_boot(restored, family) in (None, boot):
        sys.exit("Wrong interface after guest restart")
    if family != "demo":
        before_setup = os.path.getsize(f"{outdir}/console.log")
        tap_control(destination, control)
        reveal_and_tap("pi_recovery_setup", "pi_setup_interface", after=before_setup)
        before_back = os.path.getsize(f"{outdir}/console.log")
        tap_control("pi-first-boot", "pi_first_back")
        reveal_and_tap("pi_recovery_setup", "pi_setup_interface", after=before_back)
        offset = os.path.getsize(f"{outdir}/console.log")
        tap_control("pi-first-boot", "pi_first_demo")
        changed = semantic_frame("home", offset=offset)
        if selected_boot(changed, "demo") != restored["boot"]:
            sys.exit("Device setup failed to switch to demo in the same boot")
        shot("corrected")
    print(json.dumps({"type": "result", "selected": family, "screen": destination, "restored": True}), flush=True)
    sys.exit(0)

if scenario in {"pi-storage-unavailable", "pi-damaged-chooser"}:
    report = semantic_frame("pi-storage-unavailable", "storage_fault_machine",
                            "Machine state unknown", timeout=600)
    if any(n.get("button") or n.get("editable") or n.get("toggle") for n in report["nodes"]):
        sys.exit("Unexpected interactive control on the storage fault screen")
    semantic_frame("pi-storage-unavailable", "storage_fault_title", "Storage unavailable")
    if scenario == "pi-damaged-chooser":
        with open(f"{outdir}/console.log", errors="replace") as console:
            if not any("no interface could be started" in line for line in console):
                sys.exit("Storage recovery did not follow a failed interface trial")
    shot(scenario)
    print(json.dumps({"type": "result", "test": scenario, "status": "passed"}), flush=True)
    sys.exit(0)

if scenario in {"pi-disconnected-setup", "pi-profile-editor", "pi-login-editor", "pi-wifi-toggle", "pi-wifi-forget", "pi-input-loss", "pi-touch-setup", "pi-data-storage", "pi-data-storage-readonly", "pi-travel", "pi-zone", "pi-hostname"}:
    recovery = semantic_frame("system_connection_recovery")
    initial_travel_boot = selected_boot(recovery, "printer")
    tap_control("system_connection_recovery", "open_controller_setup")
    if scenario in {"pi-travel", "pi-zone"}:
        if scenario == "pi-zone":
            readings = []

            def expect_zone(name, offset):
                deadline = time.monotonic() + 120
                while time.monotonic() < deadline:
                    report = semantic_frame("pi-zone", "pi_zone_observation", timeout=5,
                                            offset=offset, fail_on_timeout=False)
                    if report:
                        node = next(n for n in report["nodes"] if n["id"] == "pi_zone_observation".encode().hex())
                        label = bytes.fromhex(node["text"]).decode()
                        if re.fullmatch(re.escape(name) + r" · Last check: [0-9-]+ [0-9:]+ [+-][0-9]{4}", label):
                            clock = frame_text(report, "pi-zone", "pi_clock_sync")
                            if clock not in ("Clock synchronized at last check", "Clock unsynchronized at last check"):
                                sys.exit(f"Clock synchronization unavailable in packaged guest for {name}: {clock!r}")
                            readings.append({"boot": report.get("boot"), "label": label, "clock": clock})
                            print(json.dumps({"type": "result", "zone": name, "clock": clock}), flush=True)
                            return
                    time.sleep(0.5)
                sys.exit(f"Time zone {name} not observed in the guest")

            reveal_and_tap("pi_recovery_setup", "pi_setup_zone")
            expect_zone("Etc/UTC", 0)
            reveal_and_tap("pi-zone", "pi_zone_name", "editable")
            for letter in "Europe/Paris":
                if letter.isupper():
                    qmp("input-send-event", events=[{"type": "key", "data": {"down": True, "key": {"type": "qcode", "data": "shift"}}}])
                key("slash" if letter == "/" else letter.lower())
                if letter.isupper():
                    qmp("input-send-event", events=[{"type": "key", "data": {"down": False, "key": {"type": "qcode", "data": "shift"}}}])
            offset = os.path.getsize(f"{outdir}/console.log")
            key("ret")
            expect_entry(offset, "closed", "pi_zone_name")
            reveal_and_tap("pi-zone", "pi_zone_apply")
            expect_zone("Europe/Paris", offset)
            offset = os.path.getsize(f"{outdir}/console.log")
            qmp("system_reset")
            semantic_frame("system_connection_recovery", timeout=600, offset=offset)
            tap_control("system_connection_recovery", "open_controller_setup")
            reveal_and_tap("pi_recovery_setup", "pi_setup_zone")
            expect_zone("Europe/Paris", offset)
            if not valid_zone_replay(readings):
                sys.exit(f"Clock offset or guest restart could not be verified: {readings!r}")
            with open(f"{outdir}/pi-zone.json", "x") as result:
                json.dump(readings, result)
            shot("pi-zone-restored")
            variant = os.environ.get("SC_QEMU_STARTUP_VARIANT")
            if variant:
                if variant not in ("lite", "desktop"):
                    sys.exit("Unknown startup fixture")
                tap_control("pi-zone", "pi_zone_back")
                reveal_and_tap("pi_recovery_setup", "pi_setup_startup")
                def startup_preference(expected, offset):
                    if H <= 200:
                        return semantic_frame("pi-startup", "pi_startup_status", "Next startup: " + expected, offset=offset)
                    result = semantic_frame("pi-startup", "pi_startup_mode.value", expected, offset=offset)
                    labels = [node.get("text") for node in result["nodes"]
                              if node.get("id") == b"pi_startup_mode.label".hex()]
                    if labels != [b"Next startup".hex()]:
                        sys.exit("Startup preference missing its label")
                    return result

                initial = "Smoothie Control"
                report = startup_preference(initial, offset)
                controls = {bytes.fromhex(n["id"]).decode() for n in report["nodes"]}
                # This guest has a controller profile. Never press a power confirmation.
                denied = "Leaving requires a live panel with no controller profile or pending task."
                offset = os.path.getsize(f"{outdir}/console.log")
                reveal_and_tap("pi-startup", "pi_startup_power_review")
                refused = semantic_frame("pi-startup", "pi_startup_status", denied, offset=offset)
                if any(n["id"] == b"pi_startup_poweroff".hex() for n in refused["nodes"]):
                    sys.exit("Configured panel offered shutdown confirmation")
                offset = os.path.getsize(f"{outdir}/console.log")
                reveal_and_tap("pi-startup", "pi_startup_check")
                startup_frames = [report, refused, startup_preference(initial, offset)]
                if variant == "lite":
                    if "pi_startup_lite" not in controls or controls.intersection(
                            {"pi_startup_review", "pi_startup_desktop", "pi_startup_exit"}):
                        sys.exit("Lite image offered an unavailable desktop or omitted its explanation")
                else:
                    for control, expected in (("pi_startup_desktop", "Desktop"),
                                              ("pi_startup_panel", initial)):
                        offset = os.path.getsize(f"{outdir}/console.log")
                        reveal_and_tap("pi-startup", control)
                        startup_frames.append(startup_preference(expected, offset))
                    # A configured controller must prevent leaving the operator panel.
                    offset = os.path.getsize(f"{outdir}/console.log")
                    reveal_and_tap("pi-startup", "pi_startup_review")
                    startup_frames.append(semantic_frame("pi-startup", "pi_startup_status", denied, offset=offset))
                if not valid_startup_replay(startup_frames, variant, readings[-1]["boot"], compact=H <= 200):
                    sys.exit("Startup controls did not remain on the configured guest boot")
                with open(f"{outdir}/pi-startup.json", "x") as result:
                    json.dump(startup_frames, result)
                shot("pi-startup-checked")
                print(json.dumps({"type": "result", "test": "packaged Pi startup controls",
                                  "variant": variant, "saved": "smoothie-control"}), flush=True)
            print(json.dumps({"type": "result", "test": "packaged Pi time zone", "restored": "Europe/Paris"}), flush=True)
            sys.exit(0)

        def restart_profile():
            offset = os.path.getsize(f"{outdir}/console.log")
            qmp("system_reset")
            recovery = semantic_frame("system_connection_recovery", timeout=600, offset=offset,
                                      previous_boot=boots[-1])
            boot = selected_boot(recovery, "printer")
            if not boot or boot in boots:
                sys.exit("Controller setup did not return on a new printer boot")
            boots.append(boot)
            tap_control("system_connection_recovery", "open_controller_setup")
            tap_control("pi_recovery_setup", "pi_setup_controller")
            return offset

        def reveal_profile_text(node, expected, offset, *, from_bottom=False):
            page = "pi-controller-profile"
            for attempt in range(32):
                current = semantic_frame(page, offset=offset)
                if frame_text(current, page, node) == expected:
                    return
                if frame_text(current, page, node) is not None:
                    time.sleep(0.5)
                else:
                    down = node != "profile_save_status" and not from_bottom
                    if attempt >= 16:
                        down = not down
                    before = os.path.getsize(f"{outdir}/console.log")
                    wheel(W / 2, H / 2, "wheel-down" if down else "wheel-up", 1)
                    semantic_frame(page, offset=before, timeout=3, fail_on_timeout=False)
            sys.exit(f"Controller setup failed to show {node} with the expected value")

        def open_travel(offset):
            reveal_and_tap("pi-controller-profile", "profile_travel", after=offset)
            semantic_frame("pi-travel", offset=offset)

        boots = [initial_travel_boot]
        if not boots[0]:
            sys.exit("Missing initial printer boot identity")
        tap_control("pi_recovery_setup", "pi_setup_controller")
        field = "profile_firmware_version"
        reveal_and_tap("pi-controller-profile", field, "editable")
        for letter in "fixture42":
            key(letter)
        offset = os.path.getsize(f"{outdir}/console.log")
        key("ret")
        expect_entry(offset, "closed", field)
        offset = os.path.getsize(f"{outdir}/console.log")
        reveal_and_tap("pi-controller-profile", "profile_save")
        reveal_profile_text("profile_save_status", "Profile saved. Choose Connect to apply it.", offset)
        # The fixture has no physical controller. Verify applied settings,
        # not a successful link, before resetting the disposable guest.
        offset = os.path.getsize(f"{outdir}/console.log")
        offset = reveal_and_tap("pi-controller-profile", "profile_connect", after=offset)
        semantic_frame("pi-controller-profile", "profile_review_warning", offset=offset)
        time.sleep(1.2)  # Deliberate second activation, outside double-tap protection.
        offset = reveal_and_tap("pi-controller-profile", "profile_confirm_connect", after=offset)
        reveal_profile_text("profile_active_firmware", "Required firmware: fixture42", offset, from_bottom=True)
        shot("pi-version-applied")
        # No pending save now. Exercise the stored-profile reconnect path
        # and require new, same-boot frames after each operator action.
        page = "pi-controller-profile"
        offset = reveal_and_tap(page, "profile_disconnect", after=offset)
        semantic_frame(page, "profile_review_warning", offset=offset)
        offset = reveal_and_tap(page, "profile_keep_connection", after=offset)
        kept = semantic_frame(page, "profile_disconnect", offset=offset)
        if kept.get("boot") != boots[0] or not visible_control(kept, page, "profile_disconnect", W, H):
            sys.exit("Keep connection did not restore the enabled Disconnect control")
        offset = disconnect_profile(boots[0], offset)
        offset = reveal_and_tap(page, "profile_connect", after=offset)
        enabled = semantic_frame(page, "profile_disconnect", offset=offset)
        if enabled.get("boot") != boots[0]:
            sys.exit("Controller re-enabled across an unexpected reboot")
        reveal_profile_text("profile_active_firmware", "Required firmware: fixture42", offset, from_bottom=True)
        offset = restart_profile()
        reveal_profile_text("profile_active_firmware", "Required firmware: fixture42", offset)
        shot("pi-version-restored")
        open_travel(offset)
        semantic_frame("pi-travel", "pi_travel_status", "No travel limits saved")
        tap_control("pi-travel", "pi_travel_edit")
        semantic_frame("pi-travel", "x_min")
        for field, value in (("x_min", "0"), ("x_max", "125"), ("x_feed", "600")):
            reveal_and_tap("pi-travel", field, "editable")
            for digit in value:
                key(digit)
            offset = os.path.getsize(f"{outdir}/console.log")
            key("ret")
            expect_entry(offset, "closed", field)
        reveal_and_tap("pi-travel", "pi_travel_review")
        summary = "X  0 to 125 mm  ·  600 mm/min"
        semantic_frame("pi-travel", "pi_travel_preview", summary + "\n")
        offset = os.path.getsize(f"{outdir}/console.log")
        reveal_and_tap("pi-travel", "pi_travel_save")
        semantic_frame("pi-travel", "pi_travel_status", "Travel limits saved and checked", offset=offset)
        offset = restart_profile()
        reveal_profile_text("profile_active_firmware", "Required firmware: fixture42", offset)
        open_travel(offset)
        semantic_frame("pi-travel", "pi_travel_summary", summary, offset=offset)
        with open(f"{outdir}/pi-version.json", "x") as result:
            json.dump({"boots": boots, "applied_before_reset":boots[0], "kept_before_reset":kept["boot"],
                       "reenabled_before_reset":enabled["boot"], "firmware_version":"fixture42", "travel":summary}, result)
        shot("pi-travel-restored")
        print(json.dumps({"type": "result", "test": "packaged Pi travel", "restored": summary}), flush=True)
        sys.exit(0)
    if scenario == "pi-hostname":
        def open_hostname():
            for _ in range(8):
                setup = semantic_frame("pi_recovery_setup")
                position = visible_control(setup, "pi_recovery_setup", "pi_setup_hostname", W, H)
                if position:
                    offset = os.path.getsize(f"{outdir}/console.log")
                    click(*position, hold_seconds=0.03)
                    if semantic_frame("pi-hostname", timeout=12, offset=offset, fail_on_timeout=False):
                        return
                else:
                    wheel(W / 2, H / 2, "wheel-down", 2)
                time.sleep(0.5)
            sys.exit("Pi hostname setup did not open")

        open_hostname()
        initial = semantic_frame("pi-hostname", "pi_hostname_saved", "At last check, no hostname was saved by the panel", timeout=120)
        active = [bytes.fromhex(node["text"]).decode() for node in initial["nodes"]
                  if node.get("id") == "pi_hostname_active".encode().hex()]
        if len(active) != 1 or not active[0].startswith("At last check, active: "):
            sys.exit(f"Initial active hostname was not observed: {active!r}")
        tap_control("pi-hostname", "pi_hostname_name", kind="editable")
        time.sleep(2)
        for code in ("b", "a", "d", "minus"):
            key(code)
        key("ret")
        tap_control("pi-hostname", "pi_hostname_apply")
        wait_for_capture_text("pi-hostname-invalid", "hostname not changed")
        key("esc")
        offset = os.path.getsize(f"{outdir}/console.log")
        tap_control("pi-hostname", "pi_hostname_check")
        semantic_frame("pi-hostname", "pi_hostname_active", active[0], timeout=120, offset=offset)
        semantic_frame("pi-hostname", "pi_hostname_saved", "At last check, no hostname was saved by the panel", timeout=120, offset=offset)
        tap_control("pi-hostname", "pi_hostname_back")
        semantic_frame("pi_recovery_setup")
        open_hostname()
        tap_control("pi-hostname", "pi_hostname_name", kind="editable")
        time.sleep(2)
        for code in "paneltest7":
            key(code)
        key("ret")
        tap_control("pi-hostname", "pi_hostname_apply")
        semantic_frame("pi-hostname", "pi_hostname_active", "At last check, active: paneltest7", timeout=120)
        semantic_frame("pi-hostname", "pi_hostname_saved", "At last check, saved: paneltest7", timeout=120)
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("system_reset")
        semantic_frame("system_connection_recovery", timeout=600, offset=offset)
        tap_control("system_connection_recovery", "open_controller_setup")
        open_hostname()
        semantic_frame("pi-hostname", "pi_hostname_active", "At last check, active: paneltest7", timeout=120, offset=offset)
        semantic_frame("pi-hostname", "pi_hostname_saved", "At last check, saved: paneltest7", timeout=120, offset=offset)
        time.sleep(2)
        shot("pi-hostname-restored")
        print(json.dumps({"type": "result", "test": "packaged Pi hostname", "reset_persistence": True}), flush=True)
        sys.exit(0)
    if scenario in {"pi-data-storage", "pi-data-storage-readonly"}:
        mount_state = "read-only" if scenario == "pi-data-storage-readonly" else "mounted read-write"
        expected_message = f"At last check, data storage was {mount_state}."
        for _ in range(8):
            setup = semantic_frame("pi_recovery_setup")
            position = visible_control(setup, "pi_recovery_setup", "pi_setup_data_storage", W, H)
            if position:
                offset = os.path.getsize(f"{outdir}/console.log")
                click(*position, hold_seconds=0.03)
                if semantic_frame("pi-data-storage", timeout=12, offset=offset, fail_on_timeout=False):
                    break
            else:
                wheel(W / 2, H / 2, "wheel-down", 2)
            time.sleep(0.5)
        else:
            sys.exit("Data storage setup did not open")
        observed = semantic_frame("pi-data-storage", "pi_storage_message", expected_message, timeout=120)
        initial = storage_capacity(observed)
        if initial is None:
            sys.exit("Invalid or missing initial data capacity")
        offset = os.path.getsize(f"{outdir}/console.log")
        tap_control("pi-data-storage", "pi_storage_refresh")
        deadline = time.monotonic() + 120
        saw_pending = False
        while time.monotonic() < deadline:
            with open(f"{outdir}/console.log", "rb") as console:
                console.seek(offset)
                available = console.read()
                end = available.rfind(b"\n") + 1
                for raw_line in available[:end].splitlines():
                    line = raw_line.decode(errors="replace")
                    marker = line.find("SC_TEST_FRAME ")
                    if marker < 0:
                        continue
                    try:
                        current = json.loads(line[marker + len("SC_TEST_FRAME "):])
                        if current.get("screen") != "pi-data-storage".encode().hex() or current.get("truncated") is not False:
                            continue
                        messages = [bytes.fromhex(node["text"]).decode() for node in current["nodes"]
                                    if node.get("id") == "pi_storage_message".encode().hex()]
                    except (KeyError, TypeError, ValueError, UnicodeError):
                        continue
                    if messages == ["Checking data storage…"]:
                        saw_pending = True
                    if saw_pending and messages == [expected_message]:
                        refreshed = storage_capacity(current)
                        if refreshed is None or refreshed.split(" available of ")[1] != initial.split(" available of ")[1]:
                            sys.exit("Data storage refresh lost capacity or changed the mounted volume size")
                        time.sleep(2)
                        shot(scenario)
                        check_panel_diagnostics()
                        print(json.dumps({"type": "result", "test": "packaged data storage", "initial_capacity": initial, "capacity": refreshed, "mount_state": mount_state, "refreshed": True}), flush=True)
                        sys.exit(0)
                offset += end
            time.sleep(0.5)
        sys.exit("Data storage refresh did not show a new check and result")
    if scenario in {"pi-wifi-toggle", "pi-wifi-forget"}:
        def open_wifi():
            for _ in range(8):
                setup = semantic_frame("pi_recovery_setup")
                position = visible_control(setup, "pi_recovery_setup", "pi_setup_wifi", W, H)
                if position:
                    offset = os.path.getsize(f"{outdir}/console.log")
                    click(*position, hold_seconds=0.03)
                    if semantic_frame("shared-wifi", timeout=12, offset=offset, fail_on_timeout=False):
                        return
                    print(json.dumps({"type": "warning", "message": "Wi-Fi setup tap did not navigate; retrying"}), flush=True)
                    continue
                wheel(W / 2, H / 2, "wheel-down", 2)
                time.sleep(0.5)
            sys.exit("Raspberry Pi Wi-Fi control did not become visible")

        open_wifi()
        semantic_frame("shared-wifi", "wifi_state_text", "No network chosen")
        if scenario == "pi-wifi-forget":
            tap_control("shared-wifi", "wifi_scan")
            networks = semantic_frame("shared-wifi-networks", "network_slot_0")
            first = next(node for node in networks["nodes"] if node.get("id") == "network_slot_0".encode().hex())
            if not bytes.fromhex(first["text"]).decode().startswith("Workshop Guest"):
                sys.exit("The simulated open network was not the first scan result")
            tap_control("shared-wifi-networks", "network_slot_0")
            def scroll_tap(node_id):
                for _ in range(16):
                    frame = semantic_frame("shared-wifi")
                    position = visible_control(frame, "shared-wifi", node_id, W, H)
                    if position:
                        click(*position, hold_seconds=0.03)
                        return
                    wheel(W / 2, H / 2, "wheel-down", 2)
                    time.sleep(0.5)
                sys.exit(f"Wi-Fi control {node_id!r} did not become visible")
            scroll_tap("wifi_connect")
            scroll_tap("wifi_forget_saved")
            semantic_frame("shared-wifi", "wifi_forget_saved", "Confirm forget")
            tap_control("shared-wifi", "wifi_forget_saved")
            for _ in range(8):
                frame = semantic_frame("shared-wifi")
                if any(node.get("id") == "wifi_forget_status".encode().hex() and
                       "Simulated connection removed" in bytes.fromhex(node["text"]).decode() for node in frame["nodes"]):
                    break
                wheel(W / 2, H / 2, "wheel-down", 2)
                time.sleep(0.5)
            else:
                sys.exit("The Wi-Fi removal outcome was not visible")
            offset = os.path.getsize(f"{outdir}/console.log")
            qmp("system_reset")
            semantic_frame("system_connection_recovery", timeout=600, offset=offset)
            tap_control("system_connection_recovery", "open_controller_setup")
            open_wifi()
            semantic_frame("shared-wifi", "wifi_state_text", "No network chosen", timeout=120, offset=offset)
            print(json.dumps({"type": "result", "test": "packaged simulated Wi-Fi removal",
                              "removed_after_confirmation": True, "disconnected_after_reset": True}), flush=True)
            sys.exit(0)
        tap_control("shared-wifi", "wifi_enabled.hit")
        semantic_frame("shared-wifi", "wifi_state_text", "Radio off")
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("system_reset")
        semantic_frame("system_connection_recovery", timeout=600, offset=offset)
        tap_control("system_connection_recovery", "open_controller_setup")
        open_wifi()
        semantic_frame("shared-wifi", "wifi_state_text", "Radio off", timeout=120, offset=offset)
        tap_control("shared-wifi", "wifi_enabled.hit")
        semantic_frame("shared-wifi", "wifi_state_text", "No network chosen")
        print(json.dumps({"type": "result", "test": "packaged simulated Wi-Fi toggle", "off_after_reset": True, "restored": True}), flush=True)
        sys.exit(0)
    if scenario == "pi-login-editor":
        def open_login():
            for _ in range(8):
                frame = semantic_frame("pi_recovery_setup")
                position = visible_control(frame, "pi_recovery_setup", "pi_setup_login", W, H)
                if position:
                    offset = os.path.getsize(f"{outdir}/console.log")
                    click(*position, hold_seconds=0.03)
                    if semantic_frame("raspberry_login", timeout=12, offset=offset, fail_on_timeout=False):
                        print(json.dumps({"type": "step", "step": "login_navigation", "attempt": _ + 1}), flush=True)
                        return
                    continue
                wheel(W / 2, H / 2, "wheel-down", 2)
                time.sleep(0.5)
            sys.exit("Raspberry Pi login control did not become visible")

        open_login()
        semantic_frame("raspberry_login", "login_status", "Password login disabled for smoothie", timeout=120)
        tap_control("raspberry_login", "login_password", kind='editable')
        time.sleep(2)
        for code in ('t', 'e', 's', 't', 'p', 'a', 's', 's', '1', '2'):
            key(code)
        key('ret')
        tap_control("raspberry_login", "save_login_password")
        semantic_frame("raspberry_login", "login_status", "Password login enabled for smoothie", timeout=120)
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("system_reset")
        semantic_frame("system_connection_recovery", timeout=600, offset=offset)
        tap_control("system_connection_recovery", "open_controller_setup")
        open_login()
        semantic_frame("raspberry_login", "login_status", "Password login enabled for smoothie", timeout=120, offset=offset)
        tap_control("raspberry_login", "disable_login")
        semantic_frame("raspberry_login", "login_status", "Password login disabled for smoothie", timeout=120, offset=offset)
        disabled_offset = os.path.getsize(f"{outdir}/console.log")
        qmp("system_reset")
        semantic_frame("system_connection_recovery", timeout=600, offset=disabled_offset)
        tap_control("system_connection_recovery", "open_controller_setup")
        open_login()
        semantic_frame("raspberry_login", "login_status", "Password login disabled for smoothie", timeout=120, offset=disabled_offset)
        with open(f"{outdir}/console.log", "rb") as console:
            recorded = console.read().lower()
            if b'testpass12' in recorded or b'testpass12'.hex().encode() in recorded:
                sys.exit("The login fixture password appeared in the guest console")
        print(json.dumps({"type": "result", "test": "packaged login editor", "enabled_after_reset": True, "disabled_after_reset": True}), flush=True)
        sys.exit(0)
    if scenario == "pi-profile-editor":
        tap_control("pi_recovery_setup", "pi_setup_controller")
        scan_offset = os.path.getsize(f"{outdir}/console.log")
        reveal_and_tap("pi-controller-profile", "profile_scan")
        deadline = time.monotonic() + 60
        while time.monotonic() < deadline:
            report = semantic_frame("pi-controller-profile", "profile_scan_result", offset=scan_offset)
            ports = frame_text(report, "pi-controller-profile", "profile_scan_result")
            if ports and ports != "Scanning serial ports…":
                if "/dev/ttyAMA0" in ports or not (ports.startswith("/dev/") or ports == "No matching serial ports"):
                    sys.exit(f"Unexpected serial port scan with ttyAMA0 reserved for the guest console: {ports!r}")
                shot("profile-ports")
                break
            time.sleep(0.25)
        else:
            sys.exit("Serial port scan never completed")
        reveal_and_tap("pi-controller-profile", "profile_endpoint", kind='editable')
        time.sleep(2)
        for code in ('slash', 'd', 'e', 'v', 'slash', 't', 't', 'y', 'f', 'a', 'k', 'e'):
            key(code)
        key('ret')
        time.sleep(1)
        profile_capture, _, _, _ = shot("profile-entered")
        print(json.dumps({"type": "step", "step": "profile_entry_capture", "text": capture_text(profile_capture)}), flush=True)
        reveal_and_tap("pi-controller-profile", "profile_save")
        for _ in range(32):
            frame = semantic_frame("pi-controller-profile")
            if any(node.get("id") == "profile_save_status".encode().hex() for node in frame["nodes"]):
                break
            offset = os.path.getsize(f"{outdir}/console.log")
            wheel(W / 2, H / 2, "wheel-down", 2)
            semantic_frame("pi-controller-profile", offset=offset)
        else:
            sys.exit(f"Controller profile save status did not become visible; last frame: {frame!r}")
        semantic_frame("pi-controller-profile", "profile_save_status", "Profile saved. Choose Connect to apply it.")
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("system_reset")
        semantic_frame("system_connection_recovery", timeout=600, offset=offset)
        tap_control("system_connection_recovery", "open_controller_setup")
        tap_control("pi_recovery_setup", "pi_setup_controller")
        wait_for_capture_text("profile-after-restart", "ttyfake")
        print(json.dumps({"type": "result", "test": "packaged controller profile editor", "saved": True, "restored_after_reset": True}), flush=True)
        sys.exit(0)
    def open_inputs():
        # A loaded guest can deliver a virtual press as a long hold. Retry only
        # this navigation, never a setting change, and require a fresh frame.
        for attempt in range(3):
            offset = os.path.getsize(f"{outdir}/console.log")
            tap_control("pi_recovery_setup", "pi_setup_inputs")
            if semantic_frame("shared-input-capabilities", timeout=20, offset=offset, fail_on_timeout=False):
                if attempt:
                    print(json.dumps({"type": "warning", "message": "Input setup needed a navigation retry", "attempts": attempt + 1}), flush=True)
                return
        sys.exit("Input setup did not open after three navigation attempts")

    open_inputs()
    if scenario == "pi-touch-setup":
        def find_touch_control(node):
            for attempt in range(48):
                frame = semantic_frame("shared-input-capabilities")
                position = visible_control(frame, "shared-input-capabilities", node, W, H)
                if position:
                    return position
                wheel(W / 2, H / 2, "wheel-down" if attempt % 24 < 12 else "wheel-up", 1)
                time.sleep(0.5)
            sys.exit(f"Touchscreen setup control {node!r} did not become visible")

        # Do not scroll the picker until the guest has consumed the release:
        # otherwise the first wheel event can turn this click into a drag.
        offset = os.path.getsize(f"{outdir}/console.log")
        click(*find_touch_control("pi_touch_scan"), hold_seconds=0.03)
        deadline = time.monotonic() + 60
        while time.monotonic() < deadline:
            with open(f"{outdir}/console.log", "r", errors="replace") as console:
                console.seek(offset)
                if "touch: up " in console.read():
                    break
            time.sleep(0.5)
        else:
            sys.exit("The guest did not receive the touchscreen scan-button release")
        click(*find_touch_control("pi_touch_select_0"), hold_seconds=0.03)
        for _ in range(24):
            frame = semantic_frame("shared-input-capabilities")
            nodes = [node for node in frame["nodes"] if node.get("id") == "pi_touch_reconnect_message".encode().hex()]
            if nodes:
                message = bytes.fromhex(nodes[0]["text"]).decode()
                if "Touchscreen selection saved." in message:
                    if not message.startswith("Release the touchscreen"):
                        sys.exit(f"Expected touchscreen release warning after selection, got {message!r}")
                    # The semantic frame can arrive before the display has
                    # finished painting its dirty regions. Inspect a settled
                    # capture too, including stale controls left on screen.
                    time.sleep(2)
                    capture, _, size, _ = shot("touch-release-warning")
                    if size == 0:
                        sys.exit("Could not capture the touchscreen release warning")
                    visible = capture_text(capture)
                    if visible.count("find touchscreens") != 1:
                        sys.exit(f"Expected one visible touchscreen scan control; capture reads: {visible!r}")
                    offset = os.path.getsize(f"{outdir}/console.log")
                    click(W - 1, H - 1, hold_seconds=0.03)
                    semantic_frame("shared-input-capabilities", "pi_touch_reconnect_message",
                                   "The previous touch was ignored. Touch again. Touchscreen selection saved.", offset=offset)
                    offset = os.path.getsize(f"{outdir}/console.log")
                    click(0, 0, hold_seconds=0.03)
                    semantic_frame("shared-input-capabilities", "pi_touch_reconnect_message",
                                   "Touchscreen selection saved.", offset=offset)
                    break
            key("up")
        else:
            sys.exit("The virtual touchscreen selection was not saved")
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("system_reset")
        semantic_frame("system_connection_recovery", timeout=600, offset=offset)
        deadline = time.monotonic() + 120
        while time.monotonic() < deadline:
            with open(f"{outdir}/console.log", "r", errors="replace") as console:
                console.seek(offset)
                if "touch: original device reconnected; release before next touch" in console.read():
                    break
            time.sleep(1)
        else:
            sys.exit("The saved virtual touchscreen did not reconnect after reset")
        # A reconnected touchscreen ignores its first contact until release.
        click(W / 2, H / 2, hold_seconds=0.03)
        tap_control("system_connection_recovery", "open_controller_setup")
        open_inputs()
        for _ in range(24):
            frame = semantic_frame("shared-input-capabilities")
            nodes = [node for node in frame["nodes"] if node.get("id") == "pi_touch_device".encode().hex()]
            if nodes and "sc-pi-test-tablet" in bytes.fromhex(nodes[0]["text"]).decode():
                break
            wheel(W / 2, H / 2, "wheel-down", 1)
            time.sleep(0.5)
        else:
            sys.exit("The saved virtual touchscreen identity was not displayed after reset")
        print(json.dumps({"type": "result", "test": "packaged touchscreen setup", "selected": True,
                          "restored_after_reset": True, "virtual_device": True}), flush=True)
        sys.exit(0)
    if scenario == "pi-input-loss":
        def find_input_status(node_id, text):
            for _ in range(12):
                frame = semantic_frame("shared-input-capabilities", node_id, text, timeout=3, fail_on_timeout=False)
                if frame is not None:
                    return frame
                wheel(W / 2, H / 2, "wheel-down", 1)
            sys.exit(f"Input status {node_id!r} did not show {text!r}")

        find_input_status("input_keyboard_status", "Keyboard · Auto · detected")
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("device_del", id="sc_keyboard")
        semantic_frame("shared-input-capabilities", "input_keyboard_status", "Keyboard · Auto · not detected", offset=offset)
        wait_device_deleted("sc_keyboard")
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("device_add", driver="virtio-keyboard-pci", id="sc_keyboard_reconnected", bus="sc_keyboard_port")
        semantic_frame("shared-input-capabilities", "input_keyboard_status", "Keyboard · Auto · detected", offset=offset)
        touch_frame = find_input_status("input_touch_status", "Touchscreen · Auto · detected")
        position = None
        for _ in range(6):
            position = visible_control(touch_frame, "shared-input-capabilities", "input_touch_available", W, H)
            status_visible = any(node.get("id") == "input_touch_status".encode().hex() for node in touch_frame["nodes"])
            if position is not None and status_visible:
                break
            wheel(W / 2, H / 2, "wheel-down", 1)
            time.sleep(0.5)
            touch_frame = semantic_frame("shared-input-capabilities")
        else:
            position = None
        if position is None:
            sys.exit("The touch override control is not visible for the held-touch disconnect test")
        x, y = position
        press_offset = os.path.getsize(f"{outdir}/console.log")
        qmp("input-send-event", events=[{"type": "abs", "data": {"axis": "x", "value": int(x / W * 32767)}},
                                        {"type": "abs", "data": {"axis": "y", "value": int(y / H * 32767)}}])
        qmp("input-send-event", events=[{"type": "btn", "data": {"down": True, "button": "left"}}])
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            with open(f"{outdir}/console.log", "r", errors="replace") as console:
                console.seek(press_offset)
                if "touch: down " in console.read():
                    break
            time.sleep(0.2)
        else:
            sys.exit("The Pi app did not observe the held touch before device removal")
        offset = os.path.getsize(f"{outdir}/console.log")
        qmp("device_del", id="sc_tablet")
        semantic_frame("shared-input-capabilities", "input_touch_status", "Touchscreen · Auto · not detected", offset=offset)
        wait_device_deleted("sc_tablet")
        shot("pi-input-loss")
        offset = os.path.getsize(f"{outdir}/console.log")
        key("esc")
        semantic_frame("pi_recovery_setup", offset=offset)
        print(json.dumps({"type": "result", "test": "packaged input loss", "keyboard_removed_and_reconnected": True, "touch_removed_while_pressed": True, "touch_override_unchanged": True, "keyboard_recovery": True}), flush=True)
        sys.exit(0)
    def save_keyboard(layout, title, boot):
        screen = "shared-input-capabilities"
        offset = os.path.getsize(f"{outdir}/console.log")
        tap_control(screen, "pi_keyboard_layout_" + layout)
        saved = semantic_frame(screen, "pi_keyboard_layout_message", "Keyboard layout saved", offset=offset)
        if (not valid_boot_id(boot) or saved.get("boot") != boot or
                frame_text(saved, screen, "pi_keyboard_layout_status") != "Keyboard layout · " + title):
            sys.exit("Keyboard save did not show the chosen layout on the current boot")
        return saved

    french = save_keyboard("fr", "French", initial_travel_boot)
    tap_control("shared-input-capabilities", "shared_back")
    tap_control("pi_recovery_setup", "pi_setup_ethernet")
    tap_control("ethernet", "ethernet_back")
    semantic_frame("pi_recovery_setup")
    # The disposable travel profile retries a deliberately absent serial port.
    # A transport error alone cannot authorize display changes.
    display = reveal_and_tap("pi_recovery_setup", "pi_setup_display")
    page = "pi-orientation"
    opened = reveal_and_tap("shared-display-settings", "pi_display_orientation", after=display)
    tried = reveal_and_tap(page, "pi_orientation_preview", after=opened)
    denied = semantic_frame(page, "pi_orientation_status", "Disconnect the controller before rotating.", offset=tried)
    if (frame_text(denied, page, "pi_orientation_title") != "Display and touch · 0°" or
            visible_control(denied, page, "pi_orientation_keep", W, H)):
        sys.exit("Configured display rotated without an explicit disconnect")
    closed = reveal_and_tap(page, "pi_orientation_back", after=tried)
    setup = reveal_and_tap("shared-display-settings", "shared_back", after=closed)
    entered = reveal_and_tap("pi_recovery_setup", "pi_setup_controller", after=setup, upward=True)
    disconnected = disconnect_profile(initial_travel_boot, entered)
    exited = reveal_and_tap("pi-controller-profile", "profile_back", after=disconnected)
    semantic_frame("pi_recovery_setup", offset=exited)
    reveal_and_tap("pi_recovery_setup", "pi_setup_display")
    returned = check_orientation_preview()
    reveal_and_tap("shared-display-settings", "pi_audio_output", after=returned)
    offset = os.path.getsize(f"{outdir}/console.log")
    tap_control("pi-audio", "pi_audio_refresh")
    semantic_frame("pi-audio", "pi_audio_status", "Saved: System default", offset=offset)
    shot("pi-audio-outputs")
    tap_control("pi-audio", "pi_audio_back")
    tap_control("shared-display-settings", "shared_back")
    semantic_frame("pi_recovery_setup")
    before_return = wait_for_capture_text("setup-before-return", "machine state may be unknown")
    before_size = os.path.getsize(before_return)
    tap_control("pi_recovery_setup", "pi_setup_exit")
    semantic_frame("system_connection_recovery")
    after_return = wait_for_capture_text("setup-returned", "controller connection")
    after_size = os.path.getsize(after_return)
    if not before_size or not after_size or open(before_return, "rb").read() == open(after_return, "rb").read():
        sys.exit("Leaving setup did not visibly repaint controller recovery")
    offset = os.path.getsize(f"{outdir}/console.log")
    qmp("system_reset")
    restarted = semantic_frame("system_connection_recovery", timeout=600, offset=offset,
                               previous_boot=initial_travel_boot)
    boot = selected_boot(restarted, "printer")
    if not boot or boot == initial_travel_boot:
        sys.exit("Keyboard replay did not return to the same interface on a new boot")
    tap_control("system_connection_recovery", "open_controller_setup")
    open_inputs()
    restored = semantic_frame("shared-input-capabilities", "pi_keyboard_layout_status",
                              "Keyboard layout · French", offset=offset)
    if restored.get("boot") != boot:
        sys.exit("Keyboard layout belongs to an earlier boot")
    american = save_keyboard("us", "US", boot)
    with open(f"{outdir}/pi-keyboard.json", "x") as result:
        json.dump([french, restored, american], result)
    print(json.dumps({"type": "result", "test": "packaged disconnected Pi setup", "keyboard_saved": True,
                      "keyboard_restored": True, "ethernet_page": True, "returned": True}), flush=True)
    sys.exit(0)
if scenario in {"operator-v2-discovery", "local-program-review-printer-transfer"}:
    tap_control("printer-home", "n23")
    reveal_and_tap("printer-settings", "n18")
    page = "machine-v1-connection-discovery"
    ready = semantic_frame(page, "n6", "Ready to read configuration", timeout=120)
    position = visible_control(ready, page, "n7", W, H, kind="button")
    if position is None:
        sys.exit("Configuration read button unavailable while idle")
    shot("discovery-ready")
    offset = os.path.getsize(f"{outdir}/console.log")
    if scenario == "operator-v2-discovery":
        with open(f"{outdir}/read-requested", "x") as marker:
            marker.write(scenario)
    click(*position, hold_seconds=0.05)
    result = semantic_frame(page, "n6", "Configuration read", offset=offset, timeout=120)
    if scenario == "local-program-review-printer-transfer":
        shot("printer-network-discovery")
        # Both n5 nodes are scroll containers. Follow the two authored Back
        # actions and reject any unrelated boot or previously buffered frame.
        boot = result.get("boot")
        if not valid_boot_id(boot) or boot != ready.get("boot"):
            sys.exit("Controller discovery lost the initial guest boot")
        returned = reveal_and_tap(page, "n23", after=offset)
        settings = semantic_frame("printer-settings", "n25", offset=returned)
        if settings.get("boot") != boot:
            sys.exit("Unexpected guest restart returning from discovery")
        exited = reveal_and_tap("printer-settings", "n25", after=returned)
        home = semantic_frame("printer-home", offset=exited)
        if home.get("boot") != boot or home.get("interface") != b"sd:printer".hex():
            sys.exit("Discovery did not return to the same printer interface")
        print(json.dumps({"type":"result", "test":"printer network discovery",
                          "configuration_read":True, "returned_home":True}), flush=True)

if scenario == "operator-v2-discovery":
    for node, label in (("n13.label", "Extruder"), ("n14.label", "Heated bed")):
        if frame_text(result, page, node) != label:
            sys.exit(f"Discovery did not show {label}")
    shot("discovery-equipment")
    print(json.dumps({"type":"result", "test":"V2 discovery", "extruder":True, "heated_bed":True}), flush=True)
    sys.exit(0)
if scenario == "v2-usb-greeting":
    home = wait_for_capture_text("greeting-home", "settings")
    click_capture_label(home, "Settings", match_word=True)
    settings = wait_for_capture_text("greeting-settings", "settings and information")
    for _ in range(8):
        if "connection" in capture_text(settings).split():
            break
        wheel(W / 2, H / 2, "wheel-down", 2)
        time.sleep(0.4)
        settings, _, _, _ = shot("greeting-settings")
    click_capture_label(settings, "Connection")
    connection = wait_for_capture_text("greeting-connection", "controller setup")
    click_capture_label(connection, "Controller setup")
    profile = wait_for_capture_text("greeting-profile", "smoothieware generation")
    for _ in range(8):
        if "firmware and saved usb serial verified" in capture_text(profile):
            break
        wheel(W / 2, H / 2, "wheel-down", 2)
        time.sleep(0.4)
        profile, _, _, _ = shot("greeting-profile")
    wait_for_capture_text("greeting-verified", "firmware and saved usb serial verified")
    # Keep polling active long enough to expose repeated disconnects after identification.
    time.sleep(20)
    wait_for_capture_text("greeting-still-verified", "firmware and saved usb serial verified")
    print(json.dumps({"type": "result", "test": "packaged V2 USB welcome", "state": "verified"}), flush=True)
    sys.exit(0)
if scenario == "operator-pause-wrong-usb":
    tap_control("system_connection_recovery", "open_controller_setup")
    tap_control("pi_recovery_setup", "pi_setup_controller")
    semantic_frame("pi-controller-profile")
    scan_offset = os.path.getsize(f"{outdir}/console.log")
    reveal_and_tap("pi-controller-profile", "profile_scan")
    deadline = time.monotonic() + 60
    while time.monotonic() < deadline:
        report = semantic_frame("pi-controller-profile", "profile_scan_result", offset=scan_offset)
        ports = (frame_text(report, "pi-controller-profile", "profile_scan_result") or "").splitlines()
        if "/dev/ttyUSB0 · USB sc-pi-test-controller" in ports:
            if any(port.startswith("/dev/ttyAMA0") for port in ports):
                sys.exit("Serial scan offered the running guest console")
            shot("profile-usb-candidates")
            break
        time.sleep(0.5)
    else:
        sys.exit("Serial scan did not identify the attached test adapter")
    fill_offset = os.path.getsize(f"{outdir}/console.log")
    reveal_and_tap("pi-controller-profile", "profile_use_usb", after=scan_offset)
    semantic_frame("pi-controller-profile", "profile_use_usb", "Use manual entry", offset=fill_offset)
    shot("profile-usb-draft")
    leave_offset = os.path.getsize(f"{outdir}/console.log")
    tap_control("pi-controller-profile", "profile_back")
    semantic_frame("pi_recovery_setup", "pi_setup_controller", offset=leave_offset)
    reopen_offset = os.path.getsize(f"{outdir}/console.log")
    tap_control("pi_recovery_setup", "pi_setup_controller")
    reopened = semantic_frame("pi-controller-profile", "profile_scan", offset=reopen_offset)
    if visible_control(reopened, "pi-controller-profile", "profile_scan", W, H, kind="button") is None:
        sys.exit("Serial scan unavailable after reopening setup")
    if any(node.get("id") in {b"profile_scan_result".hex(), b"profile_use_usb".hex()} for node in reopened["nodes"]):
        sys.exit("Serial scan result survived leaving controller setup")
    shot("profile-scan-retired")
    for _ in range(32):
        if semantic_frame("pi-controller-profile", "profile_identity_status",
                          "Attached controller does not match the saved USB serial.",
                          timeout=2, fail_on_timeout=False):
            break
        wheel(W / 2, H / 2, "wheel-down", 1)
    else:
        sys.exit("Controller profile did not show the USB identity mismatch")
    wait_for_capture_text("identity-rejected", "does not match the saved usb serial")
    print(json.dumps({"type": "result", "test": "packaged controller identity", "state": "rejected"}), flush=True)
    sys.exit(0)
if scenario in {"operator-cancel-unverified", "operator-pause", "operator-pause-disabled", "operator-pause-denied", "operator-pause-lost-ack"}:
    deadline = time.monotonic() + 60
    while time.monotonic() < deadline:
        frame = semantic_frame("printer-home")
        positions = [position for control in ("n16-active", "n10-active", "n9-active")
                     if (position := visible_control(frame, "printer-home", control, W, H)) is not None]
        if len(positions) == 1:
            click(*positions[0], hold_seconds=0.03)
            break
        if len(positions) > 1:
            sys.exit("More than one active-job control is visible")
        time.sleep(0.5)
    else:
        sys.exit("No active-job control became available")
    if scenario == "operator-cancel-unverified":
        offset = reveal_and_tap("printer-job", "n59")
        page = "machine-v1-common-cancel-confirm"
        review = semantic_frame(page, "n7", "Cancel unavailable · file identity unverified", offset=offset)
        position = disabled_cancellation(review, W, H, unverified=True)
        if position is None:
            sys.exit("A reported name alone must not enable cancellation")
        offset = os.path.getsize(f"{outdir}/console.log")
        click(*position, hold_seconds=0.03)
        after = semantic_frame(page, "n7", offset=offset)
        if disabled_cancellation(after, W, H, unverified=True) is None or not shot("cancel-unverified")[2]:
            sys.exit("Missing file identity warning after rejected cancellation")
        print(json.dumps({"type": "result", "test": "reported file without selection", "state": "denied"}), flush=True)
        sys.exit(0)
    if scenario == "operator-pause-disabled":
        denied = semantic_frame("printer-job", "locked-job-pause", "Job control not permitted")
        position = visible_control(denied, "printer-job", "operator_pause", W, H, enabled=False)
        if position is None:
            sys.exit("Missing disabled Pause control on the running job")
        offset = os.path.getsize(f"{outdir}/console.log")
        click(*position, hold_seconds=0.03)
        semantic_frame("printer-job", "locked-job-pause", "Job control not permitted", offset=offset)
        shot("operator-denied")
        # Same read-only peer. Any abort or other write also fails the wire check.
        if (W, H) != (800, 480):
            sys.exit("Cancel denial requires the 800 by 480 printer layout")
        offset = os.path.getsize(f"{outdir}/console.log")
        reveal_and_tap("printer-job", "n59")
        page = "machine-v1-common-cancel-confirm"
        denied = semantic_frame(page, "locked-job-cancel", offset=offset)
        position = disabled_cancellation(denied, W, H)
        if position is None:
            sys.exit("Cancel was not visibly disabled on the printer review")
        offset = os.path.getsize(f"{outdir}/console.log")
        click(*position, hold_seconds=0.03)
        after = semantic_frame(page, "locked-job-cancel", offset=offset)
        if disabled_cancellation(after, W, H) is None or not shot("cancel-denied")[2]:
            sys.exit("Missing cancellation denial after activation attempt")
        print(json.dumps({"type": "result", "test": "packaged cancellation disabled", "state": "denied"}), flush=True)
        state = "denied"
    else:
        tap_control("printer-job", "operator_pause")
    if scenario == "operator-pause-denied":
        wait_for_capture_text("operator-denied", "pause denied")
        state = "denied"
    elif scenario == "operator-pause-lost-ack":
        wait_for_capture_text("operator-pause-uncertain", "pause outcome unknown")
        recovered = wait_for_capture_text("operator-reconnected-paused", "job paused")
        if "pause outcome unknown" not in capture_text(recovered):
            sys.exit("Reconciliation cleared the uncertain Pause delivery message")
        state = "reconnected_paused"
    elif scenario == "operator-pause":
        wait_for_capture_text("operator-paused", "job paused")
        state = "paused"
    print(json.dumps({"type": "result", "test": "packaged operator Pause", "state": state}), flush=True)
    sys.exit(0)
if scenario in {"operator-software-stop", "operator-software-stop-lost-ack", "operator-software-stop-disabled", "operator-software-stop-denied"}:
    if (W, H) != (800, 480):
        sys.exit("Software Stop replay requires the 800 × 480 printer layout")
    tap_control("printer-home", "n24")
    page = "machine-v1-common-stop"
    if scenario == "operator-software-stop-disabled":
        denied = semantic_frame(page, "n7", "Software Stop unavailable")
        position = visible_control(denied, page, "operator_stop", W, H, enabled=False)
        if position is None:
            sys.exit("Missing disabled Stop control")
        offset = os.path.getsize(f"{outdir}/console.log")
        click(*position, hold_seconds=0.03)
        semantic_frame(page, "n7", "Software Stop unavailable", offset=offset)
        shot("stop-denied")
        print(json.dumps({"type": "result", "test": "packaged operator software Stop", "visible_outcome": "disabled"}), flush=True)
        sys.exit(0)
    if scenario == "operator-software-stop-lost-ack":
        offset = reveal_and_tap(page, "operator_stop")
        uncertain = semantic_frame(page, "n7", "Stop not confirmed · check machine", offset=offset)
        boot = uncertain.get("boot")
        if not valid_boot_id(boot) or not shot("stop-uncertain")[2]:
            sys.exit("No boot identity or Stop warning capture")
        offset = os.path.getsize(f"{outdir}/console.log")
        key("esc")
        # The disposable peer still reports a running file after the lost
        # reply. The independent wire check requires a fresh identity query.
        home = semantic_frame("printer-home", "n16-active", timeout=120, offset=offset)
        if home.get("boot") != boot:
            sys.exit("Unexpected reboot during Stop reconciliation")
        offset = reveal_and_tap("printer-home", "n24", after=offset)
        warning = "Earlier Stop unconfirmed · check machine"
        returned = semantic_frame(page, "previous_stop.message", warning, offset=offset)
        if returned.get("boot") != boot or not shot("stop-returned")[2]:
            sys.exit("Stop warning missing after returning within the same boot")
        print(json.dumps({"type": "result", "test": "software Stop without acknowledgement",
                          "visible_outcome": "unconfirmed after return"}), flush=True)
        sys.exit(0)
    tap_control(page, "operator_stop")
    if scenario == "operator-software-stop-denied":
        wait_for_capture_text("stop-denied", "stop request not sent")
        print(json.dumps({"type": "result", "test": "packaged operator software Stop", "visible_outcome": "not sent"}), flush=True)
        sys.exit(0)
    deadline = time.monotonic() + 45
    observed = ""
    while time.monotonic() < deadline:
        capture, _, size, _ = shot("stop-result")
        text = capture_text(capture) if size else ""
        for candidate in ("stop accepted", "connection lost", "controller disconnected", "connection failed"):
            if candidate in text:
                observed = candidate
                break
        if observed:
            break
        time.sleep(2)
    if not observed:
        sys.exit("Software stop produced no visible acknowledgement or connection-loss warning")
    print(json.dumps({"type": "result", "test": "packaged operator software Stop", "visible_outcome": observed}), flush=True)
    sys.exit(0)
if scenario == "local-program-review-printer-transfer":
    # The disposable printer profile has one four-byte G21 fixture and no Start grant.
    tap_control("printer-home", "n15")
    reveal_and_tap("machine-v1-jobs-file-browser", "local-programs-link")
    tap_control("local-programs", "local_programs_entries", kind="list")
    semantic_frame("local-programs", "local_programs_path", "review.gcode")
    tap_control("local-programs", "local_programs_review")
    semantic_frame("local-programs", "local_programs_review_status", "No linear endpoints found")
    reveal_and_tap("local-programs", "local_programs_transfer")
    published = semantic_frame("local-programs", "local_programs_select", timeout=120)
    shot("printer-published")
    reveal_and_tap("local-programs", "local_programs_select")
    semantic_frame("local-programs", "local_programs_transfer_status",
                   "Reviewed program selected on controller. review.gcode · No start command sent.")
    tap_control("local-programs", "local_programs_back")
    tap_control("machine-v1-jobs-file-browser", "n40")
    tap_control("printer-home", "n16")
    reveal_and_tap("printer-job", "n36")
    review = semantic_frame("printer-job-review", "review-start")
    path = reviewed_publication(published, review, W, H)
    if not path:
        sys.exit("Job Review did not retain the verified controller path with Start disabled")
    shot("printer-selection-review")
    print(json.dumps({"type":"result", "test":"printer selection handoff", "path":path}), flush=True)
    sys.exit(0)

usb_review_scenarios = {"local-program-review-unrelated-usb", "local-program-review-composite-usb",
                        "local-program-review-changed-usb", "local-program-review-removed-usb",
                        "local-program-review-replaced-usb", "local-program-review-reconnected-usb"}
if os.environ.get("SC_QEMU_DISPOSABLE_SELECTION") == "1" and scenario not in usb_review_scenarios:
    if semantic_frame("pi-first-boot", "pi_first_demo", timeout=5, fail_on_timeout=False):
        tap_control("pi-first-boot", "pi_first_demo")
        semantic_frame("home")
        _, first, before_size, _ = shot("demo-home")
        if not before_size:
            sys.exit("Missing demo home capture")
if scenario in {"local-programs", "local-program-review", "local-program-review-keyboard",
                "local-program-review-transfer", "local-program-review-disconnect",
                *usb_review_scenarios}:
    # The image fixture seeds the writable library with enough rows to scroll.
    legacy_navigation = (("print", 474, 297), ("programs", 211, 200))
    for name, x, y in (() if scenario in usb_review_scenarios else legacy_navigation):
        click(x * W / 800, y * H / 480)
        time.sleep(5)
        path, digest, size, _ = shot(name)
        if not size or digest == first:
            sys.exit(f"Expected a new screen after opening {name}")
        first = digest
        print(json.dumps({"type": "step", "step": name, "bytes": size}), flush=True)
    if scenario in usb_review_scenarios:
        home = wait_for_capture_text("unrelated-usb-home", "job")
        click_capture_label(home, "Job", match_word=True)
        job = wait_for_capture_text("unrelated-usb-job", "choose file")
        click_capture_label(job, "Choose file", hold_seconds=0.15)
        jobs = wait_for_capture_text("unrelated-usb-jobs", "programs on this pi")
        click_capture_label(jobs, "Programs on this Pi")
        path = wait_for_capture_text("unrelated-usb-programs", "media")
        click_capture_label(path, "Media", match_word=True)
        mounted = wait_for_capture_text("unrelated-usb-mounted", "review.gcode")
        click_capture_label(mounted, "/review.gcode", match_word=True, match_suffix=True)
        selected = wait_for_capture_text("unrelated-usb-selected", "import")
        click_capture_label(selected, "Import", match_word=True)
        imported = wait_for_capture_text("unrelated-usb-imported", "Program imported")
        click_capture_label(imported, "Back", match_word=True)
        wait_for_capture_text("unrelated-usb-library-return", "local programs",
                              lambda capture: " ".join(capture_text(capture).split()[:2]))
        library = wait_for_capture_text("unrelated-usb-library", "review.gcode")
        click_capture_label(library, "review.gcode", match_word=True, match_suffix=True)
        selected = wait_for_capture_text("unrelated-usb-library-selection", "file size: 4 bytes")
        click_capture_label(selected, "Review", match_word=True)
        wait_for_capture_text("usb-reviewed", "No linear endpoints found")
        if scenario in {"local-program-review-replaced-usb", "local-program-review-reconnected-usb"}:
            deadline = time.monotonic() + 120
            while time.monotonic() < deadline:
                with open(f"{outdir}/console.log", encoding="utf-8", errors="replace") as console:
                    output = console.read()
                if "SC_COMPOSITE_REPLACEMENT_FAILED" in output:
                    sys.exit("Composite USB replacement fixture failed")
                if "SC_COMPOSITE_REPLACEMENT_PASSED" in output:
                    after_rebind = output.split("SC_COMPOSITE_REPLACEMENT_PASSED", 1)[1]
                    if scenario == "local-program-review-replaced-usb" or '"wire_hex": "4d3131350a"' in after_rebind:
                        break
                time.sleep(2)
            else:
                sys.exit("Composite USB replacement did not finish")
            time.sleep(8)
            if scenario == "local-program-review-reconnected-usb":
                with open(f"{outdir}/console.log", encoding="utf-8", errors="replace") as console:
                    if '"wire_hex": "4d3233' in console.read():
                        sys.exit("Controller received a file selection before operator activation")
                capture = wait_for_capture_text("reconnected-usb-select", "Select on controller")
                click_capture_label(capture, "Select on controller", hold_seconds=0.15)
                wait_for_capture_text("reconnected-usb-selected", "Reviewed program selected on controller")
                print(json.dumps({"type": "result", "test": "packaged controller reconnection",
                                  "state": "reviewed program selected after explicit activation"}), flush=True)
                sys.exit(0)
            capture = wait_for_capture_text("replaced-usb-reviewed", "No linear endpoints found")
            if "select on controller" in capture_text(capture):
                click_capture_label(capture, "Select on controller", hold_seconds=0.15)
                deadline = time.monotonic() + 45
                while time.monotonic() < deadline:
                    capture, _, _, _ = shot("replaced-usb-denied")
                    reading = capture_text(capture)
                    if "selection is unavailable" in reading or "select on controller" not in reading:
                        break
                    time.sleep(2)
                else:
                    sys.exit("Replacement selection did not settle to a denied state")
            print(json.dumps({"type": "result", "test": "packaged controller replacement",
                              "state": "replacement cannot select reviewed file"}), flush=True)
            sys.exit(0)
        selectable = wait_for_capture_text("usb-selectable", "Select on controller")
        click_capture_label(selectable, "Select on controller", hold_seconds=0.15)
        if scenario == "local-program-review-composite-usb":
            wait_for_capture_text("composite-usb-selection", "Reviewed program selected on controller")
            state = "reviewed program selected from controller USB storage"
        elif scenario == "local-program-review-changed-usb":
            wait_for_capture_text("changed-usb-rejection", "Controller media does not match the active review")
            state = "selection rejected after controller file changed"
        elif scenario == "local-program-review-removed-usb":
            wait_for_capture_text("removed-usb-rejection", "Controller media file could not be opened")
            state = "selection rejected after controller media removal"
        else:
            wait_for_capture_text("unrelated-usb-rejection", "Verified controller authorization unavailable")
            state = "selection rejected after unrelated USB import"
        print(json.dumps({"type": "result", "test": "packaged controller-media selection",
                          "state": state}), flush=True)
        sys.exit(0)
    if scenario != "local-programs":
        if scenario != "local-program-review":
            # The first Down assigns list focus. The next two keys change
            # the actual selection and return to the first program.
            for direction in ("down", "down", "up"):
                key(direction)
        else:
            click(W * 0.35, H * 55 / 480)
        time.sleep(2)
        selected_path, selected, size, _ = shot("selected-program")
        if not size or selected == first:
            sys.exit("Expected the selected program to appear")
        visible_text = capture_text(selected_path)
        if "file size: 4 bytes" not in visible_text or "machine status" in visible_text:
            sys.exit(f"Expected the selected fixture in the unobstructed library. Read: {visible_text!r}")
        if scenario != "local-program-review":
            # Review is the left focus target from the selected list.
            key("left")
            key("ret")
        else:
            click(W * 280 / 800, H * 452 / 480, hold_seconds=0.03)
        # The reviewer runs asynchronously. Wait for the completed G21-only
        # analysis rather than sampling the pending screen at a fixed delay.
        review_path = wait_for_capture_text("reviewed-program", "No linear endpoints found")
        size = os.path.getsize(review_path)
        visible_text = capture_text(review_path)
        if "file size: 4 bytes" not in visible_text:
            sys.exit(f"Expected the completed review of the four-byte fixture. Read: {visible_text!r}")
        print(json.dumps({"type": "step", "step": "reviewed-program", "bytes": size}), flush=True)
        if scenario in {"local-program-review-transfer", "local-program-review-disconnect"}:
            send_label = "Send reviewed program to controller"
            send_path = wait_for_capture_text("controller-send-ready", send_label)
            click_capture_label(send_path, send_label)
            verified_path = wait_for_capture_text("controller-publication", "Verified on controller at")
            if scenario == "local-program-review-disconnect":
                qmp("set_link", name="sc_ethernet_device", up=False)
                retired = wait_for_capture_text("controller-disconnected", "Controller connection changed")
                if "select on controller" in capture_text(retired):
                    sys.exit("The disconnected panel still offers Select")
                qmp("set_link", name="sc_ethernet_device", up=True)
                def read_disabled_send(path):
                    region = f"{W}x{round(H * 42 / 480)}+0+{round(H * 384 / 480)}"
                    crop = subprocess.run(
                        ["convert", path, "-crop", region, "-colorspace", "gray", "-auto-level", "png:-"],
                        capture_output=True, check=True, timeout=15,
                    )
                    label = subprocess.run(
                        ["tesseract", "stdin", "stdout", "--psm", "7"], input=crop.stdout,
                        capture_output=True, check=True, timeout=15,
                    )
                    return " ".join(label.stdout.decode().casefold().split())

                reconnected = wait_for_capture_text("controller-reconnected", send_label, read_disabled_send)
                visible_text = capture_text(reconnected)
                if "controller connection changed" not in visible_text or "select on controller" in visible_text:
                    sys.exit(f"The reconnected panel did not preserve the uncertain outcome. Read: {visible_text!r}")
                print(json.dumps({"type": "step", "step": "retired-controller-publication"}), flush=True)
                sys.exit(0)
            click_capture_label(verified_path, "Select on controller")
            wait_for_capture_text("controller-selection", "Reviewed program selected on controller")
            print(json.dumps({"type": "step", "step": "verified-controller-selection"}), flush=True)
        sys.exit(0)
    wheel(W * 0.45, H * 0.47, "wheel-down", 8)
    time.sleep(3)
    _, digest, size, _ = shot("scrolled-programs")
    print(json.dumps({"type": "step", "step": "scrolled-programs", "bytes": size}), flush=True)
    sys.exit(0 if size and digest != first else 4)
if os.environ.get("SC_QEMU_TEST_SCENARIO") == "settings":
    # Use the normal keyboard Back binding so the round trip does not depend
    # on the interface list's footer position.
    steps = [("settings", (663, 361)), ("interfaces", (220, 332)),
             ("back", None), ("presses", (580, 332))]
    prev_size = before_size; ok = True
    for name, position in steps:
        if position is None:
            key("esc")
        else:
            x, y = position
            click(x * W / 800, y * H / 480)
        changed = False
        for _ in range(12):
            time.sleep(3)
            path, digest, size, _ = shot("after-" + name)
            if size and abs(size - prev_size) > 0.03 * prev_size:
                changed = True; break
        print(json.dumps({"type": "step", "step": name, "changed": changed, "bytes": size}), flush=True)
        ok = ok and changed; prev_size = size
    sys.exit(0 if ok else 4)
if os.environ.get("SC_QEMU_TEST_SCENARIO") == "keyboard":
    # Keyboard and wheel: every action must visibly change the screen. Steps are ("key", qcode) or ("wheel", direction) or ("click", x, y).
    steps = [("click", "settings", 663, 361), ("key", "down"), ("key", "down"), ("key", "ret"), ("key", "delete"), ("key", "home"), ("wheel", "wheel-down")]
    prev_size = before_size; prev_digest = first; ok = True
    for step in steps:
        kind, arg = step[0], step[1]
        if kind == "click": click(step[2] * W / 800, step[3] * H / 480)
        elif kind == "key": key(arg)
        else: wheel(W / 2, H / 2, arg, 3)
        changed = False
        for _ in range(8):
            time.sleep(2)
            path, digest, size, _ = shot("after-" + kind + "-" + arg)
            # a short wheel scroll moves little of a mostly flat picture: it changes the encoded size by well under 1%
            if size and digest != prev_digest and abs(size - prev_size) > (0.001 if kind == "wheel" else 0.01) * prev_size:
                changed = True; break
        prev_digest = digest
        print(json.dumps({"type": "step", "step": kind + ":" + arg, "changed": changed, "bytes": size}), flush=True)
        ok = ok and changed; prev_size = size
    sys.exit(0 if ok else 4)
click(W * 0.59, H * 0.62)   # the Print button of the 3d-printer demo at 800x480 (about 474,297)
# the scroll chevron animates, so a different hash alone proves nothing: require a clearly different picture (more than 5% size change)
changed = False; digest = size = None
for _ in range(24):
    time.sleep(5)
    path, digest, size, _ = shot("after")
    if size and abs(size - before_size) > 0.05 * before_size:
        changed = True; break
print(json.dumps({"type": "step", "step": "clicked", "before": first, "after": digest, "before_bytes": before_size, "after_bytes": size, "changed": changed}), flush=True)
sys.exit(0 if changed else 4)
