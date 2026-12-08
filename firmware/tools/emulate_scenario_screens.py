"""Emulation-only scenario for `target_job.py --emulate-scenario` (QEMU, never hardware).

Runs after the emulated Home screen is shown, on the demo interface (demos/3d-printer), and replaces
the default navigation captures. Steps, chosen by the comma-separated part after ':' in the option
value (`firmware/tools/emulate_scenario_screens.py:measure,persist`):

measure  Home -> Settings (first visit) -> Wi-Fi (first visit) -> Scan: Wi-Fi networks (first visit) -> Back:
         Wi-Fi (second visit) -> Scan: Wi-Fi networks (second visit) -> Home -> Settings (second visit) -> Home
         (the largest demo screen differs by revision: settings.yaml before the plan, wifi-networks.yaml after).
         For each screen open it records
         the device's own `nav_*` trace stages (nav_present = navigation request to the first frame handed
         to the renderer) and the `nav_heap_int` / `nav_heap_psram` free-heap samples (4 Hz, scheduler
         turns) between the input and the frame. Tracing is never paused while a navigation is measured,
         because the firmware drops records while tracing is off.
measure-full  the same with the unfiltered trace (`trace 1`): current firmware drops nav_heap_* from the
         navigation trace, so this keeps the free-heap samples at the cost of more records to read.
measure-freeze  the same, but each measured navigation waits for the title band to change, freezes the trace
         ring (`trace 0`) and reads it back: for firmware that writes records faster than the link reads them.
measure-freeze-full  measure-freeze with the unfiltered trace, to keep the current firmware's heap samples.
packs    the measure route twice (first visits compile behind the "compiling" placeholder, then every screen
         opens from its pack), with `storage status` and `info` (stack high-water marks) before and after each pass;
         `packs-freeze` reads each navigation back with the frozen trace instead of streaming it.
parametric-freeze-full  Home -> Prepare -> Move -> X -> Back -> Z, with frozen trace windows and
         screenshots of both versions of the shared movement screen.
persist  Settings -> Choose interface -> the second listed interface ("interface.select" from the shared
         chooser screen; the firmware saves the choice and restarts), then a QEMU monitor `system_reset`,
         checking after each boot which entry screen is shown.

Results go to `scenario-result.json` and `scenario-trace.jsonl` in the output folder and as JSONL
events on stdout (the receipt keeps those even when outputs are not fetched). A failed step is recorded
and the scenario continues or stops without raising, so the outputs of a partial run are still returned.
"""
import json
import os
import select
import socket
import struct
import time



def debug_client_parse(line, request_id):
    """Same reply format as debug_client.parse_reply (kept local: the scenario is loaded by path)."""
    prefix = f"SCDBG1 {request_id} ".encode()
    reply = line[line.find(prefix) + len(prefix):].decode("ascii").rstrip("\r\n")
    if reply.startswith("ERR "):
        raise RuntimeError(reply[4:])
    if reply == "OK":
        return ""
    if reply.startswith("OK "):
        return reply[3:]
    raise RuntimeError("invalid protocol response")


TRACE_KINDS_KEPT = ("nav_", "input_", "frame_complete", "frame_submit", "content_decode", "core_decode", "storage_read", "activate")


