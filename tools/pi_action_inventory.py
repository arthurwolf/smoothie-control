"""Trace literal Pi actions by package, preserving unresolved runtime conditions."""
from collections import Counter
from functools import lru_cache
import hashlib
import json
import re

import yaml

from screen_packages import (ROOT, LOADER, SHARED_LIBRARY, ScreenPackage, content_files,
                             interface_sources, read_content_members, route_destination,
                             authored_children, literal_target, shortest_paths)


RECOVERY = "shared/device-v1/responsive/pi-recovery-setup.yaml"
FAMILIES = ("cnc", "printer", "laser")


def native_routes():
    """Use the core's registered utility routes, including non-menu entries."""
    text = (ROOT / "native/core/src/utility_routes.hpp").read_text()
    declared = dict(re.findall(r'constexpr Route (\w+)\{"([^"]+)"', text))
    table = re.search(r"routes\[\] = \{([^}]+)\}", text)
    if not table or not declared:
        raise ValueError("No native utility route table")
    registered = re.findall(r"&(\w+)", table[1])
    if set(registered) != set(declared):
        raise ValueError("Native utility route table and declarations differ")
    return {name: declared[name] for name in registered}


def setup_routes():
    source = (ROOT / "native/host-linux/src/frame_dump.cpp").read_text()
    declaration = source.split("const bool setup_content = !suspended_runtime ||", 1)
    if len(declaration) != 2:
        raise ValueError("Missing Device setup policy")
    entries = declaration[1].split(";", 1)[0].split("||")
    allowed = set()
    for entry in entries:
        match = re.fullmatch(r'rel == "([^"]+)"', entry.strip())
        if not match or match[1] in allowed:
            raise ValueError("Unexpected Device setup rule: " + entry)
        allowed.add(match[1])
    if RECOVERY not in allowed:
        raise ValueError("Missing Device setup entry")
    return allowed


@lru_cache(maxsize=1)
def gesture_routes():
    routes = native_routes()
    text = (ROOT / "native/core/src/utility_routes.hpp").read_text()
    pairs = re.findall(r"case K::(\w+):\s*return (\w+)\.path;", text)
    if not pairs:
        raise ValueError("Missing gesture destinations")
    destinations = {}
    for kind, name in pairs:
        if name not in routes:
            raise ValueError(f"Gesture {kind} refers to unregistered utility {name}")
        if kind in destinations:
            raise ValueError(f"Duplicate gesture route for {kind}")
        destinations[kind] = routes[name]
    return destinations


def outgoing(document):
    alias = route_destination(document)
    if alias is not None:
        return [literal_target(alias, "route alias")]
    targets = set()
    for row in actions(document):
        if row["category"] == "navigation":
            targets.add(literal_target(row["action"].get("target"), row["location"]))
        elif row.get("destination") is not None:
            targets.add(literal_target(row["destination"], row["location"]))
    return sorted(targets)


def page_targets(screens, page, edges=None):
    if edges is None:
        try:
            targets = outgoing(screens[page])
        except ValueError as exc:
            raise ValueError(f"{page}: {exc}") from exc
    else:
        if page not in edges:
            raise ValueError(f"{page}: missing route list")
        targets = edges[page]
        if not isinstance(targets, (list, tuple)):
            raise ValueError(f"{page}: expected a route list")
    for target in targets:
        literal_target(target, page)
        if target not in screens:
            raise ValueError(f"{page} links to missing screen {target}")
    return targets


def package_edges(screens):
    """Include isolated pages so broken gestures cannot hide outside the home graph."""
    return {page: page_targets(screens, page) for page in screens}


def variant_selectors(screen, source):
    variants = screen.get("variants", [])
    if not isinstance(variants, list):
        raise ValueError(f"{source}: expected a variants list")
    selectors = []
    for index, variant in enumerate(variants):
        if not isinstance(variant, dict) or not isinstance(variant.get("root"), dict):
            raise ValueError(f"{source}: expected a root mapping in variants[{index}]")
        selectors.append({key: value for key, value in variant.items() if key != "root"})
    return selectors


def paths(screens, start, *, allowed=None, denied=None, edges=None):
    return shortest_paths(screens, start, lambda page: page_targets(screens, page, edges),
                          allowed=allowed, denied=denied)


def control_source(node):
    """Keep authored labels and expressions distinct. Neither identifies a control."""
    names = ("text", "title", "label", "description", "placeholder")
    return dict(kind=node.get("kind"), labels={key: node[key] for key in names if key in node},
                bindings={key: val for key, val in (node.get("bindings") or {}).items() if key in names},
                accessibility=node.get("a11y", {}), repeat=node.get("repeat"))


