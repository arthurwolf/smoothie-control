"""Validate opt-in emulator frame metadata before synthesizing pointer input."""
from datetime import datetime
from zoneinfo import ZoneInfo
import math
import re


DESKTOP_STEPS = (
    "panel-active", "startup-preserved", "panel-restored", "desktop-active",
    "desktop-restored", "panel-returned", "profile-lock-refused",
)


def valid_desktop_return(report, factory, fixture):
    return (isinstance(report, dict) and report.get("type") == "result" and
            report.get("test") == "desktop-return" and report.get("steps") == list(DESKTOP_STEPS) and
            all(isinstance(value, str) and re.fullmatch("[0-9a-f]{64}", value)
                for value in (factory, fixture)) and factory != fixture and
            report.get("disk_sha256") == factory and report.get("fixture_sha256") == fixture)


def valid_boot_id(boot):
    """The guest exports the hex-encoded Linux boot identifier."""
    return (isinstance(boot, str) and re.fullmatch("[0-9a-f]{72}", boot) is not None and
            re.fullmatch(rb"[0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}", bytes.fromhex(boot)) is not None)


def valid_zone_replay(samples):
    """Check the rendered offset at the given date, including summer time."""
    if not isinstance(samples, list) or len(samples) != 3:
        return False
    for sample, zone in zip(samples, ("Etc/UTC", "Europe/Paris", "Europe/Paris")):
        if not isinstance(sample, dict) or not valid_boot_id(sample.get("boot")):
            return False
        if sample.get("clock") not in ("Clock synchronized at last check", "Clock unsynchronized at last check"):
            return False
        prefix = zone + " · Last check: "
        label = sample.get("label")
        if not isinstance(label, str) or not label.startswith(prefix):
            return False
        stamp = label[len(prefix):]
        fmt = "%Y-%m-%d %H:%M:%S %z"
        try:
            local = datetime.strptime(stamp, fmt)
            if local.astimezone(ZoneInfo(zone)).strftime(fmt) != stamp:
                return False
        except (ValueError, OverflowError):
            return False
    return samples[0]["boot"] == samples[1]["boot"] != samples[2]["boot"]


def selected_boot(frame, family):
    """Identify the guest boot only for the requested installed interface."""
    if family not in ("cnc", "printer", "laser", "demo") or not isinstance(frame, dict):
        return None
    screen = "home" if family == "demo" else "system_connection_recovery"
    if (frame.get("screen") != screen.encode().hex() or frame.get("truncated") is not False
            or frame.get("interface") != ("sd:" + family).encode().hex()):
        return None
    boot = frame.get("boot")
    return boot if valid_boot_id(boot) else None


def visible_control(frame, screen, control, width, height, kind='button', *, enabled=True):
    if kind not in ('button', 'editable', 'toggle', 'list'):
        return None
    if not isinstance(frame, dict) or frame.get('truncated') is not False:
        return None
    if frame.get('screen') != screen.encode().hex() or not isinstance(frame.get('nodes'), list):
        return None
    matches = [node for node in frame['nodes'] if isinstance(node, dict) and node.get('id') == control.encode().hex()]
    if len(matches) != 1:
        return None
    node = matches[0]
    x, y = node.get('x'), node.get('y')
    if (node.get(kind) is not True or type(enabled) is not bool or node.get('enabled') is not enabled or
            isinstance(x, bool) or isinstance(y, bool) or not isinstance(x, (int, float)) or
            not isinstance(y, (int, float)) or not math.isfinite(x) or not math.isfinite(y) or
            not (0 <= x < width and 0 <= y < height)):
        return None
    return x, y


def frame_text(frame, screen, control):
    if (not isinstance(frame, dict) or frame.get("truncated") is not False
            or frame.get("screen") != screen.encode().hex() or not isinstance(frame.get("nodes"), list)):
        return None
    nodes = [node for node in frame["nodes"]
             if isinstance(node, dict) and node.get("id") == control.encode().hex()]
    if len(nodes) != 1 or not isinstance(nodes[0].get("text"), str):
        return None
    try:
        return bytes.fromhex(nodes[0]["text"]).decode()
    except ValueError:
        return None


