"""Check a screen context touch hold through the emulated panel event queue."""

import time


def screen(client):
    for field in client.request("health").split():
        if field.startswith("screen="):
            return field.split("=", 1)[1]
    raise RuntimeError("No active screen reported by the emulated panel")


def wait_for_screen(client, expected):
    deadline = time.monotonic() + 60
    while time.monotonic() < deadline:
        if screen(client) == expected:
            return
        time.sleep(0.25)
    raise RuntimeError(f"Emulated panel did not show {expected}")


def run(ctx, argument):
    if argument:
        raise ValueError("Context menu scenario takes no arguments")
    client = ctx.client
    origin = screen(client)
    client.request("enable 1")
    try:
        client.request("input down 180 180")
        wait_for_screen(client, "screen_context")
        client.request("input up-pointer 180 180")
        if screen(client) != "screen_context":
            raise RuntimeError("Releasing the touch activated a menu or origin control")
        client.request("input back")
        wait_for_screen(client, origin)
        ctx.event("context_menu_touch_passed", origin=origin, restored=True, hardware=False)
    finally:
        client.request("enable 0")
    return client