def fixed_false(value):
    return value is False or (isinstance(value, str) and value.strip() == "false")


def control_category(node):
    """Inventory static evidence separately from dynamic permission and visibility checks."""
    bindings = node.get("bindings") or {}
    if any(fixed_false(value) for value in (node.get("enabled"), node.get("enabled_when"), bindings.get("enabled"))):
        return "explicitly_disabled"
    if node.get("events") or any(key in node for key in ("action", "actions", "on_enter")):
        return None
    if node.get("kind") in ("text", "empty_state", "alert", "callout") and not bindings:
        return "guidance_candidate"
    if node.get("kind") in ("button", "switch", "toggle", "slider", "number_input", "text_input"):
        return "no_direct_handler"
    return None


def request_origin(guards, timer):
    """Recognize only the authored conjunctions. Leave other conditions unresolved."""
    hidden = "!(capabilities.target_pi ?? false)"
    identity = (hidden + ' && (machine.connection_state ?? "disconnected") == "connected"'
                ' && at(machine.capabilities, "query.firmware_identity") == true')
    extruder = ('(at(machine.capabilities, "jog.extruder") ?? false) && '
                '!(at(machine.capabilities, "jog.extruder.verified") ?? false) && (' + identity + ')')
    for guard in guards:
        if guard.get("visible_when") in (hidden, identity, extruder):
            return "hidden_on_pi"
    if timer is not None:
        return "periodic" if timer.get("repeat") is True else "delayed"
    return "unresolved"


def validate_control_metadata(value, location):
    for field in ("bindings", "events", "a11y"):
        if field in value and not isinstance(value[field], dict):
            raise ValueError(f"{location}: expected a mapping for {field}")
    if any(not isinstance(event, str) for event in value.get("events", {})):
        raise ValueError(f"{location}: expected string keys in events")


def actions(value, location=(), owner=None, guards=(), parents=(), control=None, timer=None):
    """Walk each occurrence, including reused nodes, without following a recursive anchor."""
    if not isinstance(value, (list, dict)):
        return
    if id(value) in parents:
        raise ValueError(f"Recursive YAML at {location}")
    if isinstance(value, dict):
        validate_control_metadata(value, location)
        if "events" in value or "id" in value:
            owner = value.get("id")
            control = control_source(value)
        for key in ("visible_when", "enabled_when", "enabled", "visible", "when", "if"):
            if key in value:
                guards += ({key: value[key]},)
        bindings = value.get("bindings")
        if isinstance(bindings, dict):
            for key in ("visible", "enabled"):
                if key in bindings:
                    guards += ({"bindings." + key: bindings[key]},)
        kind = value.get("kind")
        if location and (location[-1] == "root" or (len(location) >= 2 and location[-2] == "children")):
            category = control_category(value)
            if category:
                yield dict(location=location, node=value.get("id"), guards=guards, control=control_source(value),
                           category=category, event_names=sorted((value.get("events") or {}).keys()))
        if kind == "start_timer":
            timer = {key: value.get(key) for key in ("key", "delay_ms", "repeat")}
        if kind == "machine_request":
            yield dict(location=location, node=owner, guards=guards, control=control, action=value, category=kind,
                       request_origin=request_origin(guards, timer), timer=timer)
        elif kind in ("set_setting", "run_plugin", "invoke_plugin"):
            yield dict(location=location, node=owner, guards=guards, control=control, action=value, category=kind)
        elif kind == "navigate":
            yield dict(location=location, node=owner, guards=guards, control=control, action=value, category="navigation")
        elif kind == "gesture" and isinstance(value.get("action"), dict):
            gesture = value["action"]
            gesture_kind = gesture.get("kind")
            if not isinstance(gesture_kind, str) or not gesture_kind.strip():
                raise ValueError(f"{location}: missing or invalid gesture kind")
            if gesture_kind == "open_screen":
                target = literal_target(gesture.get("path"), location + ("action", "path"))
            else:
                target = gesture_routes().get(gesture_kind)
            yield dict(location=location, node=owner, guards=guards, control=control, action=value,
                       category="gesture", destination=target)
        elif kind == "button" and not value.get("events"):
            yield dict(location=location, node=owner, guards=guards, category="button_without_events")
        if "disabled_reason" in value.get("a11y", {}):
            yield dict(location=location, node=owner, guards=guards, category="disabled_reason",
                       reason=value["a11y"]["disabled_reason"])
    for key, child in authored_children(value):
        yield from actions(child, location + (key,), owner, guards, parents + (id(value),), control, timer)


