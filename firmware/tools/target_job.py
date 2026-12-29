#!/usr/bin/env python3
"""Pinned ESP32-S3 build inside a hash-verified ni-build whole-job snapshot.

Dependency and compiler work occurs on ni-vm only. Never opens a device, flashes,
connects to a controller, or edits the authoritative source tree.
"""
import contextlib
import hashlib
import fcntl
import json
import os
from pathlib import Path
import shutil
import signal
import shlex
import threading
import time
import traceback
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
import struct
import zlib
import re


def event(step, **fields):
    print(json.dumps({"type": "progress", "step": step, **fields}), flush=True)


SDK_TEST_NAMES = (
    "terminal queue reservation survives normal saturation",
    "accepted commit cannot become a cancelled transaction",
    "real capability allocator owns and releases DMA queue storage",
    "optional cache allocation failure preserves the global boundary",
    "diagnostics bound recent records and redact credential identities",
    "real FreeRTOS executor drains accepted work before shutdown",
    "SDK endpoint validation follows compiled network capabilities",
    "target mbedTLS authenticates approval and revokes changed fields",
    "headless LVGL paints production color clipping and circle mask",
    "headless LVGL preserves icon size and centers antialiased button text",
    "narrow icon buttons preserve a readable single-line caption beside key hints",
    "partial title repaint preserves every glyph across narrow damage regions",
    "headless LVGL paints engine decorations with exact alpha and bounded partial repaint",
    "removing a request notification restores the underlying pixels",
    "headless LVGL breaks, clamps, ellipsizes and aligns authored text like its measurement",
    "headless LVGL draws arcs as pies, closes polylines and anchors canvas text",
    "headless LVGL colours components from the theme and paints no surface nobody authored",
    "headless LVGL paints actual recovery shell without SD fonts",
    "missing SD fonts fail admission while compiled recovery remains usable",
    "file names use equal advances for narrow and wide letters",
    "compiled recovery Montserrat faces retain their symbol fallbacks",
    "corrupt SD font mappings recover before valid fonts load",
    "headless LVGL masks secret text inputs",
    "nested screen validation stays within the storage worker stack budget",
    "deeper screen validation stays within the storage worker stack budget",
    "maximum depth screen validation stays within the storage worker stack budget",
    "headless LVGL paints the authored probe review and keeps Stop available",
    "probe preferences require a fresh tool after each connection",
    "probe projection bounds live geometry for every routine",
    "probe travel retains the measured map during withdrawal",
)


def validate_sdk_transcript(text):
    """A green subset is not an executed suite: require every linked case once."""
    for name in SDK_TEST_NAMES:
        if text.count(":" + name + ":PASS") != 1:
            raise RuntimeError("SDK test missing, duplicated or failed: " + name)
    summary = str(len(SDK_TEST_NAMES)) + " Tests 0 Failures 0 Ignored"
    if summary not in text or "SC_PLATFORM_UNITY_FINISHED" not in text or ":FAIL" in text:
        raise RuntimeError("SDK test aggregate or terminal marker is invalid")


def write_render_preview(transcript, output):
    rows = []
    for line in transcript.splitlines():
        if not line.startswith("SC_RENDER_ROW "):
            continue
        fields = line.split()
        if int(fields[1]) != len(rows) or len(rows) >= 360:
            raise ValueError("Invalid renderer preview row order")
        row = bytearray()
        for field in fields[2:]:
            count, color = field.split(":")
            count, color = int(count), int(color, 16)
            if not 0 < count <= 360 or not 0 <= color <= 65535 or len(row) + count*3 > 1080:
                raise ValueError("Invalid renderer preview pixel run")
            rgb = bytes((((color >> 11) & 31)*255//31, ((color >> 5) & 63)*255//63, (color & 31)*255//31))
            row.extend(rgb*count)
        if len(row) != 1080:
            raise ValueError("Incomplete renderer preview row")
        rows.append(bytes(row))
    if len(rows) != 360:
        raise ValueError("Missing complete production-renderer preview")
    def chunk(name, data):
        return struct.pack(">I",len(data))+name+data+struct.pack(">I",zlib.crc32(name+data)&0xffffffff)
    png = b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",360,360,8,2,0,0,0))
    png += chunk(b"IDAT",zlib.compress(b"".join(b"\0"+row for row in rows)))+chunk(b"IEND",b"")
    output.write_bytes(png)


def archive_digest(stream, copy_to=None):
    """Use one buffer for the whole archive, also on a short final read."""
    digest = hashlib.sha256()
    block = bytearray(256 * 1024)
    view = memoryview(block)
    while True:
        count = stream.readinto(block)
        if not count:
            return digest.hexdigest()
        chunk = view[:count]
        digest.update(chunk)
        if copy_to is not None and copy_to.write(chunk) != count:
            raise OSError("Short dependency archive write")


def publish_verified_archive(stream, destination, expected):
    """Publish only a complete, verified file. A competing writer keeps its destination."""
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=destination.parent, delete=False) as dst:
            temporary = Path(dst.name)
            actual = archive_digest(stream, dst)
        if actual != expected:
            raise ValueError("Dependency archive checksum mismatch: " + str(destination))
        try:
            os.link(temporary, destination)
        except FileExistsError:
            return False
        return True
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def reuse_verified_archive(source, destination, expected):
    """A missing or invalid donor leaves the ordinary download path available."""
    if destination.exists() or not source.is_file():
        return False
    try:
        with source.open("rb") as stream:
            return publish_verified_archive(stream, destination, expected)
    except (ValueError, FileNotFoundError):
        return False


def download(url, path, expected):
    published = False
    if not path.exists():
        with urllib.request.urlopen(url, timeout=120) as source:
            published = publish_verified_archive(source, path, expected)
    # A cached archive or one published by a concurrent owner must still
    # match the pin. Do not trust a filename or a previous job's result.
    if not published:
        with path.open("rb") as stream:
            if archive_digest(stream) != expected:
                raise ValueError("Dependency archive checksum mismatch: " + str(path))
    event("dependency_archive", url=url, sha256=expected, bytes=path.stat().st_size)


def run(argv, env=None, cwd=None):
    subprocess.run(argv, env=env, cwd=cwd, check=True)


def needs_qemu_tools(target, rescue_only, network_tests_only):
    """Select shared QEMU tools for flows that actually run the S3 emulator."""
    return not rescue_only and (target == "esp32s3" or network_tests_only)


def uses_emulator_dependency_cache(args):
    """Keep emulator-only qualification separate from physical target builds."""
    return args.sdk_tests_only or args.network_tests_only or args.emulate_display or args.reuse_emulator_toolchain


def board_defaults(work, confirmed_profile, debug_usb=False, size_optimized=False,
                   emulated=False, s3_usb_local_only=False):
    """Select hardware only after the caller confirms the purchased model.

    Write a private build input; never mark the source checkout confirmed.
    """
    original = work / "firmware/sdkconfig.defaults"
    if s3_usb_local_only and (confirmed_profile != "waveshare-original-touch-185" or
                              not debug_usb or emulated):
        raise ValueError("S3 USB-only health requires confirmed original-touch composite debug build")
    if confirmed_profile is None and not debug_usb and not size_optimized and not emulated and not s3_usb_local_only:
        return original
    if confirmed_profile == "waveshare-c6-touch-amoled-216":
        return original  # The esp32c6 overlay selects this board; nothing to append.
    if confirmed_profile in ("waveshare-349-bar", "waveshare-241-amoled"):
        if emulated or s3_usb_local_only:
            raise ValueError("Waveshare 3.49 and 2.41 bring-up have no rescue application, composite USB or emulation")
        configured = work / "firmware/sdkconfig.confirmed.defaults"
        # Own overlay: board choice, serial-only host link, partition table without a rescue application.
        # --debug-usb is a diagnostic image: the legacy framed protocol owns the native USB Serial/JTAG port
        # (the board's only USB), so the ESP-IDF console is off and input injection and trace are compiled in.
        configured.write_text("\n" + (work / f"firmware/sdkconfig.{confirmed_profile}.defaults").read_text() +
                              ("\nCONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=n\nCONFIG_ESP_CONSOLE_NONE=y\nCONFIG_ESP_CONSOLE_SECONDARY_NONE=y\nCONFIG_SC_DEBUG_USB=y\nCONFIG_SC_DEBUG_TRACE=y\n" if debug_usb else "") +
                              ("\nCONFIG_COMPILER_OPTIMIZATION_PERF=n\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n" if size_optimized else ""))
        return configured
    if confirmed_profile == "elecrow-crowpanel-advance-50":
        if emulated or s3_usb_local_only or debug_usb:
            raise ValueError("CrowPanel has no native USB and no emulation")
        configured = work / "firmware/sdkconfig.confirmed.defaults"
        # Own overlay: board choice, UART-only host link, partition table without a rescue application.
        configured.write_text("\n" + (work / "firmware/sdkconfig.crowpanel-advance-50.defaults").read_text() +
                              ("\nCONFIG_COMPILER_OPTIMIZATION_PERF=n\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n" if size_optimized else ""))
        return configured
    if confirmed_profile not in (None,"waveshare-original-touch-185"):
        raise ValueError("No complete supported profile for confirmed board")
    configured = work / "firmware/sdkconfig.confirmed.defaults"
    # CMake applies shared and target defaults first; this file contains only
    # variant overrides so shared settings cannot overwrite the target profile.
    configured.write_text("\n" + (
        "CONFIG_SC_BOARD_UNCONFIGURED=n\n"
        "CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH=y\n"
        "CONFIG_SC_PROFILE_CONFIRMED=y\n"
        # Screen-navigation memory bound (same bound as the 3.49 bar and CrowPanel overlays): the core defaults retain about
        # 1 MiB of PSRAM per visited screen, and on this board opening the Wi-Fi screen after Home and Settings then failed a
        # 177 KiB compile allocation and reset the application.
        "CONFIG_SC_DEFINITION_CACHE_ENTRIES=2\n"
        "CONFIG_SC_DEFINITION_CACHE_SOURCE_BYTES=163840\n"
        # Wi-Fi memory profile: only about 15 KiB of internal RAM is free at idle on this board, and esp_wifi_init failed to
        # allocate its 6.6 KiB task stack (a failed allocation resets the application). Put Wi-Fi and lwIP buffers in PSRAM
        # and use fewer static receive buffers than the ESP-IDF defaults (10 static, 32 dynamic).
        "CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y\n"
        "CONFIG_ESP_WIFI_STATIC_RX_BUFFER_NUM=4\n"
        "CONFIG_ESP_WIFI_DYNAMIC_RX_BUFFER_NUM=16\n"
        "CONFIG_ESP_WIFI_DYNAMIC_TX_BUFFER_NUM=16\n"
        "CONFIG_ESP_WIFI_RX_BA_WIN=6\n"
        # Internal-RAM relief for the Wi-Fi driver's task stacks (those cannot live in PSRAM): measured 15 KiB free at idle.
        "CONFIG_SC_ALLOCATION_RESERVE_INTERNAL_BYTES=12288\n"
        # 24-line strips measured 2026-11-07 on the round S3: median step 38.6 -> 24.8 ms for 17.5 KB internal RAM.
        "CONFIG_SC_DISPLAY_LINES=24\n"
        "CONFIG_LWIP_MAX_SOCKETS=6\n"
        # Main task stack: with compiled packs the peak measured on the board is 42.3 KiB (hw_main, 2026-11-25: pack opens,
        # placeholder, compile-error screen, live reloads). Not lowered yet: the YAML route (a screen with a saved edit
        # override, a non-package or not yet compiled theme, a failed pack) still parses on the main task and is
        # unmeasured; it once overflowed 64 KiB. Watch hw_main in `info`.
        "CONFIG_ESP_MAIN_TASK_STACK_SIZE=90112\n"
        # Guest and transport worker stacks in PSRAM (they never write flash); Wi-Fi code placed in IRAM for speed is
        # not needed for a control panel and costs internal RAM.
        "CONFIG_SC_EXTERNAL_WORKER_STACKS=y\n"
        "CONFIG_ESP_WIFI_IRAM_OPT=n\nCONFIG_ESP_WIFI_RX_IRAM_OPT=n\n" if confirmed_profile else "") + ("\nCONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=n\nCONFIG_ESP_CONSOLE_NONE=y\nCONFIG_ESP_CONSOLE_SECONDARY_NONE=y\nCONFIG_SC_DEBUG_USB=y\nCONFIG_SC_DEBUG_TRACE=y\n" if debug_usb else ""))
    if emulated:
        # Emulation only: virtual board, debug protocol on UART1, no USB stack. Never flash this image.
        with configured.open("a") as defaults:
            defaults.write("\nCONFIG_SC_BOARD_UNCONFIGURED=n\nCONFIG_SC_BOARD_EMULATED=y\nCONFIG_ETH_USE_OPENETH=y\nCONFIG_MBEDTLS_HARDWARE_SHA=n\nCONFIG_ESP_MAIN_TASK_STACK_SIZE=98304\nCONFIG_FREERTOS_WATCHPOINT_END_OF_STACK=y\nCONFIG_SC_USB_COMPOSITE=n\nCONFIG_SC_DEBUG_UART=y\nCONFIG_SC_DEBUG_TRACE=y\nCONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=n\nCONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_160=y\nCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=n\nCONFIG_SPIRAM_MEMTEST=n\nCONFIG_SPIRAM_ALLOW_NOINIT_SEG_EXTERNAL_MEMORY=y\nCONFIG_SPIRAM_SPEED_80M=n\nCONFIG_SPIRAM_SPEED_40M=y\nCONFIG_PARTITION_TABLE_CUSTOM_FILENAME=\"partitions/qemu-16mb.csv\"\n")
    if size_optimized:
        with configured.open("a") as defaults:
            defaults.write("\nCONFIG_COMPILER_OPTIMIZATION_PERF=n\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n")
    if s3_usb_local_only:
        with configured.open("a") as defaults:
            defaults.write("\nCONFIG_SC_MACHINE_ENABLED=n\nCONFIG_SC_S3_USB_LOCAL_ONLY=y\n")
    return configured


def board_defaults_with_extra(work, args):
    """board_defaults plus validated diagnostic overrides (only for confirmed-profile builds)."""
    configured = board_defaults(work, args.confirmed_board_profile, args.debug_usb, args.size_optimized, args.emulate_display, args.s3_usb_local_only)
    if args.extra_config:
        if not args.emulate_display and (not args.confirmed_board_profile or configured.name != "sdkconfig.confirmed.defaults"):
            raise ValueError("--extra-config needs a confirmed-profile overlay")
        for item in args.extra_config:
            if not re.fullmatch(r"CONFIG_[A-Z0-9_]+=[A-Za-z0-9_\"./:\-]+", item):
                raise ValueError("Invalid --extra-config: " + item)
        with configured.open("a") as defaults:
            defaults.write("\n" + "\n".join(args.extra_config) + "\n")
        # CMake applies the latency profile after the confirmed-board defaults.
        # This work tree is the dispatcher's private copy, so append the same
        # validated overrides to the last applicable profile as well.
        latency = work / "firmware/sdkconfig.latency.defaults"
        target_latency = work / f"firmware/sdkconfig.latency.{getattr(args, 'target', 'esp32s3')}.defaults"
        if target_latency.exists():
            latency = target_latency
        with latency.open("a") as defaults:
            defaults.write("\n" + "\n".join(args.extra_config) + "\n")
    return configured


def bmp_to_png(bmp, output):
    """Top-down 24-bit BMP from the debug protocol to PNG, for viewers that do not open BMP."""
    width, height = struct.unpack_from("<ii", bmp, 18)
    height = abs(height)
    stride = (width * 3 + 3) & ~3
    rows = []
    for y in range(height):
        line = bmp[54 + y * stride:54 + y * stride + width * 3]
        rows.append(b"\0" + b"".join(bytes((line[i + 2], line[i + 1], line[i])) for i in range(0, width * 3, 3)))
    def chunk(name, data):
        return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data) & 0xffffffff)
    output.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))


