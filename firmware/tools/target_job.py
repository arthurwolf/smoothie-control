#!/usr/bin/env python3
"""Pinned ESP32-S3 build inside a hash-verified ni-build whole-job snapshot.

Dependency and compiler work occurs on ni-vm only. Never opens a device, flashes,
connects to a controller, or edits the authoritative source tree.
"""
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
import subprocess
import sys
import tarfile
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
    "diagnostics bound recent records and redact credential identities",
    "real FreeRTOS executor drains accepted work before shutdown",
    "SDK endpoint validation follows compiled network capabilities",
    "target mbedTLS authenticates approval and revokes changed fields",
    "headless LVGL paints production color clipping and circle mask",
    "headless LVGL preserves icon size and centers antialiased button text",
    "narrow icon buttons preserve a readable single-line caption beside key hints",
    "partial title repaint preserves every glyph across narrow damage regions",
    "headless LVGL paints engine decorations with exact alpha and bounded partial repaint",
    "headless LVGL breaks, clamps, ellipsizes and aligns authored text like its measurement",
    "headless LVGL draws arcs as pies, closes polylines and anchors canvas text",
    "headless LVGL colours components from the theme and paints no surface nobody authored",
    "headless LVGL paints actual recovery shell without SD fonts",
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


def download(url, path, expected=None):
    if not path.exists():
        partial = path.with_suffix(path.suffix + ".partial")
        with urllib.request.urlopen(url, timeout=120) as source, partial.open("wb") as target:
            shutil.copyfileobj(source, target, 1024 * 1024)
        partial.replace(path)
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    actual = digest.hexdigest()
    if expected is not None and actual != expected:
        raise ValueError("Dependency archive checksum mismatch: " + str(path))
    event("dependency_archive", url=url, sha256=actual, bytes=path.stat().st_size)


def run(argv, env=None, cwd=None):
    subprocess.run(argv, env=env, cwd=cwd, check=True)


def board_defaults(work, confirmed_profile, debug_usb=False, size_optimized=False, emulated=False):
    """Select hardware only after the caller confirms the purchased model.

    Write a private build input; never mark the source checkout confirmed.
    """
    original = work / "firmware/sdkconfig.defaults"
    if confirmed_profile is None and not debug_usb and not size_optimized and not emulated:
        return original
    if confirmed_profile == "waveshare-c6-touch-amoled-216":
        return original  # The esp32c6 overlay selects this board; nothing to append.
    if confirmed_profile not in (None,"waveshare-original-touch-185"):
        raise ValueError("No complete supported profile for confirmed board")
    configured = work / "firmware/sdkconfig.confirmed.defaults"
    configured.write_text(original.read_text() + "\n" + (
        "CONFIG_SC_BOARD_UNCONFIGURED=n\n"
        "CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH=y\n"
        "CONFIG_SC_PROFILE_CONFIRMED=y\n" if confirmed_profile else "") + ("\nCONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=n\nCONFIG_ESP_CONSOLE_NONE=y\nCONFIG_ESP_CONSOLE_SECONDARY_NONE=y\nCONFIG_SC_DEBUG_USB=y\nCONFIG_SC_DEBUG_TRACE=y\n" if debug_usb else ""))
    if emulated:
        # Emulation only: virtual board, debug protocol on UART1, no USB stack. Never flash this image.
        with configured.open("a") as defaults:
            defaults.write("\nCONFIG_SC_BOARD_UNCONFIGURED=n\nCONFIG_SC_BOARD_EMULATED=y\nCONFIG_MBEDTLS_HARDWARE_SHA=n\nCONFIG_ESP_MAIN_TASK_STACK_SIZE=98304\nCONFIG_FREERTOS_WATCHPOINT_END_OF_STACK=y\nCONFIG_SC_USB_COMPOSITE=n\nCONFIG_SC_DEBUG_UART=y\nCONFIG_SC_DEBUG_TRACE=y\nCONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_240=n\nCONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_160=y\nCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=n\nCONFIG_SPIRAM_MEMTEST=n\nCONFIG_SPIRAM_SPEED_80M=n\nCONFIG_SPIRAM_SPEED_40M=y\nCONFIG_PARTITION_TABLE_CUSTOM_FILENAME=\"partitions/qemu-16mb.csv\"\n")
    if size_optimized:
        with configured.open("a") as defaults:
            defaults.write("\nCONFIG_COMPILER_OPTIMIZATION_PERF=n\nCONFIG_COMPILER_OPTIMIZATION_SIZE=y\n")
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


