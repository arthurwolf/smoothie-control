"""Exercise the round panel editor against an isolated, synthetic service."""

import contextlib
import hashlib
import http.server
import json
import re
import socket
import ssl
import struct
import subprocess
import sys
import threading
import time

SOURCE_PATH = "data/screens/src/demo/home.yaml"
ORIGINAL_TITLE = "Printer status"
EDITED_TITLE = "AI fixture title"
REFINED_TITLE = "Refined fixture title"
Z_READOUT = (
    '    - id: axis-position\n'
    '      kind: value\n'
    '      bindings: {value: machine.axes.z.value}\n'
    '      layout: {height: 36}\n'
)
ALL_AXES_READOUT = Z_READOUT.replace(
    "bindings: {value: machine.axes.z.value}",
    '''bindings: {value: "parameters.axis == 'X' ? machine.axes.x.value : parameters.axis == 'Y' ? machine.axes.y.value : machine.axes.z.value"}''',
)
Z_INSTRUCTION = "Show the Z position\nUse a read-only value"
ALL_INSTRUCTION = "Show the selected axis position\nUse a read-only value"
BASE_INSTRUCTION = "Rename the demo\nUse the fixture title"
REFINE_SUFFIX = "Refine the heading once more"
Z_TUPLE = b"screen-arguments-v1:4:axis6:string1:Z"
Z_SCHEMA = b"screen-parameter-schema-v1:4:axis6:string1:Z1:31:X1:Y1:Z"


def z_override(root):
    digest = hashlib.sha256(Z_TUPLE).hexdigest()
    return root / "data/screens/overrides/demo/home.yaml" / f"{digest}.sco"


def stage_source(root, mode="publish"):
    """Install a compact, machine-disabled fixture before the SD overlay is packed."""
    (root / SOURCE_PATH).write_text(
        'schema_version: "0.1"\n'
        'id: home\n'
        f'title: "{ORIGINAL_TITLE}"\n'
        + ('parameters:\n  axis: {values: [X, Y, Z], default: Z}\n' if mode in ("scoped", "all") else '')
        + 'root:\n'
        '  id: root\n'
        '  kind: container\n'
        '  layout: {direction: column, width: {percent: 100}, height: {percent: 100}}\n'
        '  children:\n'
        '    - id: heading\n'
        '      kind: text\n'
        f'      text: "{ORIGINAL_TITLE}"\n'
        '      layout: {height: 40}\n'
        + ('    - id: selected-axis\n'
           '      kind: text\n'
           '      bindings: {text: parameters.axis}\n'
           '      layout: {height: 36}\n' if mode == "all" else ''),
        encoding="utf-8",
    )
    if mode == "all":
        base = (root / SOURCE_PATH).read_bytes()
        schema_digest = hashlib.sha256(Z_SCHEMA).hexdigest().encode("ascii")
        fields = b"".join(len(field).to_bytes(4, "big") + field for field in (Z_TUPLE, schema_digest, base))
        override = z_override(root)
        override.parent.mkdir(parents=True)
        override.write_bytes(b"SCO1" + fields + base + Z_READOUT.encode("utf-8"))