def require_no_asset_failures(response, phase):
    """Make navigation captures fail when any icon/image request was rejected."""
    count = re.search(r"(?:^|\s)count=(\d+)(?:\s|$)", response)
    if count is None:
        raise RuntimeError(f"{phase} asset status was unavailable or malformed: {response}")
    if int(count.group(1)) != 0:
        raise RuntimeError(f"{phase} reported asset failures: {response}")


def parse_trace_record(response):
    """Parse one cursor response from the framed debug trace."""
    fields = response.split()
    if len(fields) == 2 and fields[0] in ("end", "lost"):
        try:
            cursor = int(fields[1])
        except ValueError as error:
            raise RuntimeError(f"malformed trace record: {response}") from error
        if cursor <= 0:
            raise RuntimeError(f"malformed trace record: {response}")
        return cursor, None
    if len(fields) != 5:
        raise RuntimeError(f"malformed trace record: {response}")
    try:
        sequence, timestamp, duration, value = (int(fields[index]) for index in (0, 1, 3, 4))
    except ValueError as error:
        raise RuntimeError(f"malformed trace record: {response}") from error
    if sequence <= 0 or timestamp < 0 or duration < 0 or value < 0:
        raise RuntimeError(f"malformed trace record: {response}")
    return sequence + 1, (sequence, fields[2], duration, value)

def trace_next_cursor(client, cursor=0):
    """Find the first future record without transferring the pre-input history."""
    client.request("trace 0")
    try:
        # DebugProtocol returns "end <sequence + 1>" for any future uint64 cursor.
        # Post-input checks still read and correlate every record from that point.
        response = client.request(f"log {2**64 - 1}")
        next_cursor, record = parse_trace_record(response)
        if record is not None or not response.startswith("end ") or next_cursor < cursor:
            raise RuntimeError(f"unexpected trace boundary: {response}")
        return next_cursor
    finally:
        client.request("trace navigation")


def wait_for_presented_frame(client, cursor=0, timeout=120, require_assets=False, deadline=None, require_input=False):
    """Require a new package scene whose matching LCD presentation completed."""
    input_seen = not require_input
    trace_loss_events = 0
    scenes = {}
    assets_complete = {}
    submissions = {}
    completed = set()
    recent = []
    frame_deadline = time.monotonic() + timeout
    if deadline is not None:
        frame_deadline = min(frame_deadline, deadline)

    def request(command):
        if deadline is None:
            return client.request(command)
        return client.request(command, deadline=frame_deadline)

    def completed_frame():
        for presentation, (revision, submitted_at) in submissions.items():
            scene_at = scenes.get(revision, 0)
            assets_at = assets_complete.get(revision, 0)
            if (presentation in completed and scene_at > 0 and submitted_at > scene_at and
                    (not require_assets or assets_at > scene_at and submitted_at > assets_at)):
                return f"frame_complete presentation={presentation} revision={revision}"
        return None

    def trace_diagnostic():
        observed = str(input_seen).lower() if require_input else "not_required"
        trace = ", ".join(recent) if recent else f"no records (next cursor {cursor})"
        return f"input_dispatch_seen={observed} trace_loss_events={trace_loss_events}; recent trace: {trace}"

    while time.monotonic() < frame_deadline:
        try:
            response = request(f"log {cursor}")
        except TimeoutError as error:
            raise TimeoutError(f"{error}; {trace_diagnostic()}") from error
        next_cursor, record = parse_trace_record(response)
        if record is None:
            if response.startswith("lost "):
                trace_loss_events += 1
                scenes.clear()
                assets_complete.clear()
                submissions.clear()
                completed.clear()
            cursor = next_cursor
            time.sleep(min(0.1, max(0, frame_deadline-time.monotonic())))
            continue
        cursor = next_cursor
        sequence, kind, duration, value = record
        recent.append(f"{sequence}:{kind}({duration},{value})")
        if len(recent) > 24:
            del recent[0]
        # Animated screens can present many frames during the click window.
        # Only a frame causally following dispatch qualifies a navigation wait.
        if not input_seen:
            if kind == "input_dispatch":
                input_seen = True
            continue
        if kind == "frame_scene":
            scenes[value] = sequence
        elif kind == "frame_assets" and duration == 0:
            assets_complete[value] = sequence
        elif kind == "frame_submit":
            submissions[duration] = (value, sequence)
        elif kind == "frame_complete":
            completed.add(value)
        elif kind == "frame_failed":
            submissions.clear()
            completed.clear()
        ready = completed_frame()
        if ready:
            return cursor, ready
        while len(scenes) > 256:
            scenes.pop(next(iter(scenes)))
        while len(assets_complete) > 256:
            assets_complete.pop(next(iter(assets_complete)))
        while len(submissions) > 256:
            submissions.pop(next(iter(submissions)))
        if len(completed) > 256:
            completed.clear()
    raise TimeoutError(f"no completed package frame before emulator deadline; {trace_diagnostic()}")


def wait_for_content_frame(client, timeout=600, deadline=None):
    """Wait for the internal package's fully loaded first screen and completed LCD frame."""
    return wait_for_presented_frame(client, 0, timeout, require_assets=True, deadline=deadline)


def require_screen_identity(response, expected):
    """A completed frame alone does not identify the screen it belongs to."""
    if f"screen={expected}" not in response.split():
        raise RuntimeError(f"Expected screen {expected}; health reported {response}")


def wait_for_screen_identity(client, expected, attempts=60, pause=lambda: time.sleep(1), deadline=None):
    """Wait for asynchronous navigation without repeating the input gesture."""
    response = "no health response"
    for attempt in range(attempts):
        if deadline is not None and time.monotonic() >= deadline:
            break
        response = client.request("health")
        if f"screen={expected}" in response.split():
            return
        if attempt + 1 < attempts:
            pause()
    require_screen_identity(response, expected)


