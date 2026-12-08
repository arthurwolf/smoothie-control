"""Emulation-only scenario (QEMU, never hardware): load and run the minimal Wasm plugin guest.

Needs the plugin-hello interface (demos/plugin-hello) staged as the only interface and the
CONFIG_SC_DEBUG_TRUSTED_PLUGIN_* options naming its package, plugin id and SHA-256. Steps (screenshots only): Home, activate "Start
plugin", screenshot of the guest scene (shows the denied sound and machine replies), one pointer tap, screenshot again, Back (retire), reload, Back.
"""
import time


def shot(ctx, name, bmp=None):
    if bmp is None:
        bmp = ctx.capture_bmp(ctx.client)
    path = ctx.out / f"plugin-{name}.bmp"
    path.write_bytes(bmp)
    try:
        ctx.bmp_to_png(bmp, ctx.out / f"plugin-{name}.png")
    except Exception as error:  # the BMP stays authoritative
        ctx.event("plugin_png_failed", name=name, error=str(error))
    return len(bmp)


def run(ctx, argument):
    """Timing-based: the debug `info` reply carries no screen name, so the screenshots are the evidence."""
    if ctx.sd_root is None:
        raise RuntimeError("Plugin fixture needs a staged SD card")
    client = ctx.client
    result = {}
    try:
        # The runner has already captured Home through the shared SD/UART link.
        result["home_bytes"] = shot(ctx, "0-home", ctx.initial_frame)
        client.request("enable 1")
        client.request("input activate")
        time.sleep(20)  # load, init and the two denied-permission replies (sound, machine) settle
        result["scene_bytes"] = shot(ctx, "1-plugin-scene")
        if (ctx.out / "plugin-0-home.bmp").read_bytes() == (ctx.out / "plugin-1-plugin-scene.bmp").read_bytes():
            raise RuntimeError("Plugin activation left the entry frame unchanged")
        client.request("input down 180 180")
        client.request("input up-pointer 180 180")
        time.sleep(4)
        result["tap_bytes"] = shot(ctx, "2-after-tap")
        # More requests than the module's total page limit ensure a refusal is exercised.
        for _ in range(34):
            client.request("input next")
            time.sleep(2)
        time.sleep(6)
        result["grow_bytes"] = shot(ctx, "2b-after-grow")
        client.request("input back")
        time.sleep(4)
        result["back_bytes"] = shot(ctx, "3-after-back")
        client.request("enable 1")
        client.request("input activate")
        time.sleep(8)
        result["reload_bytes"] = shot(ctx, "4-reload-scene")
        client.request("input back")
        time.sleep(4)
        result["reload_back_bytes"] = shot(ctx, "5-reload-back")
        result["captured"] = True
    except Exception as error:
        result["captured"] = False
        result["error"] = str(error)
        ctx.event("plugin_hello_scenario", hardware=False, **result)
        raise
    ctx.event("plugin_hello_scenario", hardware=False, **result)
    return client
