"""Emulation-only scenario (QEMU, never hardware): load and run the minimal Wasm plugin guest.

Needs the plugin-hello interface (demos/plugin-hello) staged as the only interface and the
CONFIG_SC_DEBUG_TRUSTED_PLUGIN_* options naming its package, plugin id and SHA-256. Steps (screenshots only): Home, activate "Start
plugin", screenshot of the guest scene, one pointer tap, screenshot again, Back (retire), screenshot.
"""
import time


def shot(ctx, name):
    bmp = ctx.capture_bmp(ctx.client, deadline=time.monotonic() + 120)
    path = ctx.out / f"plugin-{name}.bmp"
    path.write_bytes(bmp)
    try:
        ctx.bmp_to_png(bmp, ctx.out / f"plugin-{name}.png")
    except Exception as error:  # the BMP stays authoritative
        ctx.event("plugin_png_failed", name=name, error=str(error))
    return len(bmp)


def run(ctx, argument):
    """Timing-based: the debug `info` reply carries no screen name, so the screenshots are the evidence."""
    client = ctx.client
    result = {}
    try:
        time.sleep(3)
        result["home_bytes"] = shot(ctx, "0-home")
        client.request("enable 1")
        client.request("input activate")
        time.sleep(8)
        result["scene_bytes"] = shot(ctx, "1-plugin-scene")
        client.request("input down 180 180")
        client.request("input up-pointer 180 180")
        time.sleep(4)
        result["tap_bytes"] = shot(ctx, "2-after-tap")
        client.request("input back")
        time.sleep(4)
        result["back_bytes"] = shot(ctx, "3-after-back")
        result["captured"] = True
    except Exception as error:
        result["captured"] = False
        result["error"] = str(error)
    ctx.event("plugin_hello_scenario", hardware=False, **result)
    return client