class TraceWindow:
    """Read an emulator trace in bounded snapshots without disabling recording."""
    def __init__(self, client):
        self.client = client
        self.pending = []

    def request(self, command, **kwargs):
        cursor = int(command.removeprefix("log "))
        if not self.pending:
            response = self.client.request(f"log-batch {cursor}", **kwargs)
            self.pending = response.split("|")
            if len(self.pending) > 16:
                raise RuntimeError("oversized trace window")
        line = self.pending.pop(0)
        _, record = parse_trace_record(line)
        if record is None:
            if self.pending:
                raise RuntimeError("mixed trace boundary and records")
        elif cursor and record[0] != cursor:
            raise RuntimeError(f"non-contiguous trace window at {cursor}")
        return line


def wait_after_input(client, cursor, tracing, fallback_seconds, phase, deadline=None):
    if tracing:
        cursor, evidence = wait_for_presented_frame(TraceWindow(client), cursor, timeout=300,
                                                    deadline=deadline, require_input=True)
        event("emulated_frame_ready", phase=phase, evidence=evidence)
        return cursor
    delay = fallback_seconds
    if deadline is not None:
        remaining = deadline-time.monotonic()
        if remaining <= 0:
            raise TimeoutError("emulator navigation deadline expired")
        delay = min(delay, remaining)
    time.sleep(delay)
    if deadline is not None and time.monotonic() >= deadline:
        raise TimeoutError("emulator navigation deadline expired")
    return cursor


def defer_emulator_probe_for_sd(internal_demo, elapsed_seconds, sd_idle_seconds):
    """Wait for both startup time and SD inactivity before probing emulated media.

    On-device compiles of a card without packs keep the shared UART busy for many minutes; after 450 s the probe
    goes ahead anyway (its hello retries on timeout) instead of letting the 600 s frame deadline expire unprobed."""
    return not internal_demo and (elapsed_seconds < 330 or (sd_idle_seconds < 15 and elapsed_seconds < 450))


EMULATED_INTERFACES = ("demo", "universal-small", "shared")
EMULATED_OVERLAY_SUBTREES = ("data",)


def stage_sd_content(python, source, build, out, env, interfaces=None, extra_interfaces=(), ai_publication=None,
                     fonts_src=None, recovery_catalogue=None):
    """Stage the real SD content tree (interfaces, shared screens, fonts) for the emulated card; None if unavailable."""
    sd = out / "sd-card"
    if recovery_catalogue is not None:
        from emulate_scenario_recovery_chooser import stage_catalogue

        stage_catalogue(sd, mode=recovery_catalogue)
    if fonts_src is None:
        fonts_src = next(iter(Path("/data").glob("smoothie-control-esp32-validation-deps-*/managed-components-cache/*/lvgl__lvgl_*/src/font")), None)
    if fonts_src is None:
        fonts_src = next(iter(build.parent.glob("**/lvgl__lvgl*/src/font")), None)
    if fonts_src is None:
        event("emulated_sd_stage", status="no LVGL font sources; SD stays empty")
        return None
    symbol = Path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")
    fonts = sd / "data/fonts" if recovery_catalogue is not None else out / "sd-fonts"
    run([sys.executable, str(source / "firmware/tools/generate_sd_fonts.py"), "--lvgl-fonts", str(fonts_src), "--symbol-font", str(symbol), "--out", str(fonts)], env)
    if recovery_catalogue is None:
        # Stage the visible catalogue directly. Extra fixtures are copied separately below.
        selected = [name for name in (interfaces or EMULATED_INTERFACES) if name not in extra_interfaces]
        run([sys.executable, str(source / "firmware/tools/build_sd_content.py"), "--out", str(sd),
             "--fonts", str(fonts), "--no-packs", "--emulate-interfaces", *selected], env)
    event("emulated_sd_stage", status="staged", root=str(sd))
    # Keep boot files in flash. Large screens from the secondary interface and
    # machine library can use the host card if the overlay would overflow.
    # Plain interface folders (plan Task 1.5): with no stored choice the firmware boots the first valid SD folder by
    # name. Emulation keeps only the overlay's interfaces, so "demo" is chosen. Emulation-only; real cards are untouched.
    source_root = sd / "data/screens/src"
    for folder in sorted(source_root.iterdir()):
        if folder.is_dir() and folder.name not in (interfaces or EMULATED_INTERFACES):
            shutil.rmtree(folder)
    for name in extra_interfaces:
        # Emulation-only interfaces kept outside the generated catalogue (for example demos/plugin-hello).
        shutil.copytree(source / "demos" / name, source_root / name)
    writable = []
    if ai_publication:
        from emulate_scenario_screen_ai import SOURCE_PATH, stage_source

        stage_source(sd, mode=ai_publication)
        writable = ["--writable-file", SOURCE_PATH]
    overlay = out / "emulated-content.bin"
    subtrees = [item for name in EMULATED_OVERLAY_SUBTREES for item in ("--subtree", name)]
    run([sys.executable, str(source / "firmware/tools/pack_emulated_content.py"), "--root", str(sd),
         "--out", str(overlay), *subtrees, *writable, "--defer-subtree", "data/screens/src/shared/machine-v1",
         "--defer-subtree", "data/screens/src/universal-small"], env)
    env["SC_EMULATED_CONTENT_IMAGE"] = str(overlay)
    return sd


def qualify_emulated_sd_import(client, out, sd_root):
    """Exercise real firmware folder publication (plan Task 1.7) using isolated synthetic folders."""
    import sd_import_client

    src = sd_root / "data/screens/src"
    def interface_folder(path, folder, files):
        path.mkdir()
        (path / "package.yaml").write_bytes(b'schema_version: "0.1"\npackage_id: import-boundary-test\n'
                                            b'package_version: "1"\nentry_screen: ' + next(iter(files)).encode() + b'\n')
        (path / "interface.yaml").write_bytes(f'schema_version: "0.1"\nid: {folder}\ntitle: Import test\n'.encode())
        for name, data in files.items():
            (path / name).write_bytes(data)
    def no_leftovers(stage):
        leftovers = sorted(entry.name for entry in src.iterdir() if entry.name.startswith((".incoming-", ".trash-")))
        if leftovers:
            raise RuntimeError(f"Emulated SD {stage} left temporary folders: {leftovers}")
    class DiagnosticSession(sd_import_client.UploadSession):
        def mutate(self, operation, *arguments):
            try:
                result = super().mutate(operation, *arguments)
                worker_headroom("after_" + operation)
                return result
            except sd_import_client.UploadRejected as error:
                raise RuntimeError(f'Emulated SD import {operation} failed: {error.code}') from error

    def worker_headroom(stage):
        info = client.request("info", deadline=time.monotonic() + 180)
        match = re.search(r"(?:^|\s)hw_sc_update=(\d+)(?:\s|$)", info)
        if not match:
            raise RuntimeError("Emulated SD publication did not report update worker stack headroom")
        remaining = int(match.group(1))
        storage = re.search(r"(?:^|\s)hw_sc_storage=(\d+)(?:\s|$)", info)
        if not storage:
            raise RuntimeError("Emulated SD publication did not report storage worker stack headroom")
        event("emulated_sd_import_stack", stage=stage, update_stack_free_bytes=remaining,
              storage_stack_free_bytes=int(storage.group(1)), hardware=False)
        return remaining

    folder = "import-boundary-test"
    first = out / "synthetic-sd-import-1"
    second = out / "synthetic-sd-import-2"
    interface_folder(first, folder, {"fixture.yaml": b"abc", "old-only.yaml": b"old"})
    interface_folder(second, folder, {"fixture.yaml": b"xyz"})
    previous_timeout = client.timeout
    client.timeout = 180
    try:
        session = DiagnosticSession(client, 1, timeout=180, poll_delay=0.1)
        session.enable()
        sd_import_client.upload_folder(session, folder, first)
        published = src / folder
        if (published / "fixture.yaml").read_bytes() != b"abc" or (published / "old-only.yaml").read_bytes() != b"old":
            raise RuntimeError("Emulated SD publication did not preserve the uploaded folder")
        no_leftovers("publication")
        # A second upload of the same folder replaces it completely.
        replace = DiagnosticSession(client, 2, timeout=180, poll_delay=0.1)
        replace.enable()
        sd_import_client.upload_folder(replace, folder, second)
        if (published / "fixture.yaml").read_bytes() != b"xyz" or (published / "old-only.yaml").exists():
            raise RuntimeError("Emulated SD re-upload did not replace the folder")
        no_leftovers("replacement")
    finally:
        client.timeout = previous_timeout
    worker_headroom("valid_publication")
    # A realistic file count without serializing megabytes over the slow diagnostic wire (synthetic, not UI data).
    many = out / "synthetic-sd-many-files"
    many_files = {f"file-{index:03}.yaml": (b"abc" if index == 0 else b"") for index in range(128)}
    interface_folder(many, "import-many-files", many_files)
    class InventorySession(sd_import_client.UploadSession):
        completed_chunks = 0
        completed_paths = 0

        def mutate(self, operation, *arguments):
            original_timeout = self.timeout
            if operation == 'publish':
                # The serial VFS scans the synthetic directory; allow a terminal firmware result.
                self.timeout = 1200
            try:
                result = super().mutate(operation, *arguments)
            except sd_import_client.UploadOutcomeUnknown:
                event("emulated_sd_import_many_unknown", operation=operation,
                      sequence=self.sequence, offset=arguments[0] if operation == "chunk" else "",
                      paths=self.completed_paths, chunks=self.completed_chunks, hardware=False)
                # Read-only checks only: never replay a mutation with an unknown outcome.
                for query in (f"sd-import status {self.transfer} {self.sequence}", "info"):
                    try:
                        reply = client.request(query, deadline=time.monotonic() + 10)
                        event("emulated_sd_import_unknown_query", query=query, reply=reply, hardware=False)
                    except Exception as error:
                        event("emulated_sd_import_unknown_query", query=query, error=str(error), hardware=False)
                raise
            finally:
                self.timeout = original_timeout
            if operation == "path-begin":
                self.completed_paths += 1
            if operation == "chunk":
                self.completed_chunks += 1
            if ((operation == "chunk" and self.completed_chunks % 32 == 0) or
                    (operation == "path-begin" and self.completed_paths % 32 == 0) or operation == "publish"):
                event("emulated_sd_import_many_progress", operation=operation,
                      paths=self.completed_paths, chunks=self.completed_chunks, hardware=False)
            return result

    many_session = InventorySession(client, 4, timeout=180, poll_delay=0.1)
    client.timeout = 180
    try:
        many_session.enable()
        sd_import_client.upload_folder(many_session, "import-many-files", many, chunk_size=32)
    finally:
        client.timeout = previous_timeout
    published = src / "import-many-files"
    if any((published / name).read_bytes() != data for name, data in many_files.items()):
        raise RuntimeError("Emulated many-file SD publication did not preserve its files")
    no_leftovers("many-file publication")
    worker_headroom("many_file_publication")
    event("emulated_sd_import_many_files", files=len(many_files), hardware=False)
    # A deeply nested invalid package.yaml: the regular uploader would send it unchanged, so drive the
    # wire operations directly; rejection must leave the published folder untouched.
    malformed = ''.join('  ' * depth + 'x:\n' for depth in range(31)).encode() + b'  ' * 31 + b'x: 1\n'
    interface = f'schema_version: "0.1"\nid: {folder}\ntitle: Import test\n'.encode()
    client.timeout = 180
    # Transfer identities are strictly increasing, including rejected imports.
    invalid = sd_import_client.UploadSession(client, 5, timeout=180, poll_delay=0.1)
    invalid.enable()
    invalid.mutate('begin', folder, str(len(malformed) + len(interface)))
    for name, data in ((b'package.yaml', malformed), (b'interface.yaml', interface)):
        invalid.mutate('path-begin', str(len(name)))
        invalid.mutate('path-fragment', '0', name.hex())
        for offset in range(0, len(data), 32):
            fragment = data[offset:offset + 32]
            invalid.mutate('chunk', str(offset), '1' if offset + len(fragment) == len(data) else '0', fragment.hex())
    try:
        invalid.mutate('publish')
    except sd_import_client.UploadRejected as error:
        event('emulated_sd_import_invalid_metadata_rejected', code=error.code, hardware=False)
        if error.code != 'package_metadata_invalid':
            raise RuntimeError(f'Unexpected invalid metadata rejection: {error.code}') from error
    else:
        raise RuntimeError('Invalid package.yaml was unexpectedly published')
    invalid.mutate('abort')
    client.timeout = previous_timeout
    if (src / folder / "fixture.yaml").read_bytes() != b"xyz":
        raise RuntimeError('Rejected upload changed the published folder')
    no_leftovers("rejected upload")
    remaining = worker_headroom("malformed_rejection")
    event("emulated_sd_import", folder=folder, update_stack_free_bytes=remaining, hardware=False)
    if remaining < 1024:
        raise RuntimeError(f"Emulated SD publication left only {remaining} bytes of update worker stack")