def operation_profiles(contract):
    """Apply generation-specific portable additions and overrides independently."""
    profiles = {}
    for version, definition in contract["profiles"].items():
        catalog = {item["kind"]: dict(item) for item in contract["operations"]}
        for item in definition["add"]:
            catalog[item["kind"]] = dict(item)
        for key, fields in definition["overrides"].items():
            catalog[key].update(fields)
        profiles[version] = catalog
    return profiles


def profile_gate(version, capability):
    """Reflect machine_profile.cpp and machine_worker.cpp. This never grants a request."""
    if capability in ("query.firmware_identity", "query.status", "query.temperature",
                      "query.job_progress", "query.job_time"):
        return "default observation"
    if capability in ("query.homing", "query.endstops"):
        return "mapped axes and observe_endstops"
    if version == "v2" and capability == "query.machine_config":
        return "V2 serial or HTTP with pinned installation identity, verified firmware, current Idle and idle playback, manual discovery"
    if version == "v1":
        if capability == "job.list":
            return "default observation"
        if capability in ("job.pause", "job.cancel", "stop"):
            return "expected USB serial and explicit opt-in"
        if capability == "job.select":
            return "verified USB controller media only"
    if version == "v2" and capability in ("query.installation_identity", "job.select"):
        return "network with pinned installation identity"
    return "not enabled by Pi profile"


def delivery_fields(intent):
    """Candidate text bindings from native/core/src/runtime.cpp, never an observation."""
    kind = intent["kind"]
    if kind == "query" and intent.get("query_kind") == "machine_config":
        return ("live.configuration_request_result",)
    if kind == "query" and intent.get("query_kind") == "homing":
        kind = "refresh_status"
    if kind == "set_override":
        target = intent.get("target")
        choices = ("feed", "flow", "speed")
        return tuple(f"session.override_{item}_delivery" for item in choices
                     if not isinstance(target, str) or item == target)
    if kind == "set_output":
        if intent.get("output_id") == {"expr": "$item.id"}:
            return ("screen.output_requests",)
        value = intent.get("value")
        if type(value) in (float, int):
            return ("screen.output_zero_delivery" if value == 0 else "screen.output_setpoint_delivery",)
        return ("screen.output_zero_delivery", "screen.output_setpoint_delivery")
    return {
        "job_pause": ("screen.playback_delivery", "live.pause_request_result"),
        "job_resume": ("screen.playback_delivery",),
        "job_delete": ("screen.file_delivery",),
        "job_move": ("screen.file_delivery",),
        "stop": ("screen.stop_delivery", "live.stop_request_result"),
        "job_cancel": ("screen.job_cancel_delivery", "live.cancel_request_result"),
        "jog": ("screen.jog_delivery",),
        "probe_cycle": ("screen.probe_cycle_delivery",),
        "console_command": ("screen.console_delivery",),
        "refresh_status": ("screen.status_refresh_delivery",),
        "move_absolute_xy": ("screen.absolute_delivery",),
        "set_babystep": ("session.live_z_delivery",),
        "set_z_offset": ("session.home_z_delivery",),
        "home": ("session.homing_delivery",),
        "set_work_offset": ("session.work_coordinate_delivery",),
        "set_tool": ("session.tool_selection_delivery",),
    }.get(kind, (f"screen.{kind}_delivery",) if kind in
          ("job_list", "job_select", "job_start") else ())


def observation_fields(intent):
    """Related display data only. It may predate the request or refer to another axis."""
    position = ("machine.axes", "machine.status_machine_axes", "machine.machine_axes", "machine.work_axes")
    if intent["kind"] == "query":
        return {"status": position + ("machine.machine_state",),
                "machine_config": ("machine.interface_profile",),
                "firmware_identity": ("live.controller_identity",)}.get(intent.get("query_kind"), ())
    return {
        "jog": position,
        "set_work_offset": ("machine.work_offset", "machine.work_axes"),
        "set_output": ("machine.devices", "machine.outputs", "machine.temperatures", "machine.targets"),
        "probe_cycle": ("machine.probing",),
        "stop": ("machine.machine_state", "machine.alarms"),
    }.get(intent["kind"], ())


def layout_key(location):
    return location[:2] if location[:1] == ("variants",) else ()