EMULATED_OVERLAY_SUBTREES = ("data", "shared", "interfaces/demo", "interfaces/universal-small")


def stage_sd_content(python, source, build, out, env):
    """Stage the real SD content tree (interfaces, shared screens, fonts) for the emulated card; None if unavailable."""
    fonts_src = next(iter(Path("/data").glob("smoothie-control-esp32-validation-deps-*/managed-components-cache/*/lvgl__lvgl_*/src/font")), None)
    if fonts_src is None:
        fonts_src = next(iter(build.parent.glob("**/lvgl__lvgl*/src/font")), None)
    if fonts_src is None:
        event("emulated_sd_stage", status="no LVGL font sources; SD stays empty")
        return None
    symbol = Path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")
    sd = out / "sd-card"
    fonts = out / "sd-fonts"
    run([sys.executable, str(source / "firmware/tools/generate_sd_fonts.py"), "--lvgl-fonts", str(fonts_src), "--symbol-font", str(symbol), "--out", str(fonts)], env)
    run([sys.executable, str(source / "firmware/tools/build_sd_content.py"), "--out", str(sd), "--fonts", str(fonts)], env)
    event("emulated_sd_stage", status="staged", root=str(sd))
    # The serial link carries only a few KB/s, so the bulk of the card is flashed as a read-only overlay (the partition
    # holds about 11 MB; the host keeps the complete tree for writes and anything outside the overlay).
    # A selection record (revisions.cpp encode_selection) makes the app open the bundled demo interface instead of the
    # recovery screen. Generation 1 lives in slot 1 (generation % 2). Emulation-only staging; real cards are untouched.
    manifest = (sd / "interfaces/demo/package.yaml").read_bytes()
    prefix = f"SCSEL1\n1\ninterface-demo\n{hashlib.sha256(manifest).hexdigest()}\n"
    (sd / "selection.1").write_text(prefix + hashlib.sha256(prefix.encode()).hexdigest() + "\n")
    overlay = out / "emulated-content.bin"
    subtrees = [item for name in EMULATED_OVERLAY_SUBTREES for item in ("--subtree", name)]
    run([sys.executable, str(source / "firmware/tools/pack_emulated_content.py"), "--root", str(sd), "--out", str(overlay), *subtrees], env)
    env["SC_EMULATED_CONTENT_IMAGE"] = str(overlay)
    return sd