def emulate_display(python, sdk, build, env, out, source, sd_root, internal_demo, sd_import=False, scenario=None):
    """Boot the full emulated-board app in QEMU and fetch screenshots over UART1 (emulation, not hardware)."""
    import socket
    sys.path.insert(0, str(source / "firmware/tools"))
    import debug_client
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        monitor_port = probe.getsockname()[1]
    # Wrapper so the real QEMU exit status (signal, crash) survives idf.py, which reports "Done" either way.
    wrapper_dir = out / "qemu-wrapper"
    wrapper_dir.mkdir(exist_ok=True)
    real_qemu = shutil.which("qemu-system-xtensa", path=env["PATH"])
    wrapper = wrapper_dir / "qemu-system-xtensa"
    wrapper.write_text(f'#!/bin/bash\nstrace -f -k -e trace=none -e signal=SIGSEGV -o {out / "qemu-strace.txt"} {real_qemu} "$@"\nrc=$?\necho "qemu exit status $rc" >> {out / "qemu-exit.txt"}\nexit $rc\n')
    wrapper.chmod(0o755)
    env = {**env, "PATH": f"{wrapper_dir}:{env['PATH']}"}
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        gdb_port = probe.getsockname()[1]
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        sd_port = probe.getsockname()[1]
    sd_stop = threading.Event()
    sd_hosts = []
    sd_thread = None
    if sd_root:
        import emulated_sd_host
        script, _, mode = (scenario or "").partition(":")
        read_only_card = False
        if script == "firmware/tools/emulate_scenario_recovery_chooser.py":
            from emulate_scenario_recovery_chooser import READ_ONLY_RECOVERY

            read_only_card = mode == READ_ONLY_RECOVERY
        sd_thread = threading.Thread(target=emulated_sd_host.connect_and_serve,
                                     args=(sd_root, port, sd_stop, sd_hosts, sd_port),
                                     kwargs={"read_only": read_only_card}, daemon=True)
        sd_thread.start()
    event("emulate_display_boot", port=port, sd_port=sd_port, hardware=False)
    process = subprocess.Popen([str(python), str(sdk / "tools/idf.py"), "-C", str(source / "firmware"), "-B", str(build), "qemu",
        "--qemu-extra-args", f"-nic user,model=open_eth -serial tcp:127.0.0.1:{port},server,nowait -global driver=ssi_psram,property=size_mbytes,value=8 -monitor tcp:127.0.0.1:{monitor_port},server,nowait -gdb tcp:127.0.0.1:{gdb_port} -d guest_errors,unimp,cpu_reset -D {out / 'qemu-debug.log'}"],
        env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)
    started = time.monotonic()
    transcript = []
    def read_transcript():
        # Guest UART output may contain binary bytes during a crash. Preserve
        # the exact stream and keep reading instead of losing later diagnostics
        # to a UnicodeDecodeError in this background thread.
        with (out / "qemu-emulation.raw").open("wb") as raw:
            for line in iter(process.stdout.readline, b""):
                raw.write(line)
                raw.flush()
                transcript.append(line.decode("utf-8", errors="replace"))
    reader = threading.Thread(target=read_transcript, daemon=True)
    reader.start()
    shots = []
    failure = None
    try:
        deadline = time.monotonic() + 600
        while time.monotonic() < deadline and not shots and failure is None:
            time.sleep(5)
            if process.poll() is not None:
                failure = f"QEMU exited (code {process.returncode}) before a frame was captured"
                break
            try:
                with socket.create_connection(("127.0.0.1", monitor_port), 2) as mon:
                    mon.settimeout(1.5)
                    mon.sendall(b"info status\ninfo registers\n")
                    data = b""
                    try:
                        while len(data) < 20000:
                            chunk = mon.recv(4096)
                            if not chunk:
                                break
                            data += chunk
                    except OSError:
                        pass
                    transcript.append("MONITOR " + data.decode(errors="replace"))
            except OSError:
                pass
            gdb = shutil.which("xtensa-esp-elf-gdb", path=env["PATH"])
            if gdb and not any(t.startswith("GDB") for t in transcript):
                result = subprocess.run([gdb, "-batch", "-ex", f"target remote 127.0.0.1:{gdb_port}", "-ex", "bt 12", "-ex", "info registers pc a0 a1 a2 a3 a4 a5 a6 a7", "-ex", "x/6i $pc", str(build / "smoothie_control_panel.elf")],
                    env=env, capture_output=True, text=True, timeout=60)
                transcript.append("GDB " + result.stdout + result.stderr + "\n")
            now = time.monotonic()
            sd_idle = now - sd_hosts[0].last_request if sd_hosts else float('inf')
            if defer_emulator_probe_for_sd(internal_demo, now - started, sd_idle):
                continue
            try:
                client = debug_client.Client(f"tcp:127.0.0.1:{sd_port if sd_root else port}", 8)
            except OSError:
                continue
            try:
                try:
                    hello = client.request("hello")
                except TimeoutError:
                    # The shared UART may be servicing a late SD request.
                    # The startup deadline bounds retrying this read-only probe.
                    client.close()
                    continue
                except (OSError, RuntimeError, ValueError):
                    client.close()
                    if internal_demo and time.monotonic() - started < 330:
                        continue
                    raise
                if not hello.startswith("1 "):
                    client.close()
                    if internal_demo and time.monotonic() - started < 330:
                        continue
                    raise RuntimeError("Emulator debug hello response was malformed")
                tracing_headers = "trace_available=1" in hello.split()
                if internal_demo and not tracing_headers and time.monotonic() - started < 330:
                    client.close()
                    continue
                def freeze_header_trace(phase):
                    if not tracing_headers:
                        return
                    client.request("trace 0")
                    cursor = 0
                    window = TraceWindow(client)
                    for _ in range(258):
                        response = window.request(f"log {cursor}")
                        event("emulated_header_trace", phase=phase, response=response)
                        fields = response.split()
                        if fields[0] == "end":
                            break
                        cursor = int(fields[1]) if fields[0] == "lost" else int(fields[0]) + 1
                    else:
                        raise RuntimeError("Header trace exceeded bounded drain")
                    client.request("trace navigation")
                if tracing_headers:
                    client.request("trace navigation")
                    if internal_demo:
                        trace_cursor, response = wait_for_content_frame(client, max(0.0, deadline - time.monotonic()))
                        event("emulated_content_ready", evidence=response)
                if internal_demo:
                    home_assets = client.request("asset-status")
                    event("emulated_home_asset_status", response=home_assets)
                    require_no_asset_failures(home_assets, "Home")
                if sd_import:
                    qualify_emulated_sd_import(client, out, sd_root)
                    deadline = time.monotonic() + 600
                if sd_root:
                    # A pack-less card keeps background compiles reading over the shared UART for many minutes, so a
                    # read-only screenshot chunk can wait well past the 8 s probe timeout (replies carry request ids,
                    # so a late reply is never mistaken for a newer one). Scenarios reconnect with 180 s themselves.
                    # The startup deadline (boot + 600 s) is mostly spent deferring probes past that SD traffic.
                    client.timeout = max(client.timeout, 180)
                    if scenario:
                        deadline = max(deadline, time.monotonic() + 900)
                if internal_demo and not scenario:
                    # The default replay compares Home byte for byte. Require
                    # the same screen identity at startup and on both returns.
                    wait_for_screen_identity(client, "home", deadline=deadline)
                shots.append(debug_client.capture_bmp(client, deadline=deadline))
                if scenario:
                    # Opt-in measurement/acceptance script (`--emulate-scenario PATH[:ARGS]`) replaces the default
                    # navigation captures below; it records its own verdicts and returns the client it last used.
                    import importlib.util, types
                    path, _, argument = scenario.partition(":")
                    spec = importlib.util.spec_from_file_location("emulate_scenario", source / path)
                    module = importlib.util.module_from_spec(spec)
                    spec.loader.exec_module(module)
                    ctx = types.SimpleNamespace(client=client, out=out, sd_root=sd_root, event=event, transcript=transcript, monitor_port=monitor_port,
                                                initial_frame=shots[0],
                                                capture_bmp=debug_client.capture_bmp, bmp_to_png=bmp_to_png,
                                                connect=lambda timeout: debug_client.Client(f"tcp:127.0.0.1:{sd_port if sd_root else port}", timeout),
                                                debug_traffic=lambda: list(sd_hosts[0].recent_debug) if sd_hosts else [])
                    client = module.run(ctx, argument)
                    continue
                navigation_deadline = time.monotonic() + 1800
                # Virtual peripherals (emulation only): Wi-Fi station state, settings dump, injected joystick position.
                # These console commands exist only in the USB-composite build, which QEMU cannot run: record, do not fail.
                for probe in ("network", "settings"):
                    try:
                        event(f"emulated_{probe}", response=client.request(probe))
                    except (OSError, RuntimeError, ValueError) as probe_error:
                        event(f"emulated_{probe}", response=f"unavailable: {probe_error}")
                client.request("enable 1")
                try:
                    event("emulated_joystick", response=client.request("input joystick 0.5 -0.5"))
                    event("emulated_joystick_center", response=client.request("input joystick 0 0"))
                except RuntimeError as probe_error:
                    # Optional virtual ADC support is separately qualified. An
                    # unsupported command is not evidence of joystick success.
                    if str(probe_error) != "unsupported":
                        raise
                    event("emulated_joystick", status="unverified", error=str(probe_error))
                finally:
                    client.request("enable 0")
                # Two-button control check (emulation only): BOOT = next, then PWR = click, one capture after each.
                trace_cursor = trace_next_cursor(client) if tracing_headers else 0
                client.press_button("boot")
                trace_cursor = wait_after_input(client, trace_cursor, tracing_headers, 3, "BOOT focus", navigation_deadline)
                shots.append(debug_client.capture_bmp(client, deadline=navigation_deadline))
                trace_cursor = trace_next_cursor(client) if tracing_headers else 0
                try:
                    client.press_button("pwr")
                except (OSError, RuntimeError, ValueError) as error:
                    event("emulate_pwr_click", status="press failed", error=str(error))
                client.close()
                # Reconnect immediately after activation, then wait for the submitted screen frame to finish.
                # Let one slow QEMU UART request use the full screenshot-transfer budget.
                client = debug_client.Client(f"tcp:127.0.0.1:{sd_port if sd_root else port}", 180)
                trace_cursor = wait_after_input(client, trace_cursor, tracing_headers, 25, "PWR opening Print", navigation_deadline)
                wait_for_screen_identity(client, "files", deadline=navigation_deadline)
                shots.append(debug_client.capture_bmp(client, deadline=navigation_deadline))
                # Drive the actual demo through the public input route,
                freeze_header_trace("print")
                # rather than replacing content or drawing a fixture.
                # Home's Settings tile occupies this point on the fixed
                # 360-pixel virtual panel; captures remain the authority
                # for which screen was reached.
                # Demo file navigation replaces the root, so Back can report
                # at_root. Use the authored visible Home button instead.
                trace_cursor = trace_next_cursor(client, trace_cursor) if tracing_headers else 0
                for command in ("enable 1", "input down 225 310", "input up-pointer 225 310", "enable 0"):
                    event("emulated_nav_back", command=command, response=client.request(command))
                trace_cursor = wait_after_input(client, trace_cursor, tracing_headers, 60, "Home return from Print", navigation_deadline)
                wait_for_screen_identity(client, "home", deadline=navigation_deadline)
                shots.append(debug_client.capture_bmp(client, deadline=navigation_deadline))
                trace_cursor = trace_next_cursor(client, trace_cursor) if tracing_headers else 0
                client.request("enable 1")
                try:
                    event("emulated_nav_tap", down=client.request("input down 246 236"), up=client.request("input up-pointer 246 236"))
                finally:
                    client.request("enable 0")
                trace_cursor = wait_after_input(client, trace_cursor, tracing_headers, 60, "opening Settings", navigation_deadline)
                wait_for_screen_identity(client, "settings", deadline=navigation_deadline)
                shots.append(debug_client.capture_bmp(client, deadline=navigation_deadline))
                asset_status = client.request("asset-status")
                event("emulated_asset_status", response=asset_status)
                require_no_asset_failures(asset_status, "Settings")
                freeze_header_trace("settings")
                # Exercise the same debounced two-button route as the panel:
                # The SD-backed emulator can still be settling the previous
                # focus when the next press arrives. Never activate a neighbour.
                for step in range(16):
                    health = client.request("health", deadline=navigation_deadline)
                    require_screen_identity(health, "settings")
                    if "screen_focus=compact-20" in health.split():
                        break
                    event("emulated_wifi_focus_phase", focus_step=step + 1, phase="cursor")
                    trace_cursor = trace_next_cursor(client, trace_cursor) if tracing_headers else 0
                    event("emulated_wifi_focus_phase", focus_step=step + 1, phase="press")
                    client.press_button("boot")
                    event("emulated_wifi_focus_phase", focus_step=step + 1, phase="wait_for_frame")
                    trace_cursor = wait_after_input(client, trace_cursor, tracing_headers, 3, f"Wi-Fi focus {step + 1}", navigation_deadline)
                    event("emulated_wifi_focus", focus_step=step + 1)
                else:
                    raise RuntimeError(f"Wi-Fi did not take focus: {health}")
                event("emulated_wifi_capture", phase="focused settings", status="starting")
                shots.append(debug_client.capture_bmp(client, deadline=navigation_deadline))
                event("emulated_wifi_capture", phase="focused settings", status="complete")
                trace_cursor = trace_next_cursor(client, trace_cursor) if tracing_headers else 0
                event("emulated_wifi_open", status="starting")
                def wifi_input(command):
                    event("emulated_wifi_open_command", command=command, status="starting")
                    reply = client.request(command)
                    event("emulated_wifi_open_command", command=command, status="complete")
                    return reply
                wifi_input("enable 1")
                try:
                    wifi_input("input button-down pwr")
                    time.sleep(0.1)
                    wifi_input("input button-up pwr")
                    time.sleep(0.05)
                finally:
                    wifi_input("enable 0")
                trace_cursor = wait_after_input(client, trace_cursor, tracing_headers, 60, "opening Wi-Fi", navigation_deadline)
                wait_for_screen_identity(client, "wifi", deadline=navigation_deadline)
                shots.append(debug_client.capture_bmp(client, deadline=navigation_deadline))
                wifi_asset_status = client.request("asset-status")
                event("emulated_wifi_asset_status", response=wifi_asset_status)
                require_no_asset_failures(wifi_asset_status, "Wi-Fi")
                tracing = "trace_available=1" in hello.split()
                if tracing:
                    client.request("trace navigation")
                    trace_cursor = trace_next_cursor(client, trace_cursor)
                for command in ("enable 1", "input down 225 310", "input up-pointer 225 310", "enable 0"):
                    client.request(command)
                trace_cursor = wait_after_input(client, trace_cursor, tracing, 25, "Home return from Wi-Fi", navigation_deadline)
                # The button highlight can finish painting before the
                # asynchronous navigation. Do not treat it as Home.
                wait_for_screen_identity(client, "home", deadline=navigation_deadline)
                if tracing:
                    client.request("trace 0")
                    cursor = 0
                    window = TraceWindow(client)
                    for _ in range(258):
                        response = window.request(f"log {cursor}")
                        event("emulated_title_trace", response=response)
                        fields = response.split()
                        if fields[0] == "end":
                            break
                        cursor = int(fields[1]) if fields[0] == "lost" else int(fields[0]) + 1
                    else:
                        raise RuntimeError("Frozen title trace exceeded bounded drain")
                shots.append(debug_client.capture_bmp(client, deadline=navigation_deadline))
                if sd_root:
                    # Qualify the authored SD-backed selector separately from
                    # the eight existing Home/Print/Wi-Fi captures.
                    selector_deadline = time.monotonic() + 900
                    if tracing:
                        client.request("trace navigation")
                        trace_cursor = trace_next_cursor(client, trace_cursor)
                    for command in ("enable 1", "input down 246 236", "input up-pointer 246 236", "enable 0"):
                        client.request(command)
                    trace_cursor = wait_after_input(client, trace_cursor, tracing, 60, "selector: open settings", selector_deadline)
                    wait_for_screen_identity(client, "settings", deadline=selector_deadline)
                    if tracing:
                        trace_cursor = trace_next_cursor(client, trace_cursor)
                    for command in ("enable 1", "input down 180 93", "input up-pointer 180 93", "enable 0"):
                        client.request(command)
                    trace_cursor = wait_after_input(client, trace_cursor, tracing, 60, "selector: open chooser", selector_deadline)
                    wait_for_screen_identity(client, "shared-interfaces", deadline=selector_deadline)
                    require_no_asset_failures(client.request("asset-status"), "interface selector")
                    selector_shot = debug_client.capture_bmp(client, deadline=selector_deadline)
                    (out / "emulated-interface-selector.bmp").write_bytes(selector_shot)
                    bmp_to_png(selector_shot, out / "emulated-interface-selector.png")
                    event("emulated_interface_selector", screen="shared-interfaces", hardware=False)
            except (OSError, RuntimeError, ValueError) as error:
                # Never replay a gesture after an unknown input outcome. Partial
                # screenshots are evidence, not successful navigation coverage.
                traceback.print_exception(error)
                failure = f"Emulated navigation capture failed: {error}"
            finally:
                client.close()
        if not shots and failure is None:
            failure = "No frame arrived over the emulated debug UART within 600 s"
    finally:
        sd_stop.set()
        if sd_hosts:
            event("emulated_sd_requests", requests=sd_hosts[0].requests)
            if failure:
                event("emulated_sd_recent_requests", requests=list(sd_hosts[0].recent_requests))
                event("emulated_sd_recent_debug", traffic=list(sd_hosts[0].recent_debug))
        try:
            os.killpg(process.pid, signal.SIGTERM)
            process.wait(timeout=10)
        except ProcessLookupError:
            pass
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
        reader.join(timeout=5)
        (out / "qemu-emulation.log").write_text("".join(transcript))
    if failure:
        exit_file = out / "qemu-exit.txt"
        st = out / "qemu-strace.txt"
        print("QEMU strace tail:", st.read_text()[-6000:] if st.exists() else "none", flush=True)
        print("QEMU exit record:", exit_file.read_text().strip() if exit_file.exists() else "none (qemu wrapper not run)", flush=True)
        text = "".join(transcript)
        pcs = re.findall(r"\bPC=([0-9a-f]{8})", text)
        print("monitor PC samples:", pcs, flush=True)
        print("".join(t for t in transcript if t.startswith("GDB"))[-3500:], flush=True)
        tool = shutil.which("xtensa-esp-elf-addr2line", path=env["PATH"])
        if tool and pcs:
            subprocess.run([tool, "-pfiaC", "-e", str(build / "smoothie_control_panel.elf"), *["0x" + c for c in pcs]], env=env)
        print("".join(transcript[-40:])[-4000:], flush=True)
        panic_lines = [t for t in transcript if re.search(r"abort|assert|Guru|panic|Panic|E \(|Backtrace|exception|Exception", t)]
        print("OVERFLOW_LINES", "".join(t for t in transcript if re.search(r"overflow|\*\*\*ERROR|Task |task ", t))[:3000], flush=True)
        print("PANIC_LINES", "".join(panic_lines[:30])[:5000], flush=True)
        panic_start = text.find("Guru Meditation Error")
        if panic_start >= 0:
            # Include EXCCAUSE/EXCVADDR and registers, not only the backtrace:
            # a bad pointer and stack exhaustion require different repairs.
            print("PANIC_CONTEXT", text[panic_start:panic_start + 8000], flush=True)
        backtrace = re.search(r"Backtrace:((?: 0x[0-9a-f]+:0x[0-9a-f]+)+)", text)
        tool = shutil.which("xtensa-esp-elf-addr2line", path=env["PATH"]) or shutil.which("xtensa-esp32s3-elf-addr2line", path=env["PATH"])
        if backtrace and tool:
            subprocess.run([tool, "-pfiaC", "-e", str(build / "smoothie_control_panel.elf"), *[f.split(":")[0].strip() for f in backtrace.group(1).split()]], env=env)
        debug_log = out / "qemu-debug.log"
        if debug_log.exists():
            lines = debug_log.read_text(errors="replace").splitlines()
            print(f"qemu-debug.log: {len(lines)} lines, ran {time.monotonic() - started:.1f} s", flush=True)
            # Last translated blocks show where the guest was when QEMU quit; resolve them against the exact ELF.
            addresses = ["0x" + m.group(1) for m in (re.search(r"pc = ([0-9a-f]{8})", l) for l in lines) if m][-40:]
            tool = shutil.which("xtensa-esp-elf-addr2line", path=env["PATH"]) or shutil.which("xtensa-esp32s3-elf-addr2line", path=env["PATH"])
            if tool and addresses:
                subprocess.run([tool, "-pfiaC", "-e", str(build / "smoothie_control_panel.elf"), *dict.fromkeys(addresses)], env=env)
            print("\n".join(l for l in lines if not l.startswith(("0x", " ", "AR", "A0", "A1")) )[-3000:], flush=True)
        raise RuntimeError(failure)
    if scenario:
        (out / "emulated-screenshot.bmp").write_bytes(shots[0])
        bmp_to_png(shots[0], out / "emulated-screenshot.png")
        event("emulate_display_complete", screenshots=len(shots), scenario=scenario, hardware=False)
        return
    if len(shots) != 8:
        raise RuntimeError(f"Expected eight navigation captures, received {len(shots)}")
    # Preserve failed navigation captures for diagnosis; retained images do not imply acceptance.
    (out / "emulated-screenshot.bmp").write_bytes(shots[0])
    bmp_to_png(shots[0], out / "emulated-screenshot.png")
    for index, name in enumerate(("after-boot-next", "after-pwr-click", "home-return", "settings-candidate", "wifi-focused-candidate", "wifi-candidate", "home-restored"), start=1):
        if index < len(shots):
            (out / f"emulated-{name}.bmp").write_bytes(shots[index])
            bmp_to_png(shots[index], out / f"emulated-{name}.png")
    transitions = (
        (0, 1, "BOOT focus movement"),
        (1, 2, "PWR opening Print"),
        (2, 3, "Home return from Print"),
        (3, 4, "opening Settings"),
        (4, 5, "BOOT focus movement to Wi-Fi"),
        (5, 6, "PWR opening Wi-Fi"),
        (6, 7, "Home return from Wi-Fi"),
    )
    for before, after, action in transitions:
        if shots[before] == shots[after]:
            raise RuntimeError(f"Emulated {action} did not change the captured display")
    if shots[0] != shots[7]:
        # Failed jobs retain the transcript but do not return the images.
        # Localise a mismatch without weakening the exact-pixel comparison.
        width, height = struct.unpack_from("<ii", shots[0], 18)
        stride = (width * 3 + 3) & ~3
        for before, after in ((0,3),(3,7),(0,7)):
            changed = 0
            left, top, right, bottom = width, abs(height), -1, -1
            for y in range(abs(height)):
                for x in range(width):
                    offset = 54 + y * stride + x * 3
                    if shots[before][offset:offset+3] != shots[after][offset:offset+3]:
                        changed += 1
                        left, top = min(left,x), min(top,y)
                        right, bottom = max(right,x), max(bottom,y)
            event("emulated_home_difference", before=before, after=after, changed=changed,
                  bounds=[left,top,right,bottom] if changed else None)
        raise RuntimeError("Emulated Home did not restore its original pixels")
    if "failed background validation:" in "".join(transcript):
        raise RuntimeError("Emulated package validation failed; retained captures do not qualify navigation")
    event("emulate_display_complete", screenshots=len(shots), hardware=False)