def screen_actions(screen):
    """Match separate form submission controls only within the same authored layout."""
    rows = list(actions(screen))
    consumers = {}
    for row in rows:
        if row["category"] != "set_setting":
            continue
        write = row["action"]
        expression = write.get("value_expr")
        if not isinstance(expression, str):
            continue
        for field in sorted(set(re.findall(r"\bscreen\.draft_([a-zA-Z0-9_]+)\b", expression))):
            consumers.setdefault((layout_key(row["location"]), field), []).append(
                dict(node=row["node"], setting=write["key"], location=row["location"], guards=row["guards"]))
    for row in rows:
        if row["category"] == "no_direct_handler":
            writers = consumers.get((layout_key(row["location"]), row["node"]))
            if writers:
                row["category"] = "draft_with_separate_write"
                row["consumers"] = writers
        yield row


def guidance_layouts(screen):
    """Separate static reading and navigation candidates from interactive or live layouts."""
    def inspect(value, kinds, parents=()):
        if not isinstance(value, (list, dict)):
            return
        if id(value) in parents:
            raise ValueError("Recursive YAML in layout inventory")
        if isinstance(value, dict):
            if value.get("kind"):
                kinds.add(value["kind"])
            if value.get("repeat") or any(key not in ("visible", "enabled") for key in value.get("bindings") or {}):
                kinds.add("dynamic_content")
            if value.get("kind") == "button" and not value.get("events"):
                kinds.add("unresolved_button")
        for _, child in authored_children(value):
            inspect(child, kinds, parents + (id(value),))

    passive = {"container", "text", "icon", "image", "spacer", "divider", "empty_state", "alert",
               "callout", "button", "back", "navigate"}
    common = {key: value for key, value in screen.items() if key not in ("root", "variants")}
    for index, layout in enumerate([screen, *screen.get("variants", [])]):
        if not layout.get("root"):
            continue
        kinds = set()
        inspect(common, kinds)
        inspect(layout["root"], kinds)
        if kinds - passive or not kinds.intersection({"text", "empty_state", "alert", "callout"}):
            continue
        targets = {literal_target(row["action"].get("target"), row["location"])
                   for source in (common, {"root": layout["root"]})
                   for row in actions(source) if row["category"] == "navigation"}
        destinations = targets - {"stop.yaml", "shared/machine-v1/common/stop.yaml"}
        yield dict(layout=index, selector={key: value for key, value in layout.items() if key != "root"} if index else {},
                   targets=sorted(targets), destinations=sorted(destinations), kinds=sorted(kinds),
                   category="navigation_with_text" if destinations else "static_reading")


STORAGE_FEEDBACK = {
    "storage.recheck": ("live.screen_check_status",),
    "pi_pack.review": ("live.pi_pack.message", "live.pi_pack.id", "live.pi_pack.version", "live.pi_pack.digest"),
    "pi_pack.install": ("live.pi_pack.message",),
    # Cancel clears the review without issuing a success message.
    "pi_pack.cancel": (),
}


def feedback_bindings(screen):
    fields = {}
    def visit(value, location=(), parents=()):
        if not isinstance(value, (list, dict)):
            return
        if id(value) in parents:
            raise ValueError(f"Recursive YAML at {location}")
        if isinstance(value, dict):
            bindings = value.get("bindings")
            if isinstance(bindings, dict):
                for field in ("text", "title", "label", "description", "subtitle"):
                    expression = bindings.get(field)
                    if not isinstance(expression, str):
                        continue
                    names = re.findall(r"\b(?:screen|session|live)\.\w+(?:_delivery|_request_result)\b", expression)
                    names.extend(re.findall(r"\b(?:machine\.\w+|live\.controller_identity|screen\.output_requests)\b", expression))
                    names.extend(re.findall(r"\blive\.(?:screen_check_status|pi_pack\.\w+)\b", expression))
                    for name in sorted(set(names)):
                        fields.setdefault((layout_key(location), name), []).append(
                            dict(node=value.get("id"), location=location + ("bindings", field)))
        for key, child in authored_children(value):
            visit(child, location + (key,), parents + (id(value),))
    visit(screen)
    return fields


def integration_gap(profile, disposition):
    """Classify a static screen request without inferring live authorization."""
    if profile["gate"] == "probe channel requires V2":
        return "unsupported on that controller"
    if "capability" not in profile:
        return "missing portable operation"
    if disposition == "no generic Pi grant" or profile["gate"] == "not enabled by Pi profile":
        return "missing host adapter"
    return "awaiting verification"


