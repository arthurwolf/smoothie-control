"""Verify that the firmware interface catalogue opens details and restores its list."""

import json
import struct
import time
from hashlib import sha256

READ_ONLY_RECOVERY = "read-only-recovery"
RECOVERY_SHELL_MODES = ("recovery-back", "empty-recovery", READ_ONLY_RECOVERY)
INVALID_ENTRY_MODES = ("invalid-entry", "invalid-entry-dismiss")


def stage_catalogue(sd_root, *, mode=""):
    """Keep the SD fixture small enough to isolate catalogue navigation from package compilation."""
    if mode == "empty-recovery":
        (sd_root / "data/screens/src").mkdir(parents=True)
        return
    for package_id, title in (("demo", "Recovery fixture home"), ("universal-small", "Second recovery fixture")):
        folder = sd_root / "data/screens/src" / package_id
        folder.mkdir(parents=True)
        (folder / "package.yaml").write_text(json.dumps({
            "schema_version": "0.1", "package_id": package_id, "package_version": "1", "entry_screen": "home.yaml",
        }))
        interface = {
            "schema_version": "0.1", "id": package_id, "title": title,
            "description": "Machine-disabled fixture for testing the firmware interface chooser.",
        }
        if mode in RECOVERY_SHELL_MODES or (mode in INVALID_ENTRY_MODES and package_id == "universal-small"):
            del interface["description"]
        (folder / "interface.yaml").write_text(json.dumps(interface))
        (folder / "home.yaml").write_text(json.dumps({
            "schema_version": "0.1", "id": f"recovery-fixture-{package_id}", "title": title,
            "root": {"kind": "text", "id": "home-heading", "text": title},
        }))


def disable_builtin_fallback(work):
    # Only the dispatcher's private build copy bypasses the embedded fallback.
    cmake = work / "firmware/components/sc_platform/CMakeLists.txt"
    source = cmake.read_text()
    definition = "        target_compile_definitions(${COMPONENT_LIB} PUBLIC SC_EMBEDDED_DEMO=1)\n"
    if source.count(definition) != 1:
        raise RuntimeError("Recovery fixture could not locate the embedded demo definition")
    cmake.write_text(source.replace(definition, "", 1))