def export_flash_bundle(build, out):
    """Retain exactly the SDK flash manifest and its addressed images.

    Offsets/settings come from ESP-IDF, never a hand-maintained flash command.
    Reject escaped inputs before copying anything out of the private build.
    """
    build = build.resolve(strict=True)
    manifest = json.loads((build / "flasher_args.json").read_text())
    files = manifest.get("flash_files")
    if not isinstance(files, dict) or not files:
        raise ValueError("SDK flash manifest has no images")
    images = []
    for offset, name in files.items():
        if not isinstance(offset, str) or not isinstance(name, str):
            raise ValueError("Invalid SDK flash image entry")
        address = int(offset, 0)
        relative = Path(name)
        source = (build / relative).resolve(strict=True)
        if address < 0 or relative.is_absolute() or ".." in relative.parts or not source.is_relative_to(build) or not source.is_file():
            raise ValueError("SDK flash image escapes build directory")
        images.append((relative, source))
    for relative, source in images:
        destination = out / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, destination)
    shutil.copy2(build / "flasher_args.json", out / "flasher_args.json")
    shutil.copy2(build / "flash_args", out / "flash_args")
    shutil.copy2(build / "config/sdkconfig.json", out / "sdkconfig.json")


def export_diagnostic_image(build, out, image_name):
    """Export only the application and its configuration for a diagnostic trial."""
    if image_name != "smoothie_control_panel":
        raise ValueError("Diagnostic export requires the application image")
    image = build / (image_name + ".bin")
    config = build / "config/sdkconfig.json"
    if not image.is_file() or not config.is_file():
        raise FileNotFoundError("Diagnostic application image or configuration missing")
    shutil.copy2(image, out / image.name)
    shutil.copy2(config, out / "sdkconfig.json")