def valid_keyboard_replay(frames):
    if not isinstance(frames, list) or len(frames) != 3:
        return False
    page = "shared-input-capabilities"
    for index, (frame, layout) in enumerate(zip(frames, ("French", "French", "US"))):
        if (frame_text(frame, page, "pi_keyboard_layout_status") != "Keyboard layout · " + layout or
                not valid_boot_id(frame.get("boot"))):
            return False
        if index != 1 and frame_text(frame, page, "pi_keyboard_layout_message") != "Keyboard layout saved":
            return False
    return frames[0]["boot"] != frames[1]["boot"] == frames[2]["boot"]


def valid_startup_replay(frames, variant, boot, *, compact=False):
    if variant not in ("lite", "desktop") or not valid_boot_id(boot):
        return False
    expected = ["Smoothie Control", "blocked", "Smoothie Control"]
    if variant == "desktop":
        expected.extend(("Desktop", "Smoothie Control", "blocked"))
    if not isinstance(frames, list) or len(frames) != len(expected):
        return False
    for frame, state in zip(frames, expected):
        if (not isinstance(frame, dict) or frame.get("boot") != boot or
                not isinstance(frame.get("nodes"), list) or
                not all(isinstance(n, dict) and isinstance(n.get("id"), str) for n in frame["nodes"])):
            return False
        ids = {n["id"] for n in frame["nodes"]}
        if ids.intersection({b"pi_startup_poweroff".hex(), b"pi_startup_exit".hex()}):
            return False
        if state == "blocked":
            if frame_text(frame, "pi-startup", "pi_startup_status") != (
                    "Leaving requires a live panel with no controller profile or pending task."):
                return False
        elif compact:
            if frame_text(frame, "pi-startup", "pi_startup_status") != "Next startup: " + state:
                return False
        elif (frame_text(frame, "pi-startup", "pi_startup_mode.label") != "Next startup" or
              frame_text(frame, "pi-startup", "pi_startup_mode.value") != state):
            return False
        if variant == "lite" and (ids.intersection({b"pi_startup_review".hex(), b"pi_startup_desktop".hex()}) or
                                  (state != "blocked" and b"pi_startup_lite".hex() not in ids)):
            return False
    return True


PLUGIN_STEPS = {
    "home": ("home", "start"),
    "scene": ("hello", "plugin-back"),
    "returned": ("home", "plugin_interfaces"),
    "interfaces": ("shared-interfaces", "shared_interface_1"),
}


def plugin_control(frame, phase, width, height, boot):
    """Only touch the reference interface on the boot that displayed Start."""
    if (phase not in PLUGIN_STEPS or not valid_boot_id(boot)
            or not isinstance(frame, dict) or frame.get("boot") != boot
            or frame.get("interface") != b"sd:plugin-hello".hex()):
        return None
    screen, control = PLUGIN_STEPS[phase]
    if phase == "scene":
        message = frame_text(frame, screen, "plugin-message")
        if not message or "Plugin inputs: 0 sound:e4 machine:e4" not in message:
            return None
    if phase == "returned" and not visible_control(frame, screen, "start", width, height):
        return None
    if phase == "interfaces":
        rows = ("shared_interface_0", "shared_interface_1")
        titles = [frame_text(frame, screen, row) for row in rows]
        if (not all(titles) or titles[0] == titles[1] or "Interface" in titles or
                not visible_control(frame, screen, rows[0], width, height)):
            return None
    return visible_control(frame, screen, control, width, height)


def orientation_control(frame, control, width, height, boot, degrees):
    """Only tap the expected display map in the original guest boot."""
    page = "pi-orientation"
    if (degrees not in (0, 180) or not valid_boot_id(boot) or
            frame_text(frame, page, "pi_orientation_title") != f"Display and touch · {degrees}°" or
            frame.get("boot") != boot):
        return None
    point = visible_control(frame, page, control, width, height)
    if point is None or not degrees:
        return point
    x, y = point
    return width - 1 - int(x), height - 1 - int(y)


PACK_STEPS = {
    "open": ("catalogue-replay", "storage"),
    "review": ("shared-storage", "pi_pack_review"),
    "cancel": ("shared-storage", "pi_pack_cancel"),
    "repeat": ("shared-storage", "pi_pack_review"),
    "install": ("shared-storage", "pi_pack_install"),
    "published": ("shared-storage", "shared_storage_recheck"),
    "refreshed": ("shared-storage", "shared_back"),
    "select": ("catalogue-replay", "select"),
    "selected": ("installed", "previous"),
    "restarted": ("installed", "previous"),
    "restored": ("catalogue-replay", "storage"),
}