def run(ctx, argument):
    if argument not in ("", "round-touch", *INVALID_ENTRY_MODES, *RECOVERY_SHELL_MODES):
        raise ValueError(f"Unknown recovery chooser scenario: {argument}")
    if ctx.sd_root is None:
        raise RuntimeError("Recovery chooser replay requires a staged SD catalogue")
    source_root = ctx.sd_root / "data/screens/src"
    if argument == "empty-recovery":
        if any(source_root.iterdir()):
            raise RuntimeError("Empty recovery replay requires a card without interface folders")
    else:
        for folder in ("demo", "universal-small"):
            if not (source_root / folder / "package.yaml").is_file():
                raise RuntimeError(f"Recovery chooser replay is missing SD package {folder}")
    client = ctx.client
    width, signed_height = struct.unpack_from("<ii", ctx.initial_frame, 18)
    height = abs(signed_height)
    if argument == "round-touch" and (width, height) != (360, 360):
        raise RuntimeError("The round-touch coordinates require the 360×360 fixture")

    def capture(name, *, different_from=None):
        # A full screenshot shares the TCP tunnel with emulated SD traffic.
        # Give each readback enough time, without repeating the input.
        for attempt in range(2 if different_from is not None else 1):
            image = ctx.capture_bmp(client, deadline=time.monotonic() + 180)
            ctx.event("recovery_chooser_capture", stage=name, attempt=attempt + 1,
                      sha256=sha256(image).hexdigest())
            if image != different_from:
                break
        ctx.bmp_to_png(image, ctx.out / f"recovery-chooser-{name}.png")
        return image

    def action(command):
        response = client.request(command)
        ctx.event("recovery_chooser_input", command=command, response=response)
        # Give the scheduler and the display refresh a turn after input admission.
        time.sleep(1)

    def tap(x, y):
        action(f"input down {x} {y}")
        action(f"input up-pointer {x} {y}")

    def record_navigation():
        client.request("trace 0")
        cursor = 0
        deadline = time.monotonic() + 60
        for _ in range(258):
            response = client.request(f"log {cursor}", deadline=deadline)
            ctx.event("recovery_chooser_navigation", response=response)
            fields = response.split()
            if fields[0] == "end":
                break
            cursor = int(fields[1]) if fields[0] == "lost" else int(fields[0]) + 1

    client.request("enable 1")
    try:
        health = client.request("health")
        if argument in RECOVERY_SHELL_MODES:
            if "screen=none" not in health.split():
                raise RuntimeError(f"Recovery fixture unexpectedly loaded a screen: {health}")
            recovery = capture("recovery")
            if argument == READ_ONLY_RECOVERY:
                try:
                    client.request("fs mkdir /recovery-write-probe")
                except RuntimeError as error:
                    if str(error) != "storage_read_only":
                        raise
                else:
                    raise RuntimeError("The firmware accepted a write to the read-only card")
                action("input next")
                action("input activate")
                retried = capture("recovery-readonly-retry")
                if retried != recovery:
                    retried = capture("recovery-readonly-retry-settled")
                if retried != recovery or "screen=none" not in client.request("health").split():
                    raise RuntimeError("Read-only content retry did not return to the recovery shell")
                if (ctx.sd_root / "recovery-write-probe").exists():
                    raise RuntimeError("Read-only probe unexpectedly changed the staged card")
            action("input activate")
            if argument == "empty-recovery":
                empty_notice = capture("recovery-empty-catalogue", different_from=recovery)
                if empty_notice == recovery or "screen_catalogue=0" not in client.request("health").split():
                    raise RuntimeError("Choose interface did not return the empty catalogue notice")
                action("input next")
                action("input next")
                action("input activate")
                diagnostic = capture("recovery-empty-diagnostic", different_from=empty_notice)
                if diagnostic in (recovery, empty_notice):
                    raise RuntimeError("Show last error did not open the empty diagnostic view")
                action("input back")
                if capture("recovery-after-empty-diagnostic", different_from=diagnostic) != empty_notice:
                    raise RuntimeError("Back from the empty diagnostic did not restore the empty catalogue notice")
                ctx.event("recovery_chooser_empty_return_passed", width=width, height=height, hardware=False)
                return client
            catalogue = capture("recovery-list", different_from=recovery)
            if catalogue == recovery or "screen_catalogue=1" not in client.request("health").split():
                raise RuntimeError("Choose interface did not open the recovery catalogue")
            action("input activate")
            details = capture("recovery-invalid-details", different_from=catalogue)
            if details in (recovery, catalogue):
                raise RuntimeError("The invalid catalogue entry did not open details")
            action("input back")
            if capture("recovery-restored-list", different_from=details) != catalogue:
                raise RuntimeError("Back from invalid details did not restore the catalogue")
            action("input back")
            if capture("recovery-restored-shell", different_from=catalogue) != recovery:
                raise RuntimeError("Back from the catalogue did not restore the recovery shell")
            health = client.request("health").split()
            if "screen_catalogue=0" not in health or "screen=none" not in health:
                raise RuntimeError(f"Catalogue did not retire to the recovery shell: {health}")
            for name, exit_command in (("button", "input activate"), ("panel-back", "input back")):
                action("input next")
                action("input next")
                action("input activate")
                diagnostic = capture(f"recovery-diagnostic-{name}", different_from=recovery)
                if diagnostic in (recovery, catalogue, details):
                    raise RuntimeError("Show last error did not open a distinct diagnostic view")
                action(exit_command)
                if capture(f"recovery-after-diagnostic-{name}", different_from=diagnostic) != recovery:
                    raise RuntimeError(f"Leaving the diagnostic with {name} did not restore recovery")
            ctx.event("recovery_chooser_shell_return_passed", width=width, height=height, hardware=False,
                      read_only=argument == READ_ONLY_RECOVERY)
            return client
        ready_by = time.monotonic() + 90
        ready = {"screen=recovery-fixture-demo", "screen_interface_trial=0",
                 "screen_stack_depth=1", "screen_interface_entry=recovery-fixture-demo"}
        while not ready.issubset(health.split()) and time.monotonic() < ready_by:
            time.sleep(0.5)
            health = client.request("health")
        if not ready.issubset(health.split()):
            raise RuntimeError(f"Recovery chooser replay did not complete fixture Home startup: {health}")
        warning_catalogue = None
        if argument == "invalid-entry":
            # The startup warning opens the catalogue without a detour through Home.
            warning = capture("catalogue-warning")
            action("input activate")
            warning_catalogue = capture("catalogue-from-warning", different_from=warning)
            if warning_catalogue == warning or "screen_catalogue=1" not in client.request("health").split():
                raise RuntimeError("View interfaces did not open the firmware catalogue")
            action("input back")
            home = capture("home", different_from=warning_catalogue)
            restored = client.request("health").split()
            if home in (warning, warning_catalogue) or not ready.union({"screen_catalogue=0"}).issubset(restored):
                raise RuntimeError("Back from the catalogue did not restore Home")
        elif argument == "invalid-entry-dismiss":
            warning = capture("catalogue-warning")
            action("input next")
            dismissal = capture("catalogue-warning-dismiss-focused", different_from=warning)
            if dismissal == warning:
                raise RuntimeError("Next did not move focus to Dismiss")
            action("input activate")
            home = capture("home", different_from=dismissal)
            restored = client.request("health").split()
            if home in (warning, dismissal) or not ready.union({"screen_catalogue=0"}).issubset(restored):
                raise RuntimeError("Dismiss did not restore Home without opening the catalogue")
        else:
            home = capture("home")
        client.request("trace navigation")
        action("input back")
        # Freeze the ring before transferring the image. Slow emulator turns can otherwise evict the input evidence.
        record_navigation()
        health = client.request("health")
        ctx.event("recovery_chooser_after_back", health=health)
        if "screen_catalogue=1" not in health.split():
            raise RuntimeError(f"Back on the interface entry did not open the firmware catalogue: {health}")
        first = capture("list", different_from=home)
        if first == home:
            raise RuntimeError("The firmware opened the catalogue but the display still shows Home")
        if warning_catalogue is not None and first != warning_catalogue:
            raise RuntimeError("Home Back and the startup warning opened different catalogue states")
        action("input next")
        focused = capture("next", different_from=first)
        if focused == first:
            raise RuntimeError("Next did not move catalogue focus")
        if argument == "round-touch":
            tap(180, 142)
        else:
            action("input activate")
        details = capture("details", different_from=focused)
        if details in (home, first, focused):
            raise RuntimeError("Selecting the focused row did not open its details")
        # Back has the same meaning for usable and invalid catalogue rows.
        if argument == "round-touch":
            tap(180, 256)
        else:
            action("input back")
        if capture("restored-list", different_from=details) != focused:
            raise RuntimeError("Returning from details did not restore catalogue focus and position")
        if argument == "round-touch":
            tap(180, 285)
        else:
            action("input back")
        if capture("restored-entry", different_from=focused) != home:
            raise RuntimeError("Back did not restore the interface entry")
        ctx.event("recovery_chooser_passed", width=width, height=height, hardware=False,
                  invalid_entry=argument in INVALID_ENTRY_MODES, warning_dismissed=argument == "invalid-entry-dismiss")
    finally:
        client.request("enable 0")
    return client