class Scenario:
    def __init__(self, ctx, steps):
        self.ctx = ctx
        self.steps = steps
        self.client = ctx.client
        self.cursor = None
        # `trace navigation` keeps nav_*/frame_*/input_* records; since 4039a562 it drops nav_heap_*, so the
        # `measure-full` step uses the unfiltered `trace 1` to keep the heap samples (more records to read).
        self.trace_mode = "trace 1" if any(step.endswith("-full") for step in steps) else "trace navigation"
        # `measure-freeze`: the pre-plan firmware writes ~48 records/s while the emulated link answers ~16 requests/s,
        # so instead of streaming, each measured navigation freezes the ring once the screen changed and reads it back.
        self.freeze = any("-freeze" in step for step in steps)
        self.trace_file = (ctx.out / "scenario-trace.jsonl").open("a")
        # Seconds a navigation may stay on another screen after its first frame (a compile behind the placeholder).
        self.settle_seconds = 60
        self.result = {"steps": steps, "measurements": [], "navigation": [], "persist": {}, "errors": [], "lost_records": []}

    # ---- plumbing ----
    def event(self, kind, **fields):
        self.ctx.event("scenario_" + kind, **fields)

    def save(self):
        (self.ctx.out / "scenario-result.json").write_text(json.dumps(self.result, indent=2))

    def reconnect(self, timeout=180):
        try:
            self.client.close()
        except OSError:
            pass
        self.client = self.ctx.connect(timeout)

    def request(self, command):
        return self.client.request(command)

    LOG_BATCH = 4  # 4 x ~24-byte `log` requests stay inside QEMU's 128-byte UART receive FIFO (no flow control)

    def pipelined(self, commands, timeout=60):
        """Send several requests in one write and return their replies in order (RuntimeError on an ERR reply).

        One `log` request returns one trace record, so a request-reply round trip per record is slower than the
        pre-plan firmware writes records (it redraws continuously); a short pipeline keeps the reader ahead."""
        client = self.client
        if not hasattr(client, "fd"):  # test doubles without a descriptor
            return [self.request(command) for command in commands]
        ids = []
        message = b""
        for command in commands:
            client.request_id += 1
            ids.append(client.request_id)
            message += b"\x02" + f"{client.request_id} {command}".encode("ascii") + b"\n"
        deadline = time.monotonic() + timeout
        sent = 0
        while sent < len(message):
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([], [client.fd], [], remaining)[1]:
                raise TimeoutError("write timeout during pipelined log read")
            try:
                sent += os.write(client.fd, message[sent:])
            except BlockingIOError:
                continue
        replies = {}
        while len(replies) < len(ids):
            while b"\n" in client.pending:
                line, _, rest = client.pending.partition(b"\n")
                client.pending = bytearray(rest)
                for request_id in ids:
                    if request_id not in replies and f"SCDBG1 {request_id} ".encode() in line:
                        replies[request_id] = line
            if len(replies) == len(ids):
                break
            remaining = deadline - time.monotonic()
            if remaining <= 0 or not select.select([client.fd], [], [], remaining)[0]:
                raise TimeoutError("reply timeout during pipelined log read")
            chunk = os.read(client.fd, 4096)
            if not chunk:
                raise ConnectionError("debug link disconnected")
            client.pending.extend(chunk)
        return [debug_client_parse(replies[request_id], request_id) for request_id in ids]

    def read_records(self, limit=2000):
        """Drain the trace ring from the cursor to its end without pausing tracing."""
        records = []
        for _ in range(limit):
            batch = self.pipelined([f"log {self.cursor + offset}" for offset in range(self.LOG_BATCH)])
            for response in batch:
                fields = response.split()
                if fields[0] == "end":
                    self.cursor = int(fields[1])
                    self.trace_file.flush()
                    return records
                if fields[0] == "lost":
                    # Skip ahead rather than restarting at the oldest record, which would stay a ring behind.
                    oldest = int(fields[1])
                    self.cursor = max(oldest, self.newest_end() - self.RESYNC_BACKLOG)
                    self.result["lost_records"].append({"from": records[-1]["seq"] + 1 if records and "seq" in records[-1] else None,
                                                        "to": self.cursor, "host_time": time.time()})
                    records.append({"kind": "lost", "to": self.cursor})
                    break
                sequence, at, kind, duration, value = int(fields[0]), int(fields[1]), fields[2], int(fields[3]), int(fields[4])
                if sequence != self.cursor:
                    break  # overwritten between the requests of this batch: re-read from the cursor
                self.cursor = sequence + 1
                record = {"seq": sequence, "at_us": at, "kind": kind, "duration": duration, "value": value}
                records.append(record)
                if kind.startswith(TRACE_KINDS_KEPT):
                    self.trace_file.write(json.dumps(record) + "\n")
        self.trace_file.flush()
        return records

    RESYNC_BACKLOG = 6  # about two scheduler turns of nav_turn_gap / nav_heap_int / nav_heap_psram

    def newest_end(self):
        """The sequence number the next record will get (a cursor beyond the end answers `end N`)."""
        fields = self.request("log 999999999999").split()
        if fields[0] != "end":
            raise RuntimeError(f"unexpected log reply {fields}")
        return int(fields[1])

    def sync_cursor(self):
        """Start reading at the newest few records, so the idle heap samples just before the input are kept."""
        self.request(self.trace_mode)
        end = self.newest_end()
        self.cursor = max(1, end - self.RESYNC_BACKLOG)
        return self.read_records()

    def screen(self):
        try:
            response = self.request("health")
        except RuntimeError:
            # An ERR reply: older firmware (the pre-plan baseline) has no health command over the emulated link,
            # so screen identity is left to the captures.
            return "unreported"
        for field in response.split():
            if field.startswith("screen="):
                return field[7:]
        # Older firmware (the pre-plan baseline) has no screen field: identity is then left to the captures.
        return "unreported" if response.split() and response.split()[0] == "boot_mode=full" or "trial_health=" in response else None

    def tap(self, x, y):
        self.request("enable 1")
        try:
            self.request(f"input down {x} {y}")
            time.sleep(0.1)
            self.request(f"input up-pointer {x} {y}")
            time.sleep(0.05)
        finally:
            self.request("enable 0")

    def press(self, name):
        self.client.press_button(name)

    def capture(self, name):
        try:
            shot = self.ctx.capture_bmp(self.client, deadline=time.monotonic() + 600)
            (self.ctx.out / f"scenario-{name}.bmp").write_bytes(shot)
            self.ctx.bmp_to_png(shot, self.ctx.out / f"scenario-{name}.png")
            return f"scenario-{name}.png"
        except (OSError, RuntimeError, ValueError, TimeoutError) as error:
            self.result["errors"].append({"capture": name, "error": str(error)})
            return None

    # ---- freeze-and-read-back measurement (firmware that writes trace records faster than the link reads) ----
    def signature(self):
        """Two 128-pixel rows through the centred title band; None while no complete frame is available."""
        captured = False
        try:
            self.request("capture 1")
            captured = True
        except RuntimeError as error:
            if str(error) != "unsupported":
                raise
        try:
            for _ in range(60):
                try:
                    metadata = self.request("snapshot")
                    break
                except RuntimeError as error:
                    if str(error) != "not_ready":
                        raise
                    time.sleep(0.05)
            else:
                return None
            generation, width, _height = map(int, metadata.split())
            return tuple(self.request(f"pixels {generation} {y * width + width // 2 - 64} 128") for y in self.TITLE_ROWS)
        finally:
            if captured:
                self.request("capture 0")

    TITLE_ROWS = (36, 42)

    def read_back(self, stop_seq):
        """Read the frozen ring from its newest record down to `stop_seq` (or the oldest record still held)."""
        end = self.newest_end()
        records = []
        cursor = end - 1
        floor = max(1, stop_seq, end - 256)
        while cursor >= floor:
            cursors = [c for c in range(cursor, max(floor, cursor - self.LOG_BATCH + 1) - 1, -1)]
            done = False
            for response in self.pipelined([f"log {c}" for c in cursors]):
                fields = response.split()
                if fields[0] in ("lost", "end"):
                    done = True
                    break
                record = {"seq": int(fields[0]), "at_us": int(fields[1]), "kind": fields[2], "duration": int(fields[3]),
                          "value": int(fields[4])}
                records.append(record)
                if record["kind"].startswith(TRACE_KINDS_KEPT):
                    self.trace_file.write(json.dumps(record) + "\n")
            if done:
                break
            cursor = cursors[-1] - 1
        self.trace_file.flush()
        records.reverse()
        return records, end

    STABLE_SIGNATURES = 4
    STABLE_SECONDS = 1.5

    def navigate_frozen(self, action, timeout):
        """Act, wait until the title band has changed and then stayed identical for STABLE_SIGNATURES reads and
        STABLE_SECONDS, freeze
        tracing at once and read the ring back.

        The ring keeps the newest 256 records (about 5 s of the pre-plan firmware's trace). The firmware drops records
        while tracing is frozen, so the freeze must come after the request's nav_present/nav_lcd: freezing on the first
        change (a pressed highlight or a partly drawn frame) lost them. nav_present and nav_lcd carry their duration
        since the request, so the evicted nav_origin is not needed. A read-back without the request's nav_present
        resumes tracing and waits for the next stable change."""
        self.request(self.trace_mode)
        start_seq = self.newest_end() - self.RESYNC_BACKLOG
        reference = self.signature()
        action()
        deadline = time.monotonic() + timeout
        records, freezes = [], 0
        origin = present = lcd = None
        candidate, same, since = None, 0, 0.0
        while time.monotonic() < deadline:
            current = self.signature()
            if reference is None:
                reference = current
            if current is None or current == reference:
                candidate, same = None, 0
                time.sleep(0.1)
                continue
            if current != candidate:
                candidate, same, since = current, 1, time.monotonic()
                continue
            same += 1
            if same < self.STABLE_SIGNATURES or time.monotonic() - since < self.STABLE_SECONDS:
                continue
            self.request("trace 0")
            freezes += 1
            window, end = self.read_back(start_seq)
            self.request(self.trace_mode)
            for record in window:
                if record["seq"] >= start_seq + self.RESYNC_BACKLOG:
                    record["after_action"] = True
            records.extend(window)
            for record in window:
                if record["kind"] == "nav_origin" and origin is None and record.get("after_action"):
                    origin = record
                elif record["kind"] == "nav_present" and present is None and record.get("after_action") and (
                        origin is None or record["value"] == origin["duration"]):
                    present = record
            if present is not None:
                lcd = next((record for record in records if record["kind"] == "nav_lcd" and record["value"] == present["value"]), None)
                break
            reference, candidate, same = current, None, 0
            start_seq = end - self.RESYNC_BACKLOG
        return records, origin, present, lcd, freezes

    # ---- one navigation ----
    def navigate(self, label, action, expected_screen, measure=True, timeout=600):
        """Inject one input and follow its trace until the expected screen's first frame was presented."""
        host_start = time.monotonic()
        reached = None
        freezes = None
        if self.freeze and measure:
            records, origin, present, lcd, freezes = self.navigate_frozen(action, timeout)
            deadline = host_start  # skip the streaming loop
        else:
            before = [r for r in self.sync_cursor() if r.get("kind") != "lost"]
            action()
            records = list(before)
            origin = present = lcd = None
            deadline = host_start + timeout
        settle_until = None
        while time.monotonic() < deadline:
            fresh = self.read_records()
            for record in fresh:
                record["after_action"] = True
            records.extend(fresh)
            for record in fresh:
                if record.get("kind") == "nav_origin" and origin is None:
                    origin = record
                elif record.get("kind") == "nav_present" and present is None and (origin is None or record["value"] == origin["duration"]):
                    present = record
                elif record.get("kind") == "nav_lcd" and present is not None and lcd is None and record["value"] == present["value"]:
                    lcd = record
            if present is not None and settle_until is None:
                settle_until = time.monotonic() + 3  # keep collecting heap samples just after the frame
            if settle_until is not None and time.monotonic() >= settle_until:
                reached = self.screen()
                if reached in (expected_screen, "unreported") or time.monotonic() >= settle_until + self.settle_seconds:
                    break
            if present is None:
                time.sleep(0.2)
        if reached is None:
            reached = self.screen()
        placeholder_seconds = None
        if reached == "system_compiling":
            # First visit on a pack-less card (plan Task 4.8): the "compiling" placeholder is presented (and measured
            # above), then the screen reloads once its pack is written. Wait for that reload within settle_seconds.
            compiling_since = time.monotonic()
            while reached == "system_compiling" and time.monotonic() < compiling_since + max(self.settle_seconds, 60):
                time.sleep(1)
                reached = self.screen()
            placeholder_seconds = round(time.monotonic() - compiling_since, 2)
        entry = {"label": label, "expected_screen": expected_screen, "reached_screen": reached,
                 "host_seconds": round(time.monotonic() - host_start, 2)}
        if placeholder_seconds is not None:
            entry["compiling_placeholder_seconds"] = placeholder_seconds
        if freezes is not None:
            entry["method"] = f"freeze-and-read-back ({freezes} freeze(s))"
        if measure:
            entry.update(self.summarise(records, origin, present, lcd))
            self.result["measurements"].append(entry)
        else:
            self.result["navigation"].append(entry)
        self.event("navigation", **entry)
        self.save()
        if reached not in (expected_screen, "unreported"):
            raise RuntimeError(f"{label}: expected screen {expected_screen}, health reports {reached}")
        return entry

    @staticmethod
    def summarise(records, origin, present, lcd):
        request_id = present["value"] if present else (origin["duration"] if origin else None)
        stages = {}
        for record in records:
            if record.get("kind") in ("nav_storage_read", "nav_activate") and record["value"] == request_id:
                stages[record["kind"] + "_us"] = record["duration"]
        summary = {"request_id": request_id,
                   "nav_present_us": present["duration"] if present else None,
                   "nav_lcd_us": lcd["duration"] if lcd else None,
                   **stages}
        window_end = (present["at_us"] if present else None)
        if origin is not None:
            window_start = origin["at_us"]
        else:  # nav_origin lost: the first input record after the action stands in for it
            inputs = [r for r in records if r.get("kind", "").startswith("input_") and r.get("after_action")]
            window_start = inputs[0]["at_us"] if inputs else None
        lost = any(record.get("kind") == "lost" for record in records)
        for kind, name in (("nav_heap_int", "internal"), ("nav_heap_psram", "psram")):
            samples = [r for r in records if r.get("kind") == kind]
            idle = [r for r in samples if window_start is not None and r["at_us"] < window_start]
            during = [r for r in samples if window_start is not None and window_end is not None and window_start <= r["at_us"] <= window_end + 1_000_000]
            summary[f"heap_{name}_free_before"] = idle[-1]["duration"] if idle else None
            summary[f"heap_{name}_free_min_during"] = min(r["duration"] for r in during) if during else None
            summary[f"heap_{name}_samples_during"] = len(during)
            if idle and during:
                summary[f"heap_{name}_drop"] = idle[-1]["duration"] - min(r["duration"] for r in during)
        summary["trace_lost_in_window"] = lost
        return summary

    # ---- steps ----
    def focus_wifi(self):
        # Settings starts without focus; six BOOT presses reach Wi-Fi (same route as the default runner).
        for _ in range(6):
            self.press("boot")
            time.sleep(2.5)

    def measure(self):
        self.navigate("settings first visit", lambda: self.tap(250, 270), "settings")
        self.capture("settings")
        self.focus_wifi()
        self.capture("settings-wifi-focused")
        self.navigate("wifi first visit", lambda: self.press("pwr"), "wifi")
        self.capture("wifi-first")
        self.navigate("wifi-networks first visit", lambda: self.tap(250, 165), "wifi-networks")
        self.capture("wifi-networks-first")
        self.navigate("wifi second visit (Back from wifi-networks)", lambda: self.tap(135, 310), "wifi")
        self.capture("wifi-back")
        self.navigate("wifi-networks second visit", lambda: self.tap(250, 165), "wifi-networks")
        self.navigate("home (from wifi-networks)", lambda: self.tap(225, 310), "home")
        self.capture("home-after-measure")
        self.navigate("settings second visit", lambda: self.tap(250, 270), "settings")
        self.navigate("home (from settings)", lambda: self.tap(225, 310), "home")

    def packs(self):
        """Compiled screen packs (plan Tasks 4.6-4.8): the measure route twice, so every screen opens first through its
        compile (the "compiling" placeholder, then a reload) and then from its pack; `storage status` counters and the
        `info` stack high-water marks (hw_main, hw_sc_storage, hw_sc_compile: bytes never used) around each pass."""
        snapshots = self.result.setdefault("packs", [])

        def snapshot(label):
            entry = {"label": label}
            for name, command in (("storage", "storage status"), ("info", "info")):
                try:
                    entry[name] = self.request(command)
                except (OSError, RuntimeError, ValueError, TimeoutError) as error:
                    entry[name] = f"failed: {type(error).__name__}: {error}"
            snapshots.append(entry)
            self.event("packs_snapshot", **entry)
            self.save()

        def wait_compiles_idle(label, limit_seconds=1800):
            # The checker compiles every screen of a pack-less card in the background over the shared serial link;
            # measuring during that queue times the link, not the loader.
            until = time.monotonic() + limit_seconds
            while time.monotonic() < until:
                try:
                    fields = dict(f.split("=", 1) for f in self.request("storage status").split() if "=" in f)
                except (OSError, RuntimeError, ValueError, TimeoutError):
                    fields = {}
                if fields.get("compile_queued") == "0":
                    self.event("packs_compiles_idle", label=label)
                    return
                time.sleep(20)
            self.event("packs_compiles_idle", label=label, status="timeout")

        def measured(label):
            try:
                self.measure()
            except Exception:
                snapshot(f"failed during {label}")
                raise

        snapshot("before")
        self.settle_seconds = 600  # first visits compile on the emulated device and write packs over the serial link
        measured("first pass")
        self.settle_seconds = 60
        snapshot("after first pass (compiles)")
        wait_compiles_idle("before second pass")
        snapshot("compile queue drained")
        measured("second pass")
        snapshot("after second pass (packs)")

    def parametric(self):
        self.navigate("open Prepare", lambda: self.tap(235, 208), "prepare", timeout=120)
        self.navigate("open movement menu", lambda: self.tap(180, 202), "move", timeout=120)
        self.navigate("open X movement", lambda: self.tap(180, 120), "demo-move-axis", timeout=120)
        self.capture("movement-x")
        self.navigate("return to movement menu", lambda: self.tap(135, 310), "move", timeout=120)
        self.navigate("open Z movement", lambda: self.tap(180, 220), "demo-move-axis", timeout=120)
        self.capture("movement-z")

    def long_bar(self):
        """Capture Settings and return Home on the virtual 640×172 display."""
        width, height = struct.unpack_from("<ii", self.ctx.initial_frame, 18)
        if (width, abs(height)) != (640, 172):
            raise ValueError("Long-bar replay requires a 640×172 framebuffer")
        for label, point, destination in (
            ("open Settings", (480, 112), "settings"),
            ("return Home", (480, 154), "home"),
        ):
            self.navigate(label, lambda: self.tap(*point), destination, measure=False, timeout=120)
            if self.screen() != destination:
                raise RuntimeError(f"Long-bar replay did not reach {destination}")
            self.capture(f"long-bar-{destination}")

    def traffic_tail(self, count=16):
        """The SD/debug multiplexer's last debug-link transfers (both directions), for diagnosing a silent link."""
        traffic = getattr(self.ctx, "debug_traffic", lambda: [])()
        now = time.monotonic()
        return [{"direction": t["direction"], "bytes": t["bytes"], "age_s": round(now - t["time"], 1), "sample": t["sample"][:120]}
                for t in traffic[-count:]]

    def wait_for_boot(self, label, expected, mark, timeout=900):
        """After a restart, wait until the debug link answers with a loaded screen.

        One client is kept while the guest boots (a slow reply is not a dead link); it is replaced only after a
        socket error or three consecutive reply timeouts."""
        deadline = time.monotonic() + timeout
        seen = []
        other_since = None
        timeouts = 0
        while time.monotonic() < deadline:
            time.sleep(5)
            try:
                if self.client is None or timeouts >= 3:
                    self.reconnect(60)
                    timeouts = 0
                self.request("hello")
                timeouts = 0
                screen = self.screen()
            except TimeoutError as error:
                timeouts += 1
                seen.append(f"no reply: {error}"[:80])
                continue
            except (OSError, RuntimeError, ValueError) as error:
                seen.append(f"link error: {type(error).__name__}: {error}"[:80])
                timeouts = 3
                continue
            if not seen or seen[-1] != screen:
                seen.append(screen)
            rebooted = "ESP-ROM:" in "".join(self.ctx.transcript[mark:])
            if screen == expected and rebooted:
                break
            # A different loaded screen that stays for three minutes is the outcome (e.g. a reverted choice).
            if screen in (None, "none"):
                other_since = None
            elif other_since is None:
                other_since = time.monotonic()
            elif time.monotonic() - other_since > 180:
                break
        self.cursor = None
        entry = {"label": label, "expected_screen": expected, "screens_seen": seen[-12:], "reached_screen": seen[-1] if seen else None}
        if entry["reached_screen"] != expected:
            entry["debug_traffic_tail"] = self.traffic_tail()
        self.event("boot", **entry)
        return entry

    def reconnect_probe(self):
        """A fresh client on the running guest must answer: separates a broken reconnect from a guest problem."""
        started = time.monotonic()
        try:
            self.reconnect(60)
            hello = self.request("hello")
            return {"ok": True, "hello": hello[:120], "screen": self.screen(), "seconds": round(time.monotonic() - started, 1)}
        except (OSError, RuntimeError, ValueError, TimeoutError) as error:
            return {"ok": False, "error": f"{type(error).__name__}: {error}", "traffic": self.traffic_tail()}

    def boot_marker(self, start):
        text = "".join(self.ctx.transcript[start:])
        return {"boot_lines": text.count("ESP-ROM:"), "nvs_lines": [line.strip() for line in text.splitlines() if "sc_emu_nvs" in line][-4:]}

    def persist(self):
        result = self.result["persist"]
        result["reconnect_probe"] = self.reconnect_probe()
        self.save()
        self.navigate("open settings (selection)", lambda: self.tap(250, 270), "settings", measure=False)
        self.navigate("open interface chooser", lambda: self.tap(180, 93), "shared-interfaces", measure=False)
        result["chooser_capture"] = self.capture("interface-chooser")
        mark = len(self.ctx.transcript)
        try:
            self.tap(180, 183)  # second entry: the "Universal / small panel" title button (interface.select)
        except (OSError, RuntimeError, TimeoutError) as error:
            # Expected: the firmware saves the choice and restarts, so the last request of the tap gets no reply.
            result["select_tap_reply"] = f"{type(error).__name__}: {error}"
        result["after_select"] = self.wait_for_boot("boot after interface.select", "universal-small-home", mark)
        result["after_select"].update(self.boot_marker(mark))
        result["after_select_capture"] = self.capture("after-select")
        self.save()
        mark = len(self.ctx.transcript)
        with socket.create_connection(("127.0.0.1", self.ctx.monitor_port), 5) as monitor:
            monitor.sendall(b"system_reset\n")
            time.sleep(1)
        result["after_reset"] = self.wait_for_boot("boot after QEMU system_reset", "universal-small-home", mark)
        result["after_reset"].update(self.boot_marker(mark))
        result["after_reset_capture"] = self.capture("after-reset")
        result["selection_persisted"] = all(result[key]["reached_screen"] == "universal-small-home" and result[key]["boot_lines"] >= 1
                                            for key in ("after_select", "after_reset"))
        self.save()

    def run(self):
        for step in self.steps:
            started = time.monotonic()
            try:
                getattr(self, step.replace("-full", "").replace("-freeze", ""))()
                self.event("step", scenario_step=step, status="done", seconds=round(time.monotonic() - started, 1))
            except (OSError, RuntimeError, ValueError, TimeoutError) as error:
                self.result["errors"].append({"step": step, "error": f"{type(error).__name__}: {error}"})
                self.event("step", scenario_step=step, status="failed", error=str(error))
                self.save()
                break
        transcript = "".join(line for line in self.ctx.transcript if not line.startswith(("MONITOR", "GDB")))
        lines = [line.strip()[:300] for line in transcript.splitlines()
                 if any(word in line.lower() for word in ("revision", "manifest", "digest"))]
        self.result["guest_log_keyword_lines"] = lines[:50]
        # ESP-IDF's bootloader ("boot: chip revision") and esptool ("SHA digest in image updated") use these words too;
        # the application's own lines are the ones that matter for the removed revision machinery.
        self.result["application_keyword_lines"] = [line for line in lines
                                                    if " boot: " not in line and "SHA digest in image" not in line][:50]
        self.save()
        self.trace_file.close()
        self.event("result", errors=len(self.result["errors"]), application_keyword_lines=len(self.result["application_keyword_lines"]),
                   persisted=self.result["persist"].get("selection_persisted"))
        return self.client


def run(ctx, argument):
    steps = [step for step in (argument or "measure").split(",") if step]
    for step in steps:
        if step not in ("measure", "measure-full", "measure-freeze", "measure-freeze-full", "persist", "parametric-freeze-full",
                        "packs", "packs-freeze", "long_bar"):
            raise ValueError(f"unknown scenario step {step}")
    return Scenario(ctx, steps).run()