def operation_requirements(kind, key, catalog):
    profiles = {}
    for version, operations in catalog.items():
        # PortableMachineService::request_probe owns the whole cycle. It is
        # intentionally absent from the single-operation wire catalog.
        if kind == "probe_cycle":
            profiles[version] = dict(
                capability="probe_cycle", source="native/machine/src/probe_channel.cpp",
                gate="qualified probe port and matching firmware" if version == "v2" else "probe channel requires V2",
                acknowledgement="cycle result and proposal state")
            continue
        spec = operations.get(key)
        if spec is None:
            profiles[version] = {"gate": "no portable wire operation"}
            continue
        profiles[version] = dict(capability=spec["capability"], acknowledgement=spec["meaning"],
                                 gate=profile_gate(version, spec["capability"]))
    return profiles


def host_operations(contract):
    """Report Linux-generated paths once, outside authored screen occurrence counts."""
    worker = "native/host-linux/src/machine_worker.cpp"
    session = "native/host-linux/src/machine_session.cpp"
    service = "native/machine/src/machine_service.cpp"
    panel = "native/host-linux/src/frame_dump.cpp"
    catalog = operation_profiles(contract)
    grants = {item["kind"]: item["grant"] for item in contract["intents"]}
    sources = {path: (ROOT / path).read_text() for path in (worker, session, service, panel)}

    def trace(path, token):
        lines = [i for i, line in enumerate(sources[path].splitlines(), 1) if token in line]
        if not lines:
            raise ValueError(f"Unresolved host operation {token} in {path}")
        return dict(path=path, lines=lines, sha256=hashlib.sha256(sources[path].encode()).hexdigest())

    for kind in ("connect", "disconnect"):
        yield dict(type="host_operation", origin="platform", operation=kind, grant=grants[kind],
                   source=trace(worker, f".kind = MachineIntent::Kind::{kind};"),
                   gate="platform only", feedback="connection state and controller identity")

    poll = re.search(r'for\(const std::string query:\{([^}]+)\}\)', sources[service])
    if not poll:
        raise ValueError("No portable polling query order")
    queries = [
        ("identity", worker, key, f'.query_kind = "{key}";')
        for key in re.findall(r'\.query_kind = "([a-z_]+)";', sources[worker])
    ] + [
        ("preflight", session, key, f', "{key}",')
        for key in re.findall(r'probe_query\(\w+, "([a-z_]+)",', sources[session])
    ] + [
        ("poll", service, key, poll[0]) for key in json.loads("[" + poll[1] + "]")
    ]
    for origin, path, key, token in queries:
        profiles = operation_requirements("query", key, catalog)
        for version, profile in profiles.items():
            profile["classification"] = integration_gap(profile, "observation subject to profile")
            if origin == "preflight" and key == "firmware_identity":
                profile["requires_pinned_version"] = True
            if version == "v2" and key in ("homing", "job_progress") and origin == "poll":
                profile["suppressed_during_alarm"] = True
        yield dict(type="host_operation", origin=origin, operation=key, source=trace(path, token),
                   grant=grants["query"], profiles=profiles, feedback="worker result or telemetry snapshot")

    yield dict(type="host_operation", origin="program_library.select", operation="job_select",
               source=trace(panel, "machine->submit_selection("), wire=trace(session, "MachineIntent::Kind::job_select;"),
               grant=grants["job_select"], profiles=operation_requirements("job_select", "job_select", catalog),
               feedback="reviewed controller path, no Start")
    yield dict(type="host_operation", origin="program_library.transfer", operation="transfer",
               source=trace(panel, "machine->submit_transfer("), grant="reviewed upload only",
               stages=[trace(session, token) for token in ("stage_v2_program(", "publish_v2_program(")],
               profiles={"v1": {"gate": "no staging adapter"}, "v2": {"gate": "pinned network installation, idle, verified bytes"}},
               feedback="upload status and verified publication path")


def operation(row, family, page, grants, catalog):
    intent = row["action"]["intent"]
    kind = intent["kind"]
    key = intent.get("query_kind") if kind == "query" else "status" if kind == "refresh_status" else kind
    profiles = operation_requirements(kind, key, catalog)
    spec = next((item for item in profiles.values() if "capability" in item), {})
    disposition = "no generic Pi grant"
    if kind == "query" and key == "machine_config":
        if page == "shared/machine-v1/connection/discovery.yaml" and row["node"] in ("n6", "n7"):
            disposition = "manual configuration read candidate"
    elif kind in ("refresh_status", "query", "job_list"):
        disposition = "observation subject to profile"
    elif kind == "job_pause" and page in ("job.yaml", f"run-{family}.yaml") and row["node"] in (
            "operator_pause", "operator_pause_observed"):
        disposition = "V1 pinned USB pause candidate"
    elif kind == "job_cancel" and page == "shared/machine-v1/common/cancel-confirm.yaml" and row["node"] in ("n9", "n10"):
        disposition = "V1 pinned USB reviewed cancellation candidate"
    elif kind == "stop" and page == "shared/machine-v1/common/stop.yaml" and row["node"] == "operator_stop":
        disposition = "V1 pinned USB stop candidate"
    for profile in profiles.values():
        profile["classification"] = integration_gap(profile, disposition)
    return dict(grant=grants.get(kind), capability=spec.get("capability"),
                acknowledgement=spec.get("acknowledgement"), disposition=disposition,
                profiles=profiles, feedback="host delivery result, visible outcome unverified")


