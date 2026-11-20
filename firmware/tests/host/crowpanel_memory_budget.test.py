#!/usr/bin/env python3
"""Regression guard for the CrowPanel Advance 5.0 screen-switch memory bound.

Measured on the board: every newly visited screen retained about 1 MiB of PSRAM (a 90 KiB YAML source decodes to
roughly 14x its size) because the decoded-screen cache was bounded in source bytes only and kept six entries. After
ten switches the 8 MB PSRAM was exhausted. The board overlay must keep the retained decoded screens, the compiled
documents and the read-ahead bytes inside a fixed share of PSRAM, and must not decode neighbours ahead.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
EXPANSION = 15                    # decoded bytes per source byte, rounded up from the measured ~14x (65 KB source, 0.92 MB)
PSRAM_FREE_AFTER_BOOT = 4 << 20   # measured free PSRAM at the first screen (about 4.3 MB)
RETAINED_SHARE = 0.75             # at most this share of it may be held by caches; the rest is decode headroom


def values(path):
    found = {}
    for line in path.read_text().splitlines():
        match = re.fullmatch(r"CONFIG_(\w+)=(.*)", line.strip())
        if match:
            found[match.group(1)] = match.group(2)
    return found


def main():
    overlay = values(ROOT / "sdkconfig.crowpanel-advance-50.defaults")
    entries = int(overlay["SC_DEFINITION_CACHE_ENTRIES"])
    source = int(overlay["SC_DEFINITION_CACHE_SOURCE_BYTES"])
    compiled = int(overlay["SC_DEFINITION_CACHE_COMPILED_BYTES"])
    prefetch = int(overlay["SC_PREFETCH_CACHE_BYTES"])
    problems = []
    # Measured radio-start failure: 1,700-byte DMA allocation with only 1,767
    # internal bytes free. Bound static Wi-Fi buffers independently of PSRAM caches.
    rx = int(overlay.get("ESP_WIFI_STATIC_RX_BUFFER_NUM", "16"))
    tx = int(overlay.get("ESP_WIFI_STATIC_TX_BUFFER_NUM", "16"))
    radio_buffers = (rx + tx) * 1700
    if radio_buffers > 16384:
        problems.append(f"static Wi-Fi buffers need about {radio_buffers} internal bytes; budget is 16384")
    if int(overlay.get("ESP_WIFI_RX_BA_WIN", "6")) > rx:
        problems.append("Wi-Fi RX block-ack window exceeds the static receive buffer count")
    if entries > 2:
        problems.append(f"definition cache keeps {entries} screens; at most 2 fit")
    retained = source * EXPANSION + compiled + prefetch
    if retained > PSRAM_FREE_AFTER_BOOT * RETAINED_SHARE:
        problems.append(f"worst-case retained cache {retained} bytes exceeds {int(PSRAM_FREE_AFTER_BOOT * RETAINED_SHARE)}")
    if overlay.get("SC_PREFETCH_DECODE_AHEAD") != "n":
        problems.append("decode-ahead must stay off: each decoded neighbour costs about 1 MiB of PSRAM")
    kconfig = (ROOT / "Kconfig.projbuild").read_text()
    for symbol, default in (("SC_DEFINITION_CACHE_ENTRIES", "6"), ("SC_DEFINITION_CACHE_SOURCE_BYTES", "1048576"),
                            ("SC_DEFINITION_CACHE_COMPILED_BYTES", "524288")):
        if not re.search(rf"config {symbol}\n(?:    .*\n)*?    default {default}\n", kconfig):
            problems.append(f"{symbol} default must stay {default} so other boards keep the core's behaviour")
    for problem in problems:
        print("FAIL:", problem)
    print("crowpanel memory budget:", "FAIL" if problems else "ok", f"(worst-case retained {retained} bytes)")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