@contextlib.contextmanager
def generation_fixture(directory, mode="publish", *, short_rectangle=False):
    """Trust a job-local certificate and answer only the expected demo edit."""
    directory.mkdir()
    certificate = directory / "fixture-ca.pem"
    def openssl(*args):
        subprocess.run(["openssl", *args], cwd=directory, check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)

    openssl("req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "2",
            "-keyout", "ca.key", "-out", certificate.name, "-subj", "/CN=Smoothie Screen AI fixture",
            "-addext", "basicConstraints=critical,CA:TRUE",
            "-addext", "keyUsage=critical,keyCertSign,cRLSign")
    openssl("req", "-newkey", "rsa:2048", "-nodes", "-keyout", "leaf.key",
            "-out", "leaf.csr", "-subj", "/CN=10.0.2.2")
    (directory / "leaf.ext").write_text(
        "basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature,keyEncipherment\n"
        "extendedKeyUsage=serverAuth\nsubjectAltName=IP:10.0.2.2\n")
    openssl("x509", "-req", "-in", "leaf.csr", "-CA", certificate.name, "-CAkey", "ca.key",
            "-CAcreateserial", "-out", "leaf.pem", "-days", "2", "-extfile", "leaf.ext")

    refinement_sent = threading.Event()
    primary_attempts = {}
    retry_delay = 2
    expected_viewport = ({"width": 640, "height": 172, "shape": "rect"} if short_rectangle
                         else {"width": 360, "height": 360, "shape": "round"})

    def read_edit(handler):
        length = int(handler.headers.get("Content-Length", "0"))
        if not 0 < length <= 2 * 1024 * 1024:
            raise ValueError("unexpected length")
        request = json.loads(handler.rfile.read(length))
        if request["viewport"] != expected_viewport:
            raise ValueError("unexpected display geometry")
        return request

    class Handler(http.server.BaseHTTPRequestHandler):
        def do_POST(self):
            if self.path != "/edit":
                self.send_error(404)
                return
            try:
                request = read_edit(self)
                instruction = request["instruction"]
                edit_mode = mode
                if mode == "refine" and instruction == BASE_INSTRUCTION + "\n" + REFINE_SUFFIX:
                    scope, parameters, expected_instruction = "all_versions", {}, instruction
                elif mode in ("publish", "refine", "fallback"):
                    scope, parameters, expected_instruction = "all_versions", {}, BASE_INSTRUCTION
                    edit_mode = "publish"
                elif mode == "all" and instruction == ALL_INSTRUCTION:
                    scope, parameters, expected_instruction = "all_versions", {"axis": "Z"}, ALL_INSTRUCTION
                else:
                    edit_mode = "scoped"
                    scope, parameters, expected_instruction = "current_version", {"axis": "Z"}, Z_INSTRUCTION
                if (request["version"], request["scope"], request["parameters"], request["instruction"]) != (
                        1, scope, parameters, expected_instruction):
                    raise ValueError("unexpected edit")
                source = request["source"]
                if mode == "fallback":
                    primary_at = primary_attempts.pop(request["request_id"], None)
                    if primary_at is None or time.monotonic() - primary_at < retry_delay:
                        raise ValueError("fallback did not follow the capacity reply and retry delay")
                candidate = edit_source(source, edit_mode)
                if edit_mode == "refine":
                    if refinement_sent.is_set():
                        candidate = "root: [invalid"
                    refinement_sent.set()
                response = json.dumps({"version": 1, "request_id": request["request_id"], "yaml": candidate}).encode()
            except (KeyError, TypeError, ValueError):
                self.send_error(400)
                return
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(response)))
            self.end_headers()
            self.wfile.write(response)
            print(json.dumps({"type": "progress", "step": "screen_ai_fixture_reply"}), flush=True)

        def log_message(self, *_args):
            pass

    class CapacityHandler(Handler):
        def do_POST(self):
            if self.path != "/edit":
                self.send_error(404)
                return
            try:
                request = read_edit(self)
                if request["instruction"] != BASE_INSTRUCTION or request["scope"] != "all_versions":
                    raise ValueError("unexpected edit")
                primary_attempts[request["request_id"]] = time.monotonic()
            except (KeyError, TypeError, ValueError):
                self.send_error(400)
                return
            self.send_response(429)
            self.send_header("Retry-After", str(retry_delay))
            self.send_header("Content-Length", "0")
            self.end_headers()
            print(json.dumps({"type": "progress", "step": "screen_ai_fixture_capacity"}), flush=True)

    tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls.load_cert_chain(directory / "leaf.pem", directory / "leaf.key")

    @contextlib.contextmanager
    def serve(handler):
        with http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler) as server:
            server.socket = tls.wrap_socket(server.socket, server_side=True)
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                yield server.server_port
            finally:
                server.shutdown()
                thread.join()

    with contextlib.ExitStack() as servers:
        port = servers.enter_context(serve(Handler))
        if mode == "fallback":
            yield certificate, servers.enter_context(serve(CapacityHandler)), port
        else:
            yield certificate, port, None