def preference_control_policy(text):
    """Only credit the physical-input gate when both exact editor sources are checked."""
    begin = 'const bool special_press = w->key.compare(0, 9, "gestures.") == 0;'
    end = "auto outcome = sd->write(*w, now);"
    prefix, found, suffix = text.partition(begin)
    if not found or begin in suffix:
        raise ValueError("Missing or ambiguous Pi preference dispatch")
    block, found, _ = suffix.partition(end)
    required = (
        'w->key.compare(0, 10, "favorites.") == 0',
        '!from_input_dispatch || suspended_runtime || !physical_screen',
        'active.screen_instance_id != physical_screen',
        'active.interface_id != sd->favorites().owner()',
        '!linux_host::core_control_origin(*w->origin)',
        '!screen_sources.matches(source->relative, *active.screen_source_sha256)',
    )
    if not found or any(token not in block for token in required):
        raise ValueError("Pi preference control policy changed")
    names = re.search(
        r'source->relative != \(special_press \? "data/screens/src/(shared/[^"]+)"\s*:\s*'
        r'"data/screens/src/(shared/[^"]+)"\)', block)
    if not names:
        raise ValueError("Missing Pi preference editor paths")
    start = prefix.count("\n") + 1
    for group, namespace in enumerate(("gestures.", "favorites."), 1):
        line = start + block[:names.start(group)].count("\n")
        yield namespace, names[group], line


def setting_references():
    """Index source matches separately from proven setting effects."""
    sources = (
        ("gesture_preview", "examples/shared-screens/gestures-v1/gesture-help.yaml",
         r'settings\.(display\.reduced_motion)\b'),
        ("setting_read", "native/host-linux/src/sd_host.cpp", r'settings_\.get\("([^"]+)"\)'),
        ("panel", "native/host-linux/src/pi_orientation.hpp", r'action [!=]= "(pi_orientation[.][a-z]+)"'),
        ("panel", "native/host-linux/src/frame_dump.cpp", r'w->key == "([^"]+)"'),
        ("control_policy", "native/host-linux/src/operator_control_policy.hpp", r'write.key == "([^"]+)"'),
        ("storage", "native/host-linux/src/sd_host.cpp", r'request.key == "([^"]+)"'),
        ("schema", "firmware/components/sc_platform/system/settings_store.cpp", r'\{"([^"]+)", T::'),
        ("schema", "contracts/native/include/smoothie_control/input_availability.hpp", r'\{"(inputs\.[^"]+)"'),
    )
    references = {}
    scoped = (
        ("favorites.", "panel", "native/host-linux/src/pi_favorites.cpp", r'\bfield\s*==\s*"([a-z_]+)"'),
        ("favorites.", "editor", "firmware/components/sc_platform/storage/favorite_editor.cpp", r'\bkey\s*==\s*"([a-z_]+)"'),
        ("gestures.", "panel", "native/host-linux/src/pi_gestures.cpp", r'\bfield\s*==\s*"([a-z_.]+)"'),
        ("gestures.", "editor", "firmware/components/sc_platform/storage/gesture_editor.cpp",
         r'\bfield\s*==\s*"(binding|defaults|long_ms|gap_ms)"'),
        ("gestures.parameter.", "editor", "firmware/components/sc_platform/storage/gesture_editor.cpp",
         r'\bfield\s*!=\s*"([a-z_]+)"'),
    )
    for prefix, layer, source, pattern in (*[("", *entry) for entry in sources], *scoped):
        for index, line in enumerate((ROOT / source).read_text().splitlines(), 1):
            for key in dict.fromkeys(re.findall(pattern, line)):
                references.setdefault(prefix + key, {}).setdefault(layer, []).append(f"{source}:{index}")
    # Match shared consumers and prefix dispatch without counting a declaration
    # or the editor displaying its own value as evidence of a hardware effect.
    for source, pattern, layer in (
        ("native/core/src/bindings.cpp", r"input_availability_for\(e.path", "binding"),
        ("native/host-linux/src/frame_dump.cpp", r'w->key.rfind\("pi_startup\.", 0\)', "panel"),
    ):
        for index, line in enumerate((ROOT / source).read_text().splitlines(), 1):
            if re.search(pattern, line):
                prefix = "inputs." if layer == "binding" else "pi_startup."
                for key, handlers in references.items():
                    if key.startswith(prefix):
                        handlers.setdefault(layer, []).append(f"{source}:{index}")
    panel = "native/host-linux/src/frame_dump.cpp"
    for namespace, _, line in preference_control_policy((ROOT / panel).read_text()):
        for key, handlers in references.items():
            if key.startswith(namespace):
                handlers.setdefault("control_policy", []).append(f"{panel}:{line}")
    return references


