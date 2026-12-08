"""Emulation-only scenario (QEMU, never hardware): the Wasm screen compiler (compiled-screens plan Task 6.4 Step 1).

Run with `--extra-config CONFIG_SC_SCREEN_COMPILER_WASM=y`; the staged card carries data/system/screen-compiler-v1.wasm.
Argument: comma-separated screen paths below data/screens/src/ (default `demo/home.yaml`). For each path the scenario sends
`compile PATH`, then reads `storage status` every 5 s until the compile counters move or 30 minutes pass, and records the
compiler fields (load/job ms, pages, runtime bytes, free PSRAM) and whether the console stayed responsive. Emulated times say
nothing about the round board's speed; they show whether the job completes and how the console behaves meanwhile.
"""
import time

KEYS = ("compile_last_ms", "compiler", "compiler_loaded", "compiler_loads", "compiler_jobs", "compiler_load_ms", "compiler_last_ms",
        "compiler_max_ms", "compiler_pages", "compiler_runtime_bytes", "compiler_peak_runtime_bytes", "compiler_error",
        "compiler_traps", "compiler_missing", "psram_free", "psram_min_free", "compiles_ok", "compiles_failed", "compile_queued")


def fields(reply):
    out = {}
    for part in str(reply).split():
        if "=" in part:
            key, value = part.split("=", 1)
            out[key] = int(value) if value.lstrip("-").isdigit() else value
    return out


def run(ctx, argument):
    client = ctx.client
    paths = [p for p in (argument or "demo/home.yaml").split(",") if p]
    try:
        before = fields(client.request("storage status"))
        ctx.event("compiler_scenario_before", **{k: before.get(k) for k in KEYS})
    except Exception as error:
        ctx.event("compiler_scenario_before", error=str(error))
        before = {}
    for path in paths:
        done0 = before.get("compiles_ok", 0) + before.get("compiles_failed", 0)
        started = time.monotonic()
        misses = 0
        now = before
        finished = False
        try:
            reply = str(client.request("compile " + path))
        except Exception as error:
            ctx.event("compiler_scenario_compile", path=path, error=str(error))
            continue
        while time.monotonic() - started < 1800:
            time.sleep(5)
            try:
                now = fields(client.request("storage status"))
            except Exception as error:
                misses += 1
                ctx.event("compiler_scenario_console_miss", path=path, t=round(time.monotonic() - started, 1), error=str(error))
                continue
            if now.get("compiles_ok", 0) + now.get("compiles_failed", 0) > done0 and not now.get("compile_queued"):
                finished = True
                break
        ctx.event("compiler_scenario_result", path=path, reply=reply, finished=finished, hardware=False,
                  wall_s=round(time.monotonic() - started, 1), console_misses=misses, **{k: now.get(k) for k in KEYS})
        before = now
    return client
