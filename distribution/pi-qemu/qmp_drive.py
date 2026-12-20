#!/usr/bin/env python3
"""Headless driver for run.sh --test: boots (already started), screenshots, clicks the Print button, screenshots again.
Usage: qmp_drive.py SOCKET OUTDIR WIDTH HEIGHT. Prints one JSON line per step; exit 0 only when the click changed the screen."""
import json, os, socket, sys, time, hashlib
import csv
import subprocess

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
        if "error" in response and not allow_error:
            raise RuntimeError(f"QMP {cmd} failed: {response['error']}")
        if "return" in response or "error" in response:
            return response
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
        sys.exit("The local-program-review scenario requires tesseract on the QEMU host")
    except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
        sys.exit(f"Could not read the program library capture: {error}")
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
        sys.exit(f"Expected one visible {label!r} control in the capture, found {len(matches)}")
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
if guest_scenario in {"program-intake", "desktop-return"}:
    suite = f"pi-packaged-{guest_scenario}"
    marker = f'{{"type":"result","suite":"{suite}","status":"passed"}}'.encode()
    failure = f'{{"type":"result","suite":"{suite}","status":"failed"}}'.encode()
    phase_marker = f"{suite} phase: ".encode()
    deadline = time.monotonic() + 900
    phase = "guest suite had not reached its first checkpoint"
    removed_usb = reinserted_usb = False
    while time.monotonic() < deadline:
        with open(f"{outdir}/console.log", "rb") as console:
            for line in console:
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
                    print(marker.decode(), flush=True)
                    sys.exit(0)
                if failure in line:
                    sys.exit(f"{suite} failed in the guest during {phase}")
        time.sleep(2)
    sys.exit(f"{suite} timed out in the guest during {phase}")
# wait for the UI: the screen stops being blank/boot text. Poll screenshots until two consecutive ones are identical and large.
deadline = time.time() + float(os.environ.get("SC_QEMU_BOOT_TIMEOUT", "600")); prev = None; first = None
while time.time() < deadline:
    path, digest, size, _ = shot("boot-poll")
    if size > 4000 and digest == prev:
        first = digest; break
    prev = digest; time.sleep(5)
os.replace(f"{outdir}/boot-poll.png", f"{outdir}/before.png") if os.path.exists(f"{outdir}/boot-poll.png") else None
print(json.dumps({"type": "step", "step": "booted", "stable_screen": first, "seconds_left": int(deadline - time.time())}), flush=True)
if first is None: sys.exit(3)
before_size = os.path.getsize(f"{outdir}/before.png")
scenario = os.environ.get("SC_QEMU_TEST_SCENARIO")
if scenario == "v2-usb-greeting":
    home = wait_for_capture_text("greeting-home", "setup")
    click_capture_label(home, "Setup", match_word=True)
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
    home = wait_for_capture_text("identity-home", "setup")
    click_capture_label(home, "Setup", match_word=True)
    settings = wait_for_capture_text("identity-settings", "settings and information")
    for _ in range(8):
        if "connection" in capture_text(settings).split():
            break
        wheel(W / 2, H / 2, "wheel-down", 2)
        time.sleep(0.4)
        settings, _, _, _ = shot("identity-settings")
    click_capture_label(settings, "Connection")
    connection = wait_for_capture_text("identity-connection", "controller setup")
    click_capture_label(connection, "Controller setup")
    profile = wait_for_capture_text("identity-profile", "smoothieware generation")
    for _ in range(8):
        if "does not match the saved usb serial" in capture_text(profile):
            break
        wheel(W / 2, H / 2, "wheel-down", 2)
        time.sleep(0.4)
        profile, _, _, _ = shot("identity-profile")
    wait_for_capture_text("identity-rejected", "does not match the saved usb serial")
    print(json.dumps({"type": "result", "test": "packaged controller identity", "state": "rejected"}), flush=True)
    sys.exit(0)
if scenario in {"operator-pause", "operator-pause-denied", "operator-pause-lost-ack"}:
    home = wait_for_capture_text("operator-home", "job")
    click_capture_label(home, "Job", match_word=True)
    running = wait_for_capture_text("operator-running", "the controller reports an active job")
    click_capture_label(running, "Pause")
    if scenario == "operator-pause-denied":
        wait_for_capture_text("operator-denied", "pause denied")
        state = "denied"
    elif scenario == "operator-pause-lost-ack":
        wait_for_capture_text("operator-pause-uncertain", "pause outcome unknown")
        recovered = wait_for_capture_text("operator-reconnected-paused", "playback paused")
        if "pause outcome unknown" not in capture_text(recovered):
            sys.exit("Reconciliation cleared the uncertain Pause delivery message")
        state = "reconnected_paused"
    else:
        wait_for_capture_text("operator-paused", "playback paused")
        state = "paused"
    print(json.dumps({"type": "result", "test": "packaged operator Pause", "state": state}), flush=True)
    sys.exit(0)
usb_review_scenarios = {"local-program-review-unrelated-usb", "local-program-review-composite-usb",
                        "local-program-review-changed-usb", "local-program-review-removed-usb",
                        "local-program-review-replaced-usb", "local-program-review-reconnected-usb"}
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