def setting_route(key, references):
    layers = references.get(key, {})
    if key in ("program_library.select", "program_library.transfer"):
        permission = "reviewed file and verified controller grant"
    elif key == "interface.select":
        permission = "direct control, reviewed package and entry frame, plus packaged source during recovery setup"
    elif key in ("pi_pack.review", "pi_pack.install", "pi_pack.cancel") and "control_policy" in layers:
        permission = "packaged control and physical activation"
        if key != "pi_pack.cancel":
            permission += ", disconnected controller and unused destination"
        if key == "pi_pack.install":
            permission += ", matching review less than 60 seconds old"
    elif "control_policy" in layers:
        permission = "packaged control and physical activation"
    else:
        permission = "no dedicated appliance control rule found"
    if "binding" in layers:
        consumer = "input capability expression override"
    elif "gesture_preview" in layers:
        consumer = "gesture preview animation"
    elif "setting_read" in layers:
        consumer = "Linux host reads stored value"
    elif "editor" in layers:
        consumer = "host preference editor"
    elif "panel" in layers or "storage" in layers:
        consumer = "Linux setting handler"
    elif "schema" in layers:
        consumer = "storage only"
    else:
        consumer = "no handler identified"
    gap = consumer in ("storage only", "no handler identified")
    return dict(permission=permission, consumer=consumer,
                classification="missing host adapter" if gap else "awaiting verification")


def plugin_inventory():
    """Enumerate the contract separately from the Linux host and the demo fixture."""
    source = "contracts/native/include/smoothie_control/contracts.hpp"
    contract = (ROOT / source).read_text()
    for channel, pattern in (
        ("request", r"using PluginRequest\s*=\s*std::variant<([^>]+)>"),
        ("event", r"struct PluginEvent\s*\{[^}]*std::variant<([^>]+)>"),
        ("effect", r"using PluginEffect\s*=\s*std::variant<([^>]+)>"),
    ):
        declaration = re.search(pattern, contract)
        if not declaration:
            raise ValueError(f"Missing plugin {channel} declaration")
        yield dict(type="plugin_contract", channel=channel, source=source,
                   members=[key.strip() for key in declaration[1].split(",")],
                   sha256=hashlib.sha256(contract.encode()).hexdigest())

    demo = ROOT / "demos/plugin-hello"
    members = dict(read_content_members(demo, content_files(demo)))
    manifest = yaml.load(members["package.yaml"], Loader=LOADER)
    entry = manifest["entry_screen"]
    screen = yaml.load(members[entry], Loader=LOADER)
    for declaration in manifest["plugins"]:
        module = members[declaration["wasm_path"]]
        starts = [row for row in actions(screen) if row["category"] == "run_plugin"
                  and row["action"].get("plugin_id") == declaration["id"]]
        digest = hashlib.sha256(module).hexdigest()
        channel = "native/host-linux/plugins/guest_channel.hpp"
        pin = re.search(r'reference_digest\[\]\s*=\s*"([0-9a-f]{64})"', (ROOT / channel).read_text())
        yield dict(type="plugin_fixture", package=manifest["package_id"], entry=entry,
                   declaration=declaration, starts=starts, sha256=digest,
                   installed_by_default=False, execution_verified=False,
                   linux_reference=dict(build_flag="SC_PI_PLUGIN_RUNNER=1", pin_source=channel,
                                        digest_matches=bool(pin and pin[1] == digest),
                                        panel="native/host-linux/plugins/panel_plugin.cpp",
                                        helper="native/host-linux/plugins/guest_runner.cpp",
                                        emulator="pi-plugin-guest", machine_granted=False))