def extract_sdk(archive, dependencies):
    """Unpack the pinned release privately so an interrupted extraction is never reused."""
    root = archive.stem
    destination = dependencies / root
    # The marker travels with the directory. Losing the process between
    # the rename and updating the old shared marker is recoverable.
    marker = ".sc-extracted"
    if destination.exists() or destination.is_symlink():
        if not destination.is_symlink() and (destination / marker).is_file() and (destination / "tools/idf.py").is_file():
            return
        raise FileExistsError(f"Unmarked SDK directory already exists: {destination}")
    with tempfile.TemporaryDirectory(prefix="unpacking-", dir=dependencies) as stage:
        # The staging directory starts empty. ZipFile creates ordinary files
        # and directories, never links. No per-member filesystem walk is needed.
        with zipfile.ZipFile(archive) as bundle:
            for entry in bundle.infolist():
                parts = entry.filename.split("/")
                if parts[0] != root or ".." in parts or "\\" in entry.filename:
                    raise ValueError("SDK archive path escapes dependency directory")
            bundle.extractall(stage)
        candidate = Path(stage) / root
        if not (candidate / "tools/idf.py").is_file():
            raise ValueError("SDK archive does not contain its build tool")
        (candidate / marker).touch(exist_ok=False)
        candidate.rename(destination)


def prepare_sdk(dependencies):
    """Shared pinned source preparation, called only while owning the cache lock."""
    dependencies.mkdir(exist_ok=True)
    archive = dependencies / "esp-idf-v5.5.2.zip"
    event("download_sdk", version="5.5.2")
    download("https://dl.espressif.com/github_assets/espressif/esp-idf/releases/download/v5.5.2/esp-idf-v5.5.2.zip", archive,
        "2c7b0f38185a74eac04f1a7c7e09786cac5e271f76ffc4e672c2e5735e626e1d")
    sdk_ready = dependencies / "sdk-extracted"
    if not sdk_ready.exists():
        extract_sdk(archive, dependencies)
        sdk_ready.touch()
    sdk = dependencies / archive.stem
    if sdk.is_symlink() or not (sdk / "tools/idf.py").is_file():
        raise ValueError("Pinned ESP-IDF source is missing or incomplete")
    return sdk


def prepare_wamr(archive, digest):
    """Reuse the pinned, immutable runtime tree under the dependency lock.

    A previous job can still be compiling after it releases that lock.
    Extracting on top of its directory truncates files while it reads them.
    Keep the old unmarked tree separate, and publish this one in a single rename.
    """
    destination = archive.parent / ("wamr-source-" + digest)
    marker = ".sc-extracted"
    entry = Path("build-scripts/runtime_lib.cmake")
    if destination.exists() or destination.is_symlink():
        if (not destination.is_symlink() and (destination / entry).is_file()
                and (destination / marker).is_file() and (destination / marker).read_text() == digest):
            return destination
        raise FileExistsError(f"Incomplete WAMR source directory: {destination}")
    with tempfile.TemporaryDirectory(prefix="wamr-unpacking-", dir=archive.parent) as stage:
        with tarfile.open(archive) as bundle:
            bundle.extractall(stage, filter="data")
        root = Path(stage)
        candidates = list(root.iterdir())
        if len(candidates) != 1 or candidates[0].is_symlink() or not (candidates[0] / entry).is_file():
            raise ValueError("WAMR archive does not contain one runtime source tree")
        candidate = candidates[0]
        with (candidate / marker).open("x") as record:
            record.write(digest)
        candidate.rename(destination)
    return destination