def wait_for_health(client, timeout=60, observe=None, **expected):
    deadline = time.monotonic() + timeout
    fields = {}
    while time.monotonic() < deadline:
        try:
            health = client.request("health", deadline=min(deadline, time.monotonic() + 30))
        except TimeoutError:
            # Health is read-only. A partial reply on the shared serial link
            # can be retired safely without repeating the input under test.
            continue
        fields = dict(token.split("=", 1) for token in health.split() if "=" in token)
        if observe:
            observe(fields)
        if all(fields.get(name) == value for name, value in expected.items()):
            return fields
        if fields.get("screen_ai_dialog") in ("screen_ai_failure", "screen_ai_reload_failed", "screen_ai_save_failed"):
            break
        time.sleep(0.25)
    raise RuntimeError(f"Emulated editor did not reach {expected}; last health: {fields}")


def capture(ctx, name, expected_size=None):
    bmp = ctx.capture_bmp(ctx.client, deadline=time.monotonic() + 1800)
    if expected_size is not None:
        width, height = struct.unpack_from("<ii", bmp, 18)
        if (width, abs(height)) != expected_size:
            raise RuntimeError(f"Unexpected screenshot size: {width}×{abs(height)}")
    ctx.bmp_to_png(bmp, ctx.out / name)
    return bmp


def source_matches(source, expected):
    try:
        return source.read_bytes() == expected
    except FileNotFoundError:
        return expected is None