def pack_control(frame, phase, boot, digest):
    """Validate the displayed pack and its owning guest before advancing."""
    if (phase not in PACK_STEPS or not isinstance(frame, dict) or not valid_boot_id(boot)
            or frame.get("boot") != boot or not isinstance(digest, str)
            or not re.fullmatch("[0-9a-f]{64}", digest)):
        return None
    page, control = PACK_STEPS[phase]
    owner = "sd:target" if page == "installed" else "sd:replay"
    if frame.get("interface") != owner.encode().hex():
        return None
    status = frame_text(frame, page, "pi_pack_status")
    if phase in ("cancel", "install"):
        expected = f"target 0.1.0 · 3 files · 346 bytes · SHA-256 {digest[:12]}"
        if status != expected:
            return None
    elif phase == "repeat" and status is not None:
        return None
    elif phase == "published" and status != "Installed target. Recheck all screens to refresh the list.":
        return None
    elif phase == "refreshed":
        message = frame_text(frame, page, "pi_screen_check_status")
        if not re.fullmatch(r"[1-9]\d* interfaces\. [1-9]\d* packaged files matched at last check", message or ""):
            return None
    return visible_control(frame, page, control, 800, 480)


def disabled_cancellation(frame, width, height, *, unverified=False):
    """The packaged 800 by 480 printer review must deny cancellation without permission."""
    page = "machine-v1-common-cancel-confirm"
    if (width, height) != (800, 480):
        return None
    if unverified:
        if frame_text(frame, page, "n7") != "Cancel unavailable · file identity unverified":
            return None
        if any(isinstance(node, dict) and node.get("id") == b"locked-job-cancel".hex()
               for node in frame["nodes"]):
            return None
    elif frame_text(frame, page, "locked-job-cancel") != "Job control not permitted":
        return None
    if frame.get("interface") != b"sd:printer".hex():
        return None
    return visible_control(frame, page, "n10", width, height, enabled=False)


def reviewed_publication(publication, review, width, height):
    """Match the disposable printer's verified publication to its inactive Start review."""
    if not isinstance(publication, dict) or not isinstance(review, dict):
        return None
    if not publication.get('boot') or publication['boot'] != review.get('boot'):
        return None
    if any(frame.get('interface') != b'sd:printer'.hex() for frame in (publication, review)):
        return None
    message = frame_text(publication, 'local-programs', 'local_programs_transfer_status')
    match = re.fullmatch(r'Verified on controller at (/sd/www/sc-stage-[a-f0-9]{32}\.gcode)', message or '')
    if not match or frame_text(review, 'printer-job-review', 'n7') != match.group(1):
        return None
    if visible_control(review, 'printer-job-review', 'review-start', width, height, enabled=False) is None:
        return None
    return match.group(1)


def panel_matches_image(frame):
    status = frame_text(frame, "pi-diagnostics", "pi_diagnostics_status")
    services = frame_text(frame, "pi-diagnostics", "pi_diagnostics_services")
    return bool(status and services and "Panel: active" in services.splitlines()
                and re.fullmatch(r"Panel matches image\nChecked [0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2} [+-][0-9]{4}", status))


def storage_capacity(frame):
    """Return one valid nonempty capacity reading on the packaged test card."""
    text = frame_text(frame, "pi-data-storage", "pi_storage_space")
    if not text:
        return None
    quantity = r"([0-9]{1,3}(?:[.][0-9])?) (B|kB|MB|GB|TB|PB|EB)"
    match = re.fullmatch("At last check: " + quantity + " available of " + quantity, text)
    if not match:
        return None
    units = ("B", "kB", "MB", "GB", "TB", "PB", "EB")
    def tenths(number, unit):
        whole, _, fraction = number.partition(".")
        return (int(whole) * 10 + int(fraction or 0)) * 1000 ** units.index(unit)
    available, unit, total, total_unit = match.groups()
    if not 0 < tenths(available, unit) <= tenths(total, total_unit):
        return None
    return text
