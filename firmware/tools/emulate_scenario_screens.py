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
persist  Settings -> Choose interface -> the second listed interface ("interface.select" from the shared
         chooser screen; the firmware saves the choice and restarts), then a QEMU monitor `system_reset`,
         checking after each boot which entry screen is shown.

Results go to `scenario-result.json` and `scenario-trace.jsonl` in the output folder and as JSONL
events on stdout (the receipt keeps those even when outputs are not fetched). A failed step is recorded
and the scenario continues or stops without raising, so the outputs of a partial run are still returned.
"""
import json
import socket
import time

TRACE_KINDS_KEPT = ("nav_", "input_", "frame_complete", "frame_submit", "content_decode", "core_decode", "storage_read", "activate")


class Scenario:
    def __init__(self, ctx, steps):
        self.ctx = ctx
        self.steps = steps
        self.client = ctx.client
        self.cursor = None
        self.trace_file = (ctx.out / "scenario-trace.jsonl").open("a")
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

    def read_records(self, limit=2000):
        """Drain the trace ring from the cursor to its end without pausing tracing."""
        records = []
        for _ in range(limit):
            response = self.request(f"log {self.cursor}")
            fields = response.split()
            if fields[0] == "end":
                self.cursor = int(fields[1])
                return records
            if fields[0] == "lost":
                self.result["lost_records"].append({"from": self.cursor, "to": int(fields[1]), "host_time": time.time()})
                records.append({"kind": "lost", "from": self.cursor, "to": int(fields[1])})
                self.cursor = int(fields[1])
                continue
            sequence, at, kind, duration, value = int(fields[0]), int(fields[1]), fields[2], int(fields[3]), int(fields[4])
            self.cursor = sequence + 1
            record = {"seq": sequence, "at_us": at, "kind": kind, "duration": duration, "value": value}
            records.append(record)
            if kind.startswith(TRACE_KINDS_KEPT):
                self.trace_file.write(json.dumps(record) + "\n")
        self.trace_file.flush()
        return records

    def sync_cursor(self):
        self.request("trace navigation")
        if self.cursor is None:
            self.cursor = 0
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
        for command in ("enable 1", f"input down {x} {y}", f"input up-pointer {x} {y}", "enable 0"):
            self.request(command)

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

    # ---- one navigation ----
    def navigate(self, label, action, expected_screen, measure=True, timeout=600):
        """Inject one input and follow its trace until the expected screen's first frame was presented."""
        before = [r for r in self.sync_cursor() + self.read_records() if r.get("kind") != "lost"]
        host_start = time.monotonic()
        action()
        records = list(before)
        origin = present = lcd = None
        reached = None
        deadline = host_start + timeout
        settle_until = None
        while time.monotonic() < deadline:
            fresh = self.read_records()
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
                if reached in (expected_screen, "unreported") or time.monotonic() >= settle_until + 60:
                    break
            if present is None:
                time.sleep(0.2)
        if reached is None:
            reached = self.screen()
        entry = {"label": label, "expected_screen": expected_screen, "reached_screen": reached,
                 "host_seconds": round(time.monotonic() - host_start, 2)}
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
        window_start = (origin["at_us"] if origin else None)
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

    def wait_for_boot(self, label, expected, mark, timeout=900):
        """After a restart, reconnect and wait until the debug link answers with a loaded screen."""
        deadline = time.monotonic() + timeout
        seen = []
        other_since = None
        while time.monotonic() < deadline:
            time.sleep(5)
            try:
                self.reconnect(30)
                screen = self.screen()
            except (OSError, RuntimeError, ValueError, TimeoutError) as error:
                seen.append(f"no reply: {type(error).__name__}")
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
        self.event("boot", **entry)
        return entry

    def boot_marker(self, start):
        text = "".join(self.ctx.transcript[start:])
        return {"boot_lines": text.count("ESP-ROM:"), "nvs_lines": [line.strip() for line in text.splitlines() if "sc_emu_nvs" in line][-4:]}

    def persist(self):
        result = self.result["persist"]
        self.navigate("open settings (selection)", lambda: self.tap(250, 270), "settings", measure=False)
        self.navigate("open interface chooser", lambda: self.tap(180, 93), "shared-interfaces", measure=False)
        result["chooser_capture"] = self.capture("interface-chooser")
        mark = len(self.ctx.transcript)
        self.tap(180, 183)  # second entry: the "Universal / small panel" title button (interface.select)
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
                getattr(self, step)()
                self.event("step", scenario_step=step, status="done", seconds=round(time.monotonic() - started, 1))
            except (OSError, RuntimeError, ValueError, TimeoutError) as error:
                self.result["errors"].append({"step": step, "error": f"{type(error).__name__}: {error}"})
                self.event("step", scenario_step=step, status="failed", error=str(error))
                self.save()
                break
        transcript = "".join(line for line in self.ctx.transcript if not line.startswith(("MONITOR", "GDB")))
        self.result["guest_log_keyword_lines"] = [line.strip()[:300] for line in transcript.splitlines()
                                                  if any(word in line.lower() for word in ("revision", "manifest", "digest"))][:50]
        self.save()
        self.trace_file.close()
        self.event("result", errors=len(self.result["errors"]), keyword_lines=len(self.result["guest_log_keyword_lines"]),
                   persisted=self.result["persist"].get("selection_persisted"))
        return self.client


def run(ctx, argument):
    steps = [step for step in (argument or "measure").split(",") if step]
    for step in steps:
        if step not in ("measure", "persist"):
            raise ValueError(f"unknown scenario step {step}")
    return Scenario(ctx, steps).run()
