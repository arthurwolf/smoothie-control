#!/usr/bin/env python3
"""Headless driver for run.sh --test: boots (already started), screenshots, clicks the Print button, screenshots again.
Usage: qmp_drive.py SOCKET OUTDIR WIDTH HEIGHT. Prints one JSON line per step; exit 0 only when the click changed the screen."""
import json, os, socket, sys, time, hashlib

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
def click(x, y):
    ax, ay = int(x / W * 32767), int(y / H * 32767)
    pos = [{"type": "abs", "data": {"axis": "x", "value": ax}}, {"type": "abs", "data": {"axis": "y", "value": ay}}]
    qmp("input-send-event", events=pos); time.sleep(0.2)
    qmp("input-send-event", events=[{"type": "btn", "data": {"down": True, "button": "left"}}]); time.sleep(0.15)
    qmp("input-send-event", events=[{"type": "btn", "data": {"down": False, "button": "left"}}])
def key(qcode):
    for down in (True, False):
        qmp("input-send-event", events=[{"type": "key", "data": {"down": down, "key": {"type": "qcode", "data": qcode}}}]); time.sleep(0.12)
def wheel(x, y, direction, count=1):   # direction "wheel-up" | "wheel-down" at the pointer position
    ax, ay = int(x / W * 32767), int(y / H * 32767)
    qmp("input-send-event", events=[{"type": "abs", "data": {"axis": "x", "value": ax}}, {"type": "abs", "data": {"axis": "y", "value": ay}}]); time.sleep(0.2)
    for _ in range(count):
        for down in (True, False):
            qmp("input-send-event", events=[{"type": "btn", "data": {"down": down, "button": direction}}]); time.sleep(0.1)
if os.environ.get("SC_QEMU_TEST_SCENARIO") == "program-intake":
    marker = b'{"type":"result","suite":"pi-packaged-program-intake","status":"passed"}'
    failure = b'{"type":"result","suite":"pi-packaged-program-intake","status":"failed"}'
    phase_marker = b'pi-packaged-program-intake phase: '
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
                    sys.exit(f"Packaged program intake failed in the guest during {phase}")
        time.sleep(2)
    sys.exit(f"Packaged program intake timed out in the guest during {phase}")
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
if os.environ.get("SC_QEMU_TEST_SCENARIO") in {"local-programs", "local-program-review"}:
    # The image fixture seeds the writable library with enough rows to scroll.
    for name, x, y in (("print", 474, 297), ("programs", 211, 200)):
        click(x * W / 800, y * H / 480)
        time.sleep(5)
        path, digest, size, _ = shot(name)
        if not size or digest == first:
            sys.exit(f"Expected a new screen after opening {name}")
        first = digest
        print(json.dumps({"type": "step", "step": name, "bytes": size}), flush=True)
    if os.environ["SC_QEMU_TEST_SCENARIO"] == "local-program-review":
        click(W * 0.35, H * 55 / 480)
        time.sleep(2)
        _, selected, size, _ = shot("selected-program")
        if not size or selected == first:
            sys.exit("Expected the selected program to appear")
        # Focus moves from the selected list through Refresh to Review.
        key("tab")
        key("tab")
        key("ret")
        time.sleep(7)
        _, reviewed, size, _ = shot("reviewed-program")
        if not size or reviewed == selected:
            sys.exit("Expected the program review to change the screen")
        print(json.dumps({"type": "step", "step": "reviewed-program", "bytes": size}), flush=True)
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
            if size and digest != prev_digest and abs(size - prev_size) > 0.01 * prev_size:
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