def emulate_display(python, sdk, build, env, out, source, sd_root):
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
        sd_thread = threading.Thread(target=emulated_sd_host.connect_and_serve, args=(sd_root, port, sd_stop, sd_hosts, sd_port), daemon=True)
        sd_thread.start()
    event("emulate_display_boot", port=port, sd_port=sd_port, hardware=False)
    process = subprocess.Popen([str(python), str(sdk / "tools/idf.py"), "-C", str(source / "firmware"), "-B", str(build), "qemu",
        "--qemu-extra-args", f"-serial tcp:127.0.0.1:{port},server,nowait -global driver=ssi_psram,property=size_mbytes,value=8 -monitor tcp:127.0.0.1:{monitor_port},server,nowait -gdb tcp:127.0.0.1:{gdb_port} -d guest_errors,unimp,cpu_reset -D {out / 'qemu-debug.log'}"],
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
        while time.monotonic() < deadline and not shots:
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
            if time.monotonic() - started < 330:  # ROM-served content loads in-guest (software SHA-256 is slow), so no SD traffic marks completion
                continue
            # The content loads over the slow emulated serial link: capture once the SD card has been idle for 15 s
            # (or after 200 s regardless).
            if sd_hosts and time.monotonic() - sd_hosts[0].last_request < 15 and time.monotonic() - started < 200:
                continue
            try:
                client = debug_client.Client(f"tcp:127.0.0.1:{sd_port if sd_root else port}", 8)
            except OSError:
                continue
            try:
                hello = client.request("hello")
                if not hello.startswith("1 "):
                    continue
                shots.append(debug_client.capture_bmp(client))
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
                client.press_button("boot")
                time.sleep(3)
                shots.append(debug_client.capture_bmp(client))
                try:
                    client.press_button("pwr")
                except (OSError, RuntimeError, ValueError) as error:
                    event("emulate_pwr_click", status="press failed", error=str(error))
                client.close()
                # Activating a button reloads content over the slow emulated serial link: wait, then use a fresh connection.
                time.sleep(25)
                client = debug_client.Client(f"tcp:127.0.0.1:{sd_port if sd_root else port}", 120)  # the guest reloads content after a click and answers slowly
                shots.append(debug_client.capture_bmp(client))
                # Drive the actual demo through the public input route,
                # rather than replacing content or drawing a fixture.
                # Home's Settings tile occupies this point on the fixed
                # 360-pixel virtual panel; captures remain the authority
                # for which screen was reached.
                # Demo file navigation replaces the root, so Back can report
                # at_root. Use the authored visible Home button instead.
                for command in ("enable 1", "input down 225 310", "input up-pointer 225 310", "enable 0"):
                    event("emulated_nav_back", command=command, response=client.request(command))
                time.sleep(60)  # content reload over the emulated link is slow; 25 s captured the old frame
                shots.append(debug_client.capture_bmp(client))
                client.request("enable 1")
                try:
                    event("emulated_nav_tap", down=client.request("input down 250 270"), up=client.request("input up-pointer 250 270"))
                finally:
                    client.request("enable 0")
                time.sleep(60)
                shots.append(debug_client.capture_bmp(client))
                event("emulated_asset_status", response=client.request("asset-status"))
                # Exercise the same debounced two-button route as the panel:
                # Settings starts without focus, then Choose interface, Bed,
                # Motion, Extrusion and Wi-Fi are its first five focus targets.
                for step in range(5):
                    client.press_button("boot")
                    event("emulated_wifi_focus", focus_step=step + 1)
                shots.append(debug_client.capture_bmp(client))
                client.press_button("pwr")
                time.sleep(60)
                shots.append(debug_client.capture_bmp(client))
                event("emulated_wifi_asset_status", response=client.request("asset-status"))
                tracing = "trace_available=1" in hello.split()
                if tracing:
                    client.request("trace navigation")
                for command in ("enable 1", "input down 225 310", "input up-pointer 225 310", "enable 0"):
                    client.request(command)
                time.sleep(25)
                if tracing:
                    client.request("trace 0")
                    cursor = 0
                    for _ in range(258):
                        response = client.request(f"log {cursor}")
                        event("emulated_title_trace", response=response)
                        fields = response.split()
                        if fields[0] == "end":
                            break
                        cursor = int(fields[1]) if fields[0] == "lost" else int(fields[0]) + 1
                    else:
                        raise RuntimeError("Frozen title trace exceeded bounded drain")
                shots.append(debug_client.capture_bmp(client))
            except (OSError, RuntimeError, ValueError) as error:
                # Never replay a gesture after an unknown input outcome. Partial
                # screenshots are evidence, not successful navigation coverage.
                failure = f"Emulated navigation capture failed: {error}"
            finally:
                client.close()
        if not shots and failure is None:
            failure = "No frame arrived over the emulated debug UART within 600 s"
    finally:
        sd_stop.set()
        if sd_hosts:
            event("emulated_sd_requests", requests=sd_hosts[0].requests)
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
    (out / "emulated-screenshot.bmp").write_bytes(shots[0])
    bmp_to_png(shots[0], out / "emulated-screenshot.png")
    for index, name in enumerate(("after-boot-next", "after-pwr-click", "home-return", "settings-candidate", "wifi-focused-candidate", "wifi-candidate", "home-restored"), start=1):
        if index < len(shots):
            (out / f"emulated-{name}.bmp").write_bytes(shots[index])
            bmp_to_png(shots[index], out / f"emulated-{name}.png")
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


def prepare_sdk(dependencies):
    """Shared pinned source preparation, called only while owning the cache lock."""
    dependencies.mkdir(exist_ok=True)
    archive = dependencies / "esp-idf-v5.5.2.zip"
    event("download_sdk", version="5.5.2")
    download("https://dl.espressif.com/github_assets/espressif/esp-idf/releases/download/v5.5.2/esp-idf-v5.5.2.zip", archive,
        "2c7b0f38185a74eac04f1a7c7e09786cac5e271f76ffc4e672c2e5735e626e1d")
    sdk_ready = dependencies / "sdk-extracted"
    if not sdk_ready.exists():
        with zipfile.ZipFile(archive) as bundle:
            for entry in bundle.infolist():
                destination = (dependencies / entry.filename).resolve()
                if not destination.is_relative_to(dependencies.resolve()):
                    raise ValueError("SDK archive path escapes dependency directory")
            bundle.extractall(dependencies)
        sdk_ready.touch()
    sdk_candidates = list(dependencies.glob("*/tools/idf.py"))
    if len(sdk_candidates) != 1:
        raise ValueError("Expected exactly one ESP-IDF source root")
    return sdk_candidates[0].parents[1]


def main():
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--sdk-tests-only", action="store_true")
    parser.add_argument("--rescue-only", action="store_true", help="Build the independent S3 USB rescue image")
    parser.add_argument("--recovery-fixture", action="store_true", help="Deliberately faulty OTA acceptance image; requires rescue-only")
    parser.add_argument("--target", choices=("esp32s3", "esp32c6"), default="esp32s3", help="chip target; esp32c6 builds the image only (QEMU and SDK tests are S3-only)")
    parser.add_argument("--debug-usb", action="store_true")
    parser.add_argument("--size-optimized", action="store_true")
    parser.add_argument("--emulate-display", action="store_true")
    parser.add_argument("--emulate-internal-content", action="store_true", help="Virtual board with SD unavailable; qualify the linked demo")
    parser.add_argument("--confirmed-board-profile", choices=("waveshare-original-touch-185","waveshare-c6-touch-amoled-216"))
    args = parser.parse_args()
    if args.recovery_fixture and not args.rescue_only:
        parser.error("Fault fixture requires rescue-only")
    if args.rescue_only and (args.target != "esp32s3" or args.sdk_tests_only or args.emulate_display):
        parser.error("Rescue is an independent physical-S3 image")
    identity = os.environ.get("NI_BUILD_REMOTE_JOB")
    if not identity or Path("/etc/hostname").read_text().strip() != "ubuntu-vm":
        raise SystemExit("Target compilation requires a ni-build remote job on ni-vm")
    source = Path.cwd()
    # Compiler outputs belong to this dispatcher job. Versioned dependencies
    # are task-owned scratch, locked across attempts and removed at handoff.
    job = source.parent
    cache = Path("/data/smoothie-control-esp32-validation-deps-20261013")
    cache.mkdir(exist_ok=True)
    (cache / ".scratch-reaper").touch()
    dependency_lock = (cache / "dependencies.lock").open("a")
    fcntl.flock(dependency_lock, fcntl.LOCK_EX)
    dependencies = cache / "dependencies"
    sdk = prepare_sdk(dependencies)
    python_archive = dependencies / "cpython-3.12.15.tar.gz"
    download("https://github.com/astral-sh/python-build-standalone/releases/download/20261009/cpython-3.12.15%2B20261009-x86_64-unknown-linux-gnu-install_only.tar.gz", python_archive,
        "5864001bf969db329fadc2b654c4878c6027d170c6bd77e28f88666260bcaf63")
    python_ready = dependencies / "python-extracted"
    if not python_ready.exists():
        with tarfile.open(python_archive) as bundle:
            bundle.extractall(dependencies, filter="data")
        python_ready.touch()
    bootstrap_python = dependencies / "python/bin/python3"
    tools = cache / "idf-tools"
    temporary = job / "temporary"
    temporary.mkdir()
    env = dict(os.environ, TMPDIR=str(temporary), IDF_PATH=str(sdk), IDF_TOOLS_PATH=str(tools), IDF_PYTHON_CHECK_CONSTRAINTS="yes", IDF_COMPONENT_CACHE_PATH=str(cache / "managed-components-cache"), PIP_NO_CACHE_DIR="1", CMAKE_BUILD_PARALLEL_LEVEL="16")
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
    download("https://github.com/bytecodealliance/wasm-micro-runtime/archive/refs/tags/WAMR-2.4.4.tar.gz", wamr_archive, "03ad51037f06235577b765ee042a462326d8919300107af4546719c35525b298")
    with tarfile.open(wamr_archive) as bundle:
        bundle.extractall(dependencies, filter="data")
    wamr = dependencies / "wasm-micro-runtime-WAMR-2.4.4"
    env["WAMR_ROOT"] = str(wamr)
    work = job / "build-source"
    shutil.copytree(source, work, symlinks=True)
    for component, target in {"sc_contracts": "../../contracts/native", "sc_core": "../../native/core", "sc_plugins": "../../native/plugins", "sc_machine": "../../native/machine"}.items():
        alias = work / "firmware/components" / component
        if not alias.exists():
            alias.symlink_to(target, target_is_directory=True)
    out = source / "target-output"
    out.mkdir()
    if not args.sdk_tests_only:
        event("configure_and_build", target=args.target, sdk="5.5.2")
        build = job / "idf-build"
        # The overlay image must exist before CMake configures the build (it is flashed into the "content" partition).
        emulated_sd_root = stage_sd_content(python, work, build, out, env) if args.emulate_display else None
        if args.rescue_only:
            run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(work / "firmware/recovery"), "-B", str(build), "-D", "SC_RECOVERY_FIXTURE=" + ("ON" if args.recovery_fixture else "OFF"), "build"], env)
        else:
            if args.emulate_internal_content and not args.emulate_display:
                raise ValueError("Internal-content qualification requires the virtual display")
            run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(work / "firmware"), "-B", str(build), "-D", "SC_TARGET=" + args.target, "-D", "WAMR_ROOT=" + str(wamr), "-D", "SDKCONFIG_DEFAULTS=" + str(board_defaults(work, args.confirmed_board_profile, args.debug_usb, args.size_optimized, args.emulate_display)), "-D", "SC_EMULATED_NO_SD=" + ("ON" if args.emulate_internal_content else "OFF"), "build"], env)
        image_name = "smoothie_control_rescue" if args.rescue_only else "smoothie_control_panel"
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
        event("target_build_complete", target=args.target, flashed=False)
        if args.rescue_only:
            return
        if args.target != "esp32s3":
            return
    # Ubuntu's shared libslirp dependency is absent on the build host. Keep its
    # checksum-pinned package private to this task; never install system packages.
    qemu_deb = dependencies / "libslirp0_4.9.1-1ubuntu1.1_amd64.deb"
    download("https://archive.ubuntu.com/ubuntu/pool/main/libs/libslirp/libslirp0_4.9.1-1ubuntu1.1_amd64.deb", qemu_deb,
        "bfc8e5afed3287ecd28675fd683913e6b3c9d73bd16a63bc8f45cc3b7e6f83fb")
    qemu_libraries = cache / "qemu-libraries"
    qemu_libraries.mkdir(exist_ok=True)
    run(["dpkg-deb", "--extract", str(qemu_deb), str(qemu_libraries)], env)
    env["LD_LIBRARY_PATH"] = str(qemu_libraries / "usr/lib/x86_64-linux-gnu") + os.pathsep + env.get("LD_LIBRARY_PATH", "")
    run(idf_tools + ["install", "qemu-xtensa"], env)
    exports = subprocess.check_output(idf_tools + ["export", "--format=key-value"], env=env, text=True)
    for line in exports.splitlines():
        name, separator, value = line.partition("=")
        if separator and name == "PATH":
            env[name] = value.replace("$PATH", env["PATH"]).replace("${PATH}", env["PATH"])
    if args.emulate_display:
        emulate_display(python, sdk, build, env, out, work, emulated_sd_root)
        # Qualify the renderer and platform cases against this same snapshot.
    event("build_sdk_tests", target="esp32s3")
    test_build = job / "idf-test-build"
    test_project = work / "firmware/tests/idf"
    run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(test_project), "-B", str(test_build), "build"], env)
    # Retain exact emulator symbols even if a real decoder case panics.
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
    main()