def wait_for_source(matches, timeout=360):
    """Observe SD backing files without using the guest serial link."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if matches():
            return
        time.sleep(1)
    raise RuntimeError("The emulated SD source did not reach the expected revision")


def open_editor(client, origin, rectangle=False):
    x, center_y = (320, 86) if rectangle else (180, 180)
    client.request("input cancel")
    client.request(f"input down {x} {center_y}")
    try:
        wait_for_health(client, timeout=180, screen="screen_context")
    finally:
        client.request(f"input up-pointer {x} {center_y}")
    # The editor is the third item. The short viewport uses the list's
    # focused adjustment and activation path rather than a row coordinate.
    if rectangle:
        client.request("input next")
        client.request("input adjust 1")
        client.request("input adjust 1")
        client.request("input activate")
    else:
        client.request(f"input down {x} 98")
        client.request(f"input up-pointer {x} 98")
    wait_for_health(client, screen=origin, screen_ai_editor="1")


def run(ctx, argument):
    if argument not in ("", "publish", "scoped", "all", "refine", "rectangle", "rectangle-discard",
                        "reboot", "fallback", "kilo-scoped", "kilo-all"):
        raise ValueError("Unknown screen AI editor scenario")
    client = ctx.client
    origin = wait_for_health(client, screen_ai_editor="0")["screen"]
    client.request("enable 1")
    try:
        open_editor(client, origin, rectangle=argument in ("rectangle", "rectangle-discard"))
        if argument:
            publish(ctx, origin, mode=argument)
            return client
        client.request("input text Show the position")
        client.request("input key Enter")
        client.request("input text Use millimetres")
        capture(ctx, "screen-ai-prompt.png")
        # The first grid key starts focused. Move backwards to Done without
        # depending on touch coordinates for the multiline command row.
        client.request("input previous")
        client.request("input activate")
        wait_for_health(client, screen=origin, screen_ai_editor="1", screen_ai_dialog="screen_ai_consent")
        client.request("input back")
        wait_for_health(client, screen=origin, screen_ai_editor="1", screen_ai_dialog="none")
        client.request("input back")
        wait_for_health(client, screen=origin, screen_ai_editor="0", screen_ai_dialog="none")
        ctx.event("screen_ai_editor_cancel_passed", origin=origin, hardware=False)
    finally:
        workflow_error = sys.exc_info()[1]
        try:
            client.request("enable 0")
        except (OSError, RuntimeError):
            # Preserve the workflow failure if the debug transport has also stopped.
            if workflow_error is None:
                raise
    return client


def edit_source(source, mode):
    if mode in ("scoped", "all"):
        if 'axis: {values: [X, Y, Z], default: Z}' not in source or 'id: axis-position' in source:
            raise ValueError("unexpected axis fixture source")
        return source + (ALL_AXES_READOUT if mode == "all" else Z_READOUT)
    before, after = (EDITED_TITLE, REFINED_TITLE) if mode == "refine" else (ORIGINAL_TITLE, EDITED_TITLE)
    candidate, count = re.subn(rf'^(title:|      text:) "{before}"$', rf'\1 "{after}"', source, flags=re.M)
    if count != 2:
        raise ValueError("unexpected demo source")
    return candidate


def submit_prompt(client, fallback=False):
    client.request("input previous")
    client.request("input activate")
    wait_for_health(client, screen_ai_dialog="screen_ai_consent")
    if fallback:
        client.request("input next")
    client.request("input activate")


def refine_preview(client):
    # Review focus starts at Apply, followed by Compare and Refine.
    for _ in range(2):
        client.request("input next")
    client.request("input activate")
    wait_for_health(client, screen_ai_dialog="none")
    client.request("input key Enter")
    client.request("input text " + REFINE_SUFFIX)
    submit_prompt(client)
    wait_for_health(client, timeout=360, screen_ai_dialog="screen_ai_review")
    for _ in range(3):
        client.request("input next")
    client.request("input activate")
    wait_for_health(client, timeout=360, screen_ai_dialog="screen_ai_failure")
    client.request("input activate")
    wait_for_health(client, screen_ai_dialog="screen_ai_review")


def verify_reboot_readback(ctx, origin, applied):
    client = ctx.client
    client.request("enable 0")
    transcript_start = len(ctx.transcript)
    with socket.create_connection(("127.0.0.1", ctx.monitor_port), 5) as monitor:
        monitor.sendall(b"system_reset\n")
        time.sleep(1)
    wait_for_health(client, timeout=360, screen=origin, screen_ai_editor="0", machine_allowed="0")
    if "ESP-ROM:" not in "".join(ctx.transcript[transcript_start:]):
        raise RuntimeError("The emulator did not report a new guest boot")
    if not applied():
        raise RuntimeError("The edited source did not survive guest reset")
    frame = capture(ctx, "screen-ai-after-reboot.png")
    if frame == ctx.initial_frame:
        raise RuntimeError("The rebooted display still matches the unedited fixture")
    ctx.event("screen_ai_editor_reboot_readback_passed", origin=origin, hardware=False)


def publish(ctx, origin, mode):
    client = ctx.client
    live_kilo = mode.startswith("kilo-")
    mode = mode.removeprefix("kilo-")
    if origin != "home" or ctx.sd_root is None:
        raise RuntimeError("Screen AI publication fixture needs the writable SD demo home screen")
    wait_for_health(client, timeout=240, machine_allowed="0", screen=origin, screen_ai_network="1")
    source = ctx.sd_root / SOURCE_PATH
    original = source.read_bytes()
    if mode == "refine":
        expected = edit_source(edit_source(original.decode("utf-8"), "publish"), mode).encode("utf-8")
    else:
        expected = edit_source(original.decode("utf-8"), mode).encode("utf-8")
    override = z_override(ctx.sd_root)
    overrides = override.parent
    existing_override = override.read_bytes() if mode == "all" else None

    def applied():
        if mode != "scoped":
            if live_kilo:
                current = source.read_bytes()
                matches = current != original and all(
                    f"machine.axes.{axis}.value".encode() in current for axis in "xyz")
            else:
                matches = source_matches(source, expected)
            return matches and source_matches(override, existing_override)
        try:
            record = override.read_bytes()
        except FileNotFoundError:
            return False
        # The SDK has already validated the candidate with the actual compiler
        # and policy. The live model can choose its own YAML formatting.
        matches = record.endswith(expected)
        if live_kilo:
            matches = record.count(b"machine.axes.z.value") == 1 and all(
                name not in record for name in (b"machine.axes.x.value", b"machine.axes.y.value"))
        return (source_matches(source, original) and record.startswith(b"SCO1") and matches and
                list(overrides.glob("*.sco")) == [override])

    def restored():
        return source_matches(source, original) and source_matches(override, existing_override)

    if mode in ("scoped", "all"):
        wait_for_health(client, screen_ai_dialog="screen_ai_scope", screen_ai_stale_override="0")
        if mode == "all":
            client.request("input next")
        client.request("input activate")
    instruction = {"scoped": Z_INSTRUCTION, "all": ALL_INSTRUCTION}.get(mode, BASE_INSTRUCTION)
    first_line, second_line = instruction.split("\n")
    client.request("input text " + first_line)
    client.request("input key Enter")
    client.request("input text " + second_line)
    submit_prompt(client, fallback=mode == "fallback")
    seen_phases = set()

    def record_phase(health):
        phase = health.get("screen_ai_phase")
        if phase and phase not in seen_phases:
            seen_phases.add(phase)
            ctx.event("screen_ai_editor_phase", phase=phase, hardware=False)

    wait_for_health(client, timeout=360, observe=record_phase, screen_ai_dialog="screen_ai_review")
    if mode == "all":
        client.request("input previous")
        client.request("input activate")
        wait_for_health(client, screen_ai_dialog="screen_ai_review_parameters")
        client.request("input activate")
        wait_for_health(client, screen_ai_dialog="screen_ai_review_parameters")
        client.request("input activate")
        wait_for_health(client, screen_ai_dialog="screen_ai_review")
        capture(ctx, "screen-ai-all-preview-x.png")
    if mode == "rectangle":
        capture(ctx, "screen-ai-rectangle-review.png", expected_size=(640, 172))
    if mode == "rectangle-discard":
        client.request("input previous")
        capture(ctx, "screen-ai-rectangle-discard.png", expected_size=(640, 172))
        client.request("input activate")
        wait_for_health(client, screen=origin, screen_ai_dialog="none", screen_ai_editor="0", machine_allowed="0")
        undo_records = ctx.sd_root / "data/screens/edit-undo"
        if not restored() or undo_records.exists():
            raise RuntimeError("Discard wrote to screen storage")
        ctx.event("screen_ai_editor_discard_passed", origin=origin, hardware=False)
        return
    if mode == "refine":
        refine_preview(client)
        ctx.event("screen_ai_editor_refined_retry_recovered", hardware=False)
    if not restored():
        raise RuntimeError("Preview wrote to the live source")
    client.request("input next")
    client.request("input activate")
    wait_for_health(client, screen_ai_dialog="screen_ai_review")
    ctx.event("screen_ai_editor_preview_passed", origin=origin, source_unchanged=True, hardware=False)
    # The SD transaction and debug replies share the emulator's serial link.
    # Give readback time to finish without resending either write gesture.
    client.timeout = 120
    client.request("input activate")
    try:
        try:
            wait_for_source(applied)
        except RuntimeError:
            if mode not in ("refine", "all") or not restored():
                raise
            # Retry only after the panel reports a terminal write failure and
            # independent SD readback confirms the original is authoritative.
            wait_for_health(client, screen_ai_dialog="screen_ai_save_failed")
            client.request("input activate")
            wait_for_health(client, screen_ai_dialog="screen_ai_review")
            client.request("input activate")
            wait_for_source(applied)
        wait_for_health(client, timeout=360, screen=origin, screen_ai_dialog="screen_ai_saved")
    except (RuntimeError, OSError):
        ctx.event("screen_ai_apply_readback", published=applied(), hardware=False)
        raise
    if not applied():
        raise RuntimeError("Applied screen bytes differ from the fixture response")
    ctx.event("screen_ai_apply_readback", published=True, reloaded=True, hardware=False)
    if mode == "reboot":
        verify_reboot_readback(ctx, origin, applied)
        return
    if mode == "all":
        client.request("input activate")
        wait_for_health(client, screen_ai_editor="0", screen_ai_dialog="none")
        open_editor(client, origin)
        wait_for_health(client, screen_ai_dialog="screen_ai_scope", screen_ai_stale_override="1")
        client.request("input back")
        wait_for_health(client, screen_ai_editor="0", screen_ai_dialog="none", machine_allowed="0")
        if not applied():
            raise RuntimeError("Stale override review modified the saved sources")
        ctx.event("screen_ai_editor_all_versions_passed", origin=origin, stale_override=True,
                  provider="kilo" if live_kilo else "fixture", hardware=False)
        return
    client.request("input next")
    client.request("input activate")
    try:
        wait_for_source(restored)
        wait_for_health(client, timeout=360, screen=origin, screen_ai_editor="0", screen_ai_dialog="none", machine_allowed="0")
    except (RuntimeError, OSError):
        ctx.event("screen_ai_undo_readback", restored=restored(), hardware=False)
        raise
    if not restored():
        raise RuntimeError("Undo did not restore the original bytes")
    ctx.event("screen_ai_editor_publication_passed", origin=origin, scope="Z" if mode == "scoped" else "base",
              provider="kilo" if live_kilo else "fixture", hardware=False)