def inventory(family, folder, contract):
    package = ScreenPackage.read(folder, SHARED_LIBRARY)
    screens = package.resolved_documents(family)
    refused = set()
    try:
        edges = package_edges(screens)
        home = paths(screens, package.entry, edges=edges)
        recovery = paths(screens, RECOVERY, allowed=setup_routes(), denied=refused, edges=edges)
        utilities = {name: paths(screens, start, edges=edges) for name, start in native_routes().items()}
    except ValueError as exc:
        raise ValueError(f"{family}: {exc}") from exc
    for page, target in sorted(refused):
        yield dict(type="setup_denied", family=family, page=page, target=target)
    grants = {item["kind"]: item["grant"] for item in contract["intents"]}
    catalog = operation_profiles(contract)
    settings = setting_references()
    writes = Counter()
    counts = Counter(setup_denied=len(refused))
    classifications = {version: Counter() for version in catalog}
    for page, screen in sorted(screens.items()):
        alias = route_destination(screen)
        utility = {name: graph[page] for name, graph in utilities.items() if page in graph}
        group = ("alias" if alias else "home" if page in home else "recovery" if page in recovery
                 else "utility" if utility else "untraced")
        counts[group + ".screens"] += 1
        yield dict(type="screen", family=family, page=page, home=home.get(page), recovery=recovery.get(page),
                   alias=alias, utility=utility, sha256=hashlib.sha256(package.screens[page]).hexdigest(), group=group,
                   variants=variant_selectors(screen, page))
        if alias:
            continue
        for layout in guidance_layouts(screen):
            counts[group + "." + layout["category"]] += 1
            yield dict(type="guidance_layout", family=family, page=page, group=group, **layout)
        feedback = feedback_bindings(screen)
        for row in screen_actions(screen):
            counts[group + "." + row["category"]] += 1
            if row["category"] == "set_setting":
                row["setting"] = row["action"]["key"]
                writes[row["setting"]] += 1
                row["setting_route"] = setting_route(row["setting"], settings)
                if row["setting"] in STORAGE_FEEDBACK:
                    row["feedback_bindings"] = {
                        key: feedback.get((layout_key(row["location"]), key), [])
                        for key in STORAGE_FEEDBACK[row["setting"]]}
                if row["setting"] in ("program_library.select", "program_library.transfer"):
                    row["host_operation"] = row["setting"]
            if row["category"] == "machine_request":
                row.update(operation(row, family, page, grants, catalog))
                for version, profile in row["profiles"].items():
                    classifications[version][group + "." + profile["classification"]] += 1
                counts[group + ".origin." + row["request_origin"]] += 1
                fields = delivery_fields(row["action"]["intent"])
                row["feedback_bindings"] = {
                    key: feedback.get((layout_key(row["location"]), key), []) for key in fields}
                suffix = "feedback_text_candidate" if any(row["feedback_bindings"].values()) else "feedback_unmapped"
                counts[group + "." + suffix] += 1
                if suffix == "feedback_unmapped":
                    counts[group + ".unmapped." + row["request_origin"]] += 1
                    row["related_display_data"] = {
                        key: feedback[(layout_key(row["location"]), key)]
                        for key in observation_fields(row["action"]["intent"])
                        if (layout_key(row["location"]), key) in feedback}
                    kind = "related_text_only" if row["related_display_data"] else "no_related_text"
                    counts[group + "." + kind] += 1
            yield dict(type="action", family=family, page=page, group=group, **row)
    for key, occurrences in sorted(writes.items()):
        yield dict(type="setting_references", family=family, setting=key,
                   occurrences=occurrences, references=settings.get(key, {}), route=setting_route(key, settings))
    yield dict(type="summary", family=family, counts=counts, classifications=classifications,
               plugins=package.manifest.get("plugins", []))


def encoded_rows(rows):
    for row in rows:
        yield json.dumps(row, ensure_ascii=False, allow_nan=False)


def main():
    """Keep partial family summaries out of an unsuccessful inventory."""
    family = None
    stage = "interface_sources"
    try:
        sources = interface_sources()
        stage = "machine_catalog"
        contract = json.loads((ROOT / "contracts/types/machine_catalog.json").read_bytes())
        stage = "plugin_inventory"
        lines = list(encoded_rows(plugin_inventory()))
        stage = "host_operations"
        lines.extend(encoded_rows(host_operations(contract)))
        stage = "screen_inventory"
        for family in FAMILIES:
            if family not in sources:
                raise ValueError(f"Missing interface directory for {family}")
            lines.extend(encoded_rows(inventory(family, sources[family], contract)))
    except (OSError, ValueError, KeyError, TypeError, RecursionError, yaml.YAMLError) as exc:
        print(json.dumps(dict(type="error", stage=stage, family=family,
                              reason=type(exc).__name__, error=str(exc))))
        return 1
    for line in lines:
        print(line)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