def main(resources):
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--sdk-tests-only", action="store_true")
    parser.add_argument("--network-tests-only", action="store_true")
    parser.add_argument("--rescue-only", action="store_true", help="Build the independent S3 USB rescue image")
    parser.add_argument("--recovery-fixture", action="store_true", help="Deliberately faulty OTA acceptance image; requires rescue-only")
    parser.add_argument("--target", choices=("esp32s3", "esp32c6"), default="esp32s3", help="chip target; esp32c6 builds the image only (QEMU and SDK tests are S3-only)")
    parser.add_argument("--debug-usb", action="store_true")
    parser.add_argument("--s3-usb-local-only", action="store_true")
    parser.add_argument("--size-optimized", action="store_true")
    parser.add_argument("--reuse-emulator-toolchain", action="store_true",
                        help="Use the separately locked, pinned emulator toolchain cache")
    parser.add_argument("--diagnostic-image-only", action="store_true", help="Export the application and configuration without debug symbols or a flash bundle")
    parser.add_argument("--extra-config", action="append", default=[], help="Diagnostic CONFIG_NAME=VALUE appended to the confirmed-profile defaults")
    parser.add_argument("--emulate-display", action="store_true")
    parser.add_argument("--emulate-internal-content", action="store_true", help="Virtual board with SD unavailable; qualify the linked demo")
    parser.add_argument("--emulate-sd-import", action="store_true", help="Exercise synthetic serial SD publication and worker stack headroom")
    parser.add_argument("--emulate-scenario", metavar="PATH[:ARGS]", help="Emulation-only script run after Home instead of the default navigation (e.g. firmware/tools/emulate_scenario_screens.py:measure,persist)")
    parser.add_argument("--confirmed-board-profile", choices=("waveshare-original-touch-185","waveshare-c6-touch-amoled-216","elecrow-crowpanel-advance-50","waveshare-349-bar","waveshare-241-amoled"))
    args = parser.parse_args()
    ai_script, _, ai_mode = (args.emulate_scenario or "").partition(":")
    dialog_fixture = ai_script == "firmware/tools/emulate_scenario_runtime_dialog.py"
    if dialog_fixture and (not args.emulate_display or not args.emulate_internal_content or ai_mode):
        parser.error("Runtime dialog qualification requires emulation with built-in content and no scenario arguments")
    ai_publication = ai_mode if ai_script == "firmware/tools/emulate_scenario_screen_ai.py" and ai_mode in ("publish", "scoped", "all", "refine", "rectangle", "rectangle-discard", "reboot", "fallback") else None
    kilo_scenario = ai_script == "firmware/tools/emulate_scenario_screen_ai.py" and ai_mode in ("kilo-scoped", "kilo-all")
    if ai_publication and (not args.emulate_display or args.emulate_internal_content or args.extra_config):
        parser.error("Screen AI publication needs emulated SD and owns the fixture configuration")
    if kilo_scenario and (not args.emulate_display or args.emulate_internal_content or
                          "CONFIG_SC_SCREEN_AI_KILO_DIRECT=y" not in args.extra_config):
        parser.error("Kilo screen AI qualification needs emulated SD and direct Kilo generation enabled")
    if args.diagnostic_image_only and (not args.debug_usb or not args.confirmed_board_profile or args.rescue_only or args.sdk_tests_only or args.network_tests_only or args.emulate_display):
        parser.error("Diagnostic image export requires a confirmed physical application profile and debug USB")
    if args.emulate_sd_import and (not args.emulate_display or args.emulate_internal_content):
        parser.error("SD import qualification requires emulation with SD")
    if args.debug_usb and args.target == "esp32c6":
        parser.error("C6 does not support framed USB debug; use its serial console")
    if args.recovery_fixture and not args.rescue_only:
        parser.error("Fault fixture requires rescue-only")
    if args.rescue_only and (args.target != "esp32s3" or args.sdk_tests_only or args.emulate_display):
        parser.error("Rescue is an independent physical-S3 image")
    if args.s3_usb_local_only and (args.target != "esp32s3" or args.sdk_tests_only or
                                   args.rescue_only or args.emulate_display or
                                   args.confirmed_board_profile != "waveshare-original-touch-185" or
                                   not args.debug_usb):
        parser.error("USB-only health requires S3 target, confirmed original-touch board, and debug USB")
    identity = os.environ.get("NI_BUILD_REMOTE_JOB")
    if not identity or Path("/etc/hostname").read_text().strip() != "ubuntu-vm":
        raise SystemExit("Target compilation requires a ni-build remote job on ni-vm")
    source = Path.cwd()
    # Compiler outputs belong to this dispatcher job. Versioned dependencies
    # are task-owned scratch, locked across attempts and removed at handoff.
    job = source.parent
    # Keep QEMU's mutable tools separate from physical-board builds and move
    # this cache generation forward so a stale prior-generation lock cannot
    # serialize fresh emulator qualification indefinitely. Pinned downloads
    # remain verified, and this generation is shared by later emulator jobs.
    use_emulator_cache = uses_emulator_dependency_cache(args)
    cache = Path("/data/smoothie-control-emulator-network-deps-20261025" if
                 use_emulator_cache else
                 "/data/smoothie-control-esp32-validation-deps-20261013")
    cache.mkdir(exist_ok=True)
    (cache / ".scratch-reaper").touch()
    dependency_lock = (cache / "dependencies.lock").open("a")
    fcntl.flock(dependency_lock, fcntl.LOCK_EX)
    dependencies = cache / "dependencies"
    sdk = prepare_sdk(dependencies)
    python_archive = dependencies / "cpython-3.12.15.tar.gz"
    python_sha256 = "5864001bf969db329fadc2b654c4878c6027d170c6bd77e28f88666260bcaf63"
    if use_emulator_cache:
        reuse_verified_archive(
            Path("/data/smoothie-control-esp32-validation-deps-20261013/dependencies") / python_archive.name,
            python_archive, python_sha256,
        )
    download("https://github.com/astral-sh/python-build-standalone/releases/download/20261009/cpython-3.12.15%2B20261009-x86_64-unknown-linux-gnu-install_only.tar.gz", python_archive,
        python_sha256)
    python_ready = dependencies / "python-extracted"
    if not python_ready.exists():
        with tarfile.open(python_archive) as bundle:
            bundle.extractall(dependencies, filter="data")
        python_ready.touch()
    bootstrap_python = dependencies / "python/bin/python3"
    tools = cache / "idf-tools"
    temporary = job / "temporary"
    temporary.mkdir()
    component_cache = job / "managed-components-cache"
    component_cache.mkdir(exist_ok=True)
    env = dict(os.environ, TMPDIR=str(temporary), IDF_PATH=str(sdk), IDF_TOOLS_PATH=str(tools), IDF_PYTHON_CHECK_CONSTRAINTS="yes", IDF_COMPONENT_CACHE_PATH=str(component_cache), PIP_NO_CACHE_DIR="1", CMAKE_BUILD_PARALLEL_LEVEL="16")
    if use_emulator_cache:
        # Keep the SDK manifest's pinned digests while using Espressif's asset mirror.
        env.setdefault("IDF_GITHUB_ASSETS", "dl.espressif.com/github_assets")
    event("install_target_tools", target=args.target)
    idf_tools = [str(bootstrap_python), str(sdk / "tools/idf_tools.py"), "--non-interactive"]
    run(idf_tools + ["install", "--targets=" + args.target], env)
    run(idf_tools + ["install-python-env", "--features=core"], env)
    exports = subprocess.check_output(idf_tools + ["export", "--format=key-value"], env=env, text=True)
    for line in exports.splitlines():
        name, separator, value = line.partition("=")
        if separator and name in {"PATH", "IDF_PYTHON_ENV_PATH", "OPENOCD_SCRIPTS", "ESP_ROM_ELF_DIR"}:
            env[name] = value.replace("$PATH", env["PATH"]).replace("${PATH}", env["PATH"])
    python = Path(env["IDF_PYTHON_ENV_PATH"]) / "bin/python"
    run([str(python), "-m", "pip", "install", "cmake==3.30.5", "ninja==1.11.1.4"], env)
    env["PATH"] = str(python.parent) + os.pathsep + env["PATH"]
    real_ninja = shutil.which("ninja", path=env["PATH"])
    if real_ninja is None:
        raise RuntimeError("Pinned Ninja installation did not provide a command")
    build_tools = job / "build-tools"
    build_tools.mkdir()
    ninja = build_tools / "ninja"
    ninja.write_text("#!/bin/sh\nexec " + shlex.quote(real_ninja) + " -j16 -k0 \"$@\"\n")
    ninja.chmod(0o755)
    env["PATH"] = str(build_tools) + os.pathsep + env["PATH"]
    wamr_archive = dependencies / "wamr-2.4.4.tar.gz"
    event("download_wamr", version="2.4.4")
    wamr_digest = "03ad51037f06235577b765ee042a462326d8919300107af4546719c35525b298"
    if use_emulator_cache:
        reuse_verified_archive(Path("/data/smoothie-control-esp32-validation-deps-20261013/dependencies/wamr-2.4.4.tar.gz"),
                               wamr_archive, wamr_digest)
    download("https://codeload.github.com/bytecodealliance/wasm-micro-runtime/tar.gz/refs/tags/WAMR-2.4.4",
             wamr_archive, wamr_digest)
    wamr = prepare_wamr(wamr_archive, wamr_digest)
    env["WAMR_ROOT"] = str(wamr)
    if needs_qemu_tools(args.target, args.rescue_only, args.network_tests_only):
        # QEMU is a shared IDF tool, so install it while the shared tool cache
        # is locked. Its later execution uses only this job's build and cache.
        qemu_deb = dependencies / "libslirp0_4.9.1-1ubuntu1.1_amd64.deb"
        # Reuse the verified shared copy before requesting the pinned Ubuntu package.
        reuse_verified_archive(Path("/data/smoothie-control-esp32-validation-deps-20261013/dependencies/libslirp0_4.9.1-1ubuntu1.1_amd64.deb"),
                               qemu_deb, "bfc8e5afed3287ecd28675fd683913e6b3c9d73bd16a63bc8f45cc3b7e6f83fb")
        download("https://archive.ubuntu.com/ubuntu/pool/main/libs/libslirp/libslirp0_4.9.1-1ubuntu1.1_amd64.deb", qemu_deb,
            "bfc8e5afed3287ecd28675fd683913e6b3c9d73bd16a63bc8f45cc3b7e6f83fb")
        qemu_libraries = cache / "qemu-libraries"
        qemu_libraries.mkdir(exist_ok=True)
        run(["dpkg-deb", "--extract", str(qemu_deb), str(qemu_libraries)], env)
        run(idf_tools + ["install", "qemu-xtensa"], env)
        exports = subprocess.check_output(idf_tools + ["export", "--format=key-value"], env=env, text=True)
        for line in exports.splitlines():
            name, separator, value = line.partition("=")
            if separator and name == "PATH":
                env[name] = value.replace("$PATH", env["PATH"]).replace("${PATH}", env["PATH"])
        env["LD_LIBRARY_PATH"] = str(qemu_libraries / "usr/lib/x86_64-linux-gnu") + os.pathsep + env.get("LD_LIBRARY_PATH", "")
    # Shared downloads, SDK tools, Python packages and QEMU installation are
    # ready. Builds and tests write only to this dispatcher's private paths.
    dependency_lock.close()
    work = job / "build-source"
    shutil.copytree(source, work, symlinks=True)
    if ai_script == "firmware/tools/emulate_scenario_recovery_chooser.py":
        from emulate_scenario_recovery_chooser import RECOVERY_SHELL_MODES, disable_builtin_fallback

        if ai_mode in RECOVERY_SHELL_MODES:
            disable_builtin_fallback(work)
    if dialog_fixture:
        from emulate_scenario_runtime_dialog import stage_builtin

        stage_builtin(work)
    for component, target in {"sc_contracts": "../../contracts/native", "sc_core": "../../native/core", "sc_plugins": "../../native/plugins", "sc_machine": "../../native/machine"}.items():
        alias = work / "firmware/components" / component
        if not alias.exists():
            alias.symlink_to(target, target_is_directory=True)
    out = source / "target-output"
    out.mkdir()
    if not args.sdk_tests_only and not args.network_tests_only:
        event("configure_and_build", target=args.target, sdk="5.5.2")
        build = job / "idf-build"
        # The overlay image must exist before CMake configures the build (it is flashed into the "content" partition).
        emulated_sd_root = None
        defaults = None
        build_actions = ["build"]
        if args.emulate_display:
            scenario_path = (args.emulate_scenario or "").partition(":")[0]
            plugin_fixture = scenario_path == "firmware/tools/emulate_scenario_plugin_hello.py"
            web_console_fixture = scenario_path == "firmware/tools/emulate_scenario_web_console.py"
            fonts_src = None
            recovery_fixture = ai_script == "firmware/tools/emulate_scenario_recovery_chooser.py"
            if not args.emulate_internal_content or plugin_fixture or web_console_fixture or recovery_fixture or ai_publication:
                # Resolve the pinned fonts in this job. An empty shared cache must
                # not silently turn a card-backed run into an empty-card test.
                staging_defaults = board_defaults_with_extra(work, args)
                config_build = build
                config_options = []
                if ai_publication:
                    # The editor's final config needs the staged SD and the fixture certificate.
                    config_build = job / "idf-sd-fonts"
                    config_options = ["-D", "SDKCONFIG=" + str(config_build / "sdkconfig")]
                run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(work / "firmware"), "-B", str(config_build), "-D", "SC_TARGET=" + args.target, "-D", "WAMR_ROOT=" + str(wamr), "-D", "SDKCONFIG_DEFAULTS=" + str(staging_defaults), "-D", "SC_EMULATED_NO_SD=OFF", *config_options, "reconfigure"], env)
                fonts_src = work / "firmware/managed_components/lvgl__lvgl/src/font"
                if not fonts_src.is_dir():
                    raise RuntimeError("Resolved LVGL component has no fonts for the emulated SD fixture")
                if not ai_publication:
                    defaults = staging_defaults
                    # Register the newly staged content image in the QEMU flash map.
                    build_actions.insert(0, "reconfigure")
            emulated_sd_root = stage_sd_content(
                python, work, build, out, env,
                interfaces=(("plugin-hello", "shared") if plugin_fixture else
                            ("demo", "shared") if web_console_fixture else None),
                extra_interfaces=("plugin-hello",) if plugin_fixture else (),
                ai_publication=ai_mode.removeprefix("kilo-") if kilo_scenario else ai_publication,
                fonts_src=fonts_src,
                recovery_catalogue=ai_mode if recovery_fixture else None,
            )
        if ai_publication:
            from emulate_scenario_screen_ai import generation_fixture
            if emulated_sd_root is None:
                raise RuntimeError("Screen AI publication fixture requires the staged SD card")
            short_rectangle = ai_publication in ("rectangle", "rectangle-discard")
            fixture_mode = "publish" if short_rectangle or ai_publication == "reboot" else ai_publication
            certificate, port, fallback_port = resources.enter_context(
                generation_fixture(job / "screen-ai-private", mode=fixture_mode, short_rectangle=short_rectangle))
            shutil.copyfile(certificate, work / "firmware/screen-ai-fixture.pem")
            args.extra_config = [
                f'CONFIG_SC_SCREEN_AI_PRIMARY_URL="https://10.0.2.2:{port}/edit"',
                'CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE=y',
                'CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE_PATH="screen-ai-fixture.pem"',
                'CONFIG_MBEDTLS_HARDWARE_AES=n',
                'CONFIG_MBEDTLS_HARDWARE_MPI=n',
                'CONFIG_SC_MACHINE_ENABLED=n',
            ]
            if fallback_port:
                args.extra_config.append(f'CONFIG_SC_SCREEN_AI_FALLBACK_URL="https://10.0.2.2:{fallback_port}/edit"')
            if short_rectangle:
                args.extra_config.append("CONFIG_SC_EMULATED_SHORT_RECTANGLE=y")
            (emulated_sd_root / "config.yaml").write_text('wifi.ssid: "Smoothie emulated fixture"\nlive.enabled: false\n')
        if kilo_scenario:
            (emulated_sd_root / "config.yaml").write_text('wifi.ssid: "Smoothie emulated fixture"\nlive.enabled: false\n')
            args.extra_config.extend(("CONFIG_MBEDTLS_HARDWARE_AES=n", "CONFIG_MBEDTLS_HARDWARE_MPI=n",
                                      "CONFIG_SC_MACHINE_ENABLED=n"))
        if args.rescue_only:
            run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(work / "firmware/recovery"), "-B", str(build), "-D", "SC_RECOVERY_FIXTURE=" + ("ON" if args.recovery_fixture else "OFF"), "build"], env)
        else:
            if args.emulate_internal_content and not args.emulate_display:
                raise ValueError("Internal-content qualification requires the virtual display")
            if defaults is None:
                defaults = board_defaults_with_extra(work, args)
            run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(work / "firmware"), "-B", str(build), "-D", "SC_TARGET=" + args.target, "-D", "WAMR_ROOT=" + str(wamr), "-D", "SDKCONFIG_DEFAULTS=" + str(defaults), "-D", "SC_EMULATED_NO_SD=" + ("ON" if args.emulate_internal_content else "OFF"), *build_actions], env)
        image_name = "smoothie_control_rescue" if args.rescue_only else "smoothie_control_panel"
        if args.diagnostic_image_only:
            export_diagnostic_image(build, out, image_name)
        else:
            for name in (image_name+".elf", image_name+".bin", image_name+".map", "project_description.json", "size.json"):
                artifact = build / name
                if artifact.exists():
                    exported_name = name.replace("smoothie_control_rescue", "deliberately_faulty_ota_fixture") if args.recovery_fixture else name
                    shutil.copy2(artifact, out / exported_name)
            if not args.emulate_display and not args.recovery_fixture:  # test fixtures never export a provisioning bundle
                export_flash_bundle(build, out)
        stack_usage = []
        for stack_file in (build / "esp-idf/main").rglob("*.su"):
            stack_usage.extend(stack_file.read_text().splitlines())
        (out / "main-stack-usage.txt").write_text("\n".join(stack_usage) + "\n")
        platform_stack_usage = []
        for stack_file in (build / "esp-idf/sc_platform").rglob("*.su"):
            platform_stack_usage.extend(stack_file.read_text().splitlines())
        (out / "platform-stack-usage.txt").write_text("\n".join(platform_stack_usage) + "\n")
        core_stack_usage = []
        for stack_file in (build / "esp-idf/sc_core").rglob("*.su"):
            core_stack_usage.extend(stack_file.read_text().splitlines())
        (out / "core-stack-usage.txt").write_text("\n".join(core_stack_usage) + "\n")
        event("target_build_complete", target=args.target, flashed=False)
        if args.rescue_only:
            return
        if args.target != "esp32s3":
            return
    if args.network_tests_only:
        from emulated_network_test import run_network_tests
        run_network_tests(python, sdk, env, out, work)
        return
    if args.emulate_display:
        emulate_display(python, sdk, build, env, out, work, emulated_sd_root, args.emulate_internal_content, args.emulate_sd_import, args.emulate_scenario)
        # Qualify the renderer and platform cases against this same snapshot.
    event("build_sdk_tests", target="esp32s3")
    test_build = job / "idf-test-build"
    test_project = work / "firmware/tests/idf"
    font_sources = work / "firmware/managed_components/lvgl__lvgl/src/font"
    if not font_sources.is_dir():
        run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C",
             str(test_project), "-B", str(test_build), "reconfigure"], env)
        font_sources = test_project / "managed_components/lvgl__lvgl/src/font"
    if not font_sources.is_dir():
        raise RuntimeError(f"LVGL font sources missing from the resolved component: {font_sources}")
    fixture_fonts = job / "sdk-fixture-fonts"
    run([sys.executable, str(work / "firmware/tools/generate_sd_fonts.py"),
         "--lvgl-fonts", str(font_sources), "--symbol-font", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
         "--out", str(fixture_fonts)], env)
    fixture = test_project / "main/test_font_fixture.hpp"
    with fixture.open("w") as stream:
        for size in (12,):
            data = (fixture_fonts / f"montserrat-{size}.bin").read_bytes()
            stream.write(f"static const unsigned char font_{size}[] = {{")
            stream.write(",".join(str(byte) for byte in data))
            stream.write("};\n")
    run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(test_project), "-B", str(test_build), "build"], env)
    # Retain exact emulator symbols even if a real decoder case panics.
    if not args.diagnostic_image_only:
        for suffix in ("elf","map"):
            shutil.copy2(test_build/("smoothie_control_platform_tests."+suffix),out/("sdk-tests."+suffix))
    event("run_sdk_tests_in_qemu", target="esp32s3", hardware=False)
    process = subprocess.Popen([str(python), str(sdk / "tools/idf.py"), "-C", str(test_project), "-B", str(test_build), "qemu"],
        env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1, start_new_session=True)
    timed_out = threading.Event()
    def terminate_owned_test():
        timed_out.set()
        try:
            os.killpg(process.pid, signal.SIGTERM)
        except ProcessLookupError:
            pass
    # This is a bounded boot/test requirement, not a guard on another job.
    deadline = threading.Timer(120, terminate_owned_test)
    deadline.start()
    transcript = []
    finished = False
    panic_lines = None
    try:
        for line in process.stdout:
            transcript.append(line)
            print(line, end="", flush=True)
            if "Guru Meditation Error" in line:
                panic_lines = 24
            elif panic_lines is not None:
                panic_lines -= 1
                if panic_lines == 0:
                    os.killpg(process.pid, signal.SIGTERM)
                    break
            if "SC_PLATFORM_UNITY_FINISHED" in line:
                finished = True
                os.killpg(process.pid, signal.SIGTERM)
                break
        try:
            process.wait(timeout=10)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
    finally:
        deadline.cancel()
        process.stdout.close()
        if process.returncode is None:
            os.killpg(process.pid, signal.SIGKILL)
            process.wait()
    text = "".join(transcript)
    (out / "qemu-tests.log").write_text(text)
    if "Guru Meditation Error" in text:
        # Decode the Xtensa windowed return address from the exact failing ELF.
        addresses = sorted({hex((int(value,16)&0x3fffffff)|0x40000000) for value in
            re.findall(r"A0\s*:\s*(0x[0-9a-fA-F]+)",text)})
        tool = shutil.which("xtensa-esp-elf-addr2line",path=env["PATH"]) or shutil.which("xtensa-esp32s3-elf-addr2line",path=env["PATH"])
        if tool and addresses:
            run([tool,"-pfiaC","-e",str(test_build/"smoothie_control_platform_tests.elf"),*addresses],env)
    if timed_out.is_set() or not finished or "0 Failures" not in text:
        raise RuntimeError("ESP32-S3 QEMU SDK tests did not finish with zero Unity failures")
    validate_sdk_transcript(text)
    write_render_preview(text,out/"render-preview.png")
    event("sdk_qemu_tests_complete", target="esp32s3", hardware=False)


if __name__ == "__main__":
    with contextlib.ExitStack() as resources:
        main(resources)
