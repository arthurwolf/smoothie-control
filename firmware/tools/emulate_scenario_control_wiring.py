"""Verify the real startup control settings path with the isolated virtual SD card."""

import socket
import time


def readback(client, expected, timeout=360):
    deadline = time.monotonic() + timeout
    reply = ""
    while time.monotonic() < deadline:
        try:
            reply = client.request("health")
            fields = dict(field.split("=", 1) for field in reply.split() if "=" in field)
            if (fields.get("control_scheme") == "none" and fields.get("control_settings") == expected
                    and fields.get("screen") not in (None, "none")):
                return
        except (OSError, RuntimeError, ValueError):
            pass  # UART may be unavailable while the reset is in progress.
        time.sleep(2)
    raise RuntimeError(f"Expected boot control settings {expected}: {reply}")


def run(ctx, _argument):
    if ctx.sd_root is None:
        raise RuntimeError("Control settings require the writable virtual SD card")
    client = ctx.client
    readback(client, "legacy")
    path = ctx.sd_root / "controls.yaml"
    if path.exists():
        raise RuntimeError("The clean virtual SD fixture unexpectedly has a controls file")
    path.write_text("version: 1\ncontrols:\n  scheme: none\n", encoding="utf-8")
    started = len(ctx.transcript)
    with socket.create_connection(("127.0.0.1", ctx.monitor_port), 5) as monitor:
        monitor.sendall(b"system_reset\n")
        time.sleep(1)
    readback(client, "explicit")
    if "ESP-ROM:" not in "".join(ctx.transcript[started:]):
        raise RuntimeError("The emulator did not report a new guest boot")
    ctx.event("control_wiring_reboot_readback", initial_settings="legacy", restarted_settings="explicit", scheme="none", hardware=False)
    return client
