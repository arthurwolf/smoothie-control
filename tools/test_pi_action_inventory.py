"""Synthetic packages exercise literal routes without generating screen files."""
import unittest
import json
from contextlib import redirect_stdout
from io import StringIO
from unittest.mock import patch

import pi_action_inventory as pi

from pi_action_inventory import (ROOT, actions, guidance_layouts, screen_actions, delivery_fields,
                                 feedback_bindings, host_operations, native_routes, observation_fields,
                                 operation, operation_profiles, package_edges, paths, plugin_inventory,
                                 setting_references, setting_route, setup_routes)


class InventoryCommand(unittest.TestCase):
    def command(self, sources, family_rows):
        output = StringIO()
        with patch.object(pi, "interface_sources", return_value=sources), \
                patch.object(pi, "FAMILIES", ("mill", "printer")), \
                patch.object(pi, "plugin_inventory", return_value=[{"type": "plugin_fixture"}]), \
                patch.object(pi, "host_operations", return_value=[]), \
                patch.object(pi, "inventory", side_effect=family_rows), \
                patch("pathlib.Path.read_bytes", return_value=b"{}"), redirect_stdout(output):
            status = pi.main()
        return status, [json.loads(line) for line in output.getvalue().splitlines()]

    def test_late_route_error_replaces_partial_rows(self):
        def faulty(family, folder, contract):
            yield {"type": "screen", "family": family}
            if family == "printer":
                raise ValueError("home.yaml links to missing screen lost.yaml")
            yield {"type": "summary", "family": family}
        status, rows = self.command({"mill": "m", "printer": "p"}, faulty)
        self.assertEqual(status, 1)
        self.assertEqual(rows, [dict(type="error", family="printer", stage="screen_inventory",
                                     reason="ValueError", error="home.yaml links to missing screen lost.yaml")])

    def test_missing_package_is_a_family_error(self):
        status, rows = self.command({"mill": "m"}, lambda *args: [])
        self.assertEqual(status, 1)
        error, = rows
        self.assertEqual(error["family"], "printer")
        self.assertIn("Missing interface directory", error["error"])

    def test_bad_variant_reports_screen_and_index(self):
        def malformed(family, folder, contract):
            pi.variant_selectors({"variants": [{"root": {}}, None]}, "settings.yaml")
        status, rows = self.command({"mill": "m", "printer": "p"}, malformed)
        self.assertEqual(status, 1)
        error, = rows
        self.assertEqual(error["family"], "mill")
        self.assertIn("settings.yaml", error["error"])
        self.assertIn("variants[1]", error["error"])

    def test_valid_families_preserve_output_order(self):
        status, rows = self.command({"mill": "m", "printer": "p"},
                                    lambda family, *_: [dict(type="summary", family=family)])
        self.assertEqual(status, 0)
        self.assertEqual(rows, [dict(type="plugin_fixture"), dict(type="summary", family="mill"),
                                dict(type="summary", family="printer")])


class LiteralRouteDiagnostics(unittest.TestCase):
    def test_navigation_arguments_cannot_add_routes(self):
        navigate = {"kind": "navigate", "target": "actual",
                    "arguments": {"kind": "navigate", "target": "phantom"}}
        screens = {"home": {"on_enter": [navigate]}, "actual": {}}
        self.assertEqual(package_edges(screens), {"home": ["actual"], "actual": []})
        row, = actions(screens["home"])
        self.assertEqual(row["action"]["arguments"]["target"], "phantom")

    def test_argument_data_does_not_change_guidance_or_feedback(self):
        arguments = {"kind": "machine_request", "bindings": {"text": "screen.probe_cycle_delivery"}}
        navigate = {"kind": "navigate", "target": "file.yaml", "arguments": arguments}
        screen = {"root": {"kind": "container", "children": [
            {"kind": "text"}, {"kind": "button", "events": {"activate": [navigate]}}]}}
        self.assertEqual(feedback_bindings(screen), {})
        layout, = guidance_layouts(screen)
        self.assertEqual(layout["destinations"], ["file.yaml"])
        self.assertNotIn("machine_request", layout["kinds"])

    def test_bad_metadata_keeps_page_and_control_location(self):
        for field, malformed in [("bindings", [1]), ("events", False),
                                 ("events", {1: []}), ("a11y", None)]:
            page = {"root": {"kind": "button", "id": "broken", field: malformed}}
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, f"home.*root.*{field}"):
                package_edges({"home": page})

    def test_missing_start_and_invalid_start(self):
        with self.assertRaisesRegex(ValueError, "Missing route start: recovery"):
            paths({"home": {}}, "recovery")
        for start in [None, [], "", "  "]:
            with self.subTest(start=start), self.assertRaisesRegex(ValueError, "route start"):
                paths({}, start)

    def test_bad_navigation_target_keeps_page_and_action_location(self):
        for bad in [None, "", "   ", {}, [], 3]:
            screen = {"on_enter": [{"kind": "navigate", "target": bad}]}
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, "home.*on_enter.*literal"):
                paths({"home": screen}, "home")

    def test_unreachable_gesture_destination_is_still_checked(self):
        gesture = {"kind": "gesture", "action": {"kind": "open_screen", "path": "lost"}}
        screens = {"home": {}, "isolated": {"on_enter": [gesture]}}
        self.assertEqual(paths(screens, "home"), {"home": ["home"]})
        with self.assertRaisesRegex(ValueError, "isolated links to missing screen lost"):
            package_edges(screens)
        gesture["action"]["path"] = ["lost"]
        with self.assertRaisesRegex(ValueError, "isolated.*path.*literal"):
            package_edges(screens)

    def test_cached_adjacency_must_be_complete_for_visited_screens(self):
        screens = {"home": {}, "status": {}}
        with self.assertRaisesRegex(ValueError, "status: missing route list"):
            paths(screens, "home", edges={"home": ["status"]})
        for bad in [None, "status", {}, [False], [[]]]:
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, "home:"):
                paths(screens, "home", edges={"home": bad})

    def test_missing_target_is_not_a_setup_denial(self):
        refused = set()
        with self.assertRaisesRegex(ValueError, "setup links to missing screen lost"):
            paths({"setup": {}}, "setup", edges={"setup": ["lost"]},
                  allowed={"setup"}, denied=refused)
        self.assertEqual(refused, set())
        screens = {"setup": {}, "restricted": {}}
        found = paths(screens, "setup", edges={"setup": ["restricted"]},
                      allowed={"setup"}, denied=refused)
        self.assertEqual(found, {"setup": ["setup"]})
        self.assertEqual(refused, {("setup", "restricted")})

    def test_sorted_shortest_routes_match_cached_and_direct_walks(self):
        def page(*names):
            return {"on_enter": [{"kind": "navigate", "target": name} for name in names]}
        screens = {"home": page("b", "a", "a"), "a": page("last"), "b": page("last"),
                   "last": page("home")}
        edges = package_edges(screens)
        self.assertEqual(edges["home"], ["a", "b"])
        direct = paths(screens, "home")
        self.assertEqual(direct["last"], ["home", "a", "last"])
        self.assertEqual(direct, paths(screens, "home", edges=edges))


class PiActionInventory(unittest.TestCase):
    def test_authored_delivery_and_storage_feedback(self):
        screens = ROOT / "examples/shared-screens"
        for path, operations in (
            ("machine-v1/common/stop.yaml", {"stop": delivery_fields({"kind": "stop"})}),
            ("machine-v1/common/cancel-confirm.yaml", {"job_cancel": delivery_fields({"kind": "job_cancel"})}),
            ("device-v1/responsive/storage.yaml", pi.STORAGE_FEEDBACK),
        ):
            screen = pi.yaml.load((screens / path).read_bytes(), Loader=pi.LOADER)
            feedback = feedback_bindings(screen)
            layouts = {(), *(("variants", i) for i in range(len(screen.get("variants", []))))}
            found = {name: set() for name in operations}
            for row in screen_actions(screen):
                if row["category"] not in ("machine_request", "set_setting"):
                    continue
                action = row["action"]
                name = action.get("key") if row["category"] == "set_setting" else action.get("intent", {}).get("kind")
                if name not in operations:
                    continue
                layout = pi.layout_key(row["location"])
                found[name].add(layout)
                for field in operations[name]:
                    self.assertTrue(feedback.get((layout, field)), (path, layout, name, field))
            for name in operations:
                self.assertEqual(found[name], layouts, (path, name))
        self.assertIn("live.stop_request_result", delivery_fields({"kind": "stop"}))
        self.assertIn("live.cancel_request_result", delivery_fields({"kind": "job_cancel"}))

    def test_host_generated_queries_and_file_paths(self):
        contract = json.loads((ROOT / "contracts/types/machine_catalog.json").read_bytes())
        rows = list(host_operations(contract))
        index = {(r["origin"], r["operation"]): r for r in rows}
        self.assertEqual(len(index), len(rows))
        self.assertEqual([r["operation"] for r in rows if r["origin"] == "poll"],
                         ["status", "position", "temperature", "endstops", "homing", "job_progress", "job_time"])
        self.assertEqual({key for origin, key in index if origin == "preflight"},
                         {"status", "job_progress", "installation_identity", "firmware_identity"})
        for generation in ("v1", "v2"):
            self.assertTrue(index["preflight", "firmware_identity"]["profiles"][generation]["requires_pinned_version"])
        self.assertEqual({key for origin, key in index if origin == "identity"},
                         {"firmware_identity", "installation_identity"})
        self.assertEqual({key for origin, key in index if origin == "platform"}, {"connect", "disconnect"})
        self.assertEqual(index["poll", "position"]["profiles"]["v2"]["gate"], "not enabled by Pi profile")
        self.assertTrue(index["poll", "homing"]["profiles"]["v2"]["suppressed_during_alarm"])
        self.assertNotIn("suppressed_during_alarm", index["poll", "homing"]["profiles"]["v1"])
        self.assertEqual(index["program_library.select", "job_select"]["grant"], "machine.job")
        self.assertEqual(len(index["program_library.transfer", "transfer"]["stages"]), 2)
        for row in rows:
            self.assertTrue(row["source"]["lines"])
            self.assertEqual(len(row["source"]["sha256"]), 64)

    def test_reference_plugin_is_separate_from_linux_capability(self):
        requests, events, effects, reference = plugin_inventory()
        self.assertEqual(len(requests["members"]), 6)
        self.assertEqual(len(events["members"]), 7)
        self.assertEqual(set(effects["members"]), {
            "ReadPluginAsset", "ExecuteGuest", "TerminateGuest", "SceneChanged", "PluginCoreAction",
            "PluginStateRequest", "MachineRequestEffect", "PluginSoundRequest", "DialogRequest",
            "RetireScope", "RequestCompleted", "Diagnostic",
        })
        self.assertEqual(reference["sha256"], "14764c1da7469a053c305caf2079ef2a0b84d5d4f9b9ee881b460e85f6866442")
        self.assertEqual(reference["declaration"]["permissions"], ["scene"])
        self.assertEqual([(r["node"], r["action"]["entry"]) for r in reference["starts"]], [("start", "main")])
        self.assertFalse(reference["execution_verified"])
        self.assertFalse(reference["installed_by_default"])
        self.assertTrue(reference["linux_reference"]["digest_matches"])
        self.assertFalse(reference["linux_reference"]["machine_granted"])
        for field in ("pin_source", "panel", "helper"):
            self.assertTrue((ROOT / reference["linux_reference"][field]).is_file())

    def test_press_and_storage_handlers(self):
        refs = setting_references()
        self.assertIn("control_policy", refs["storage.recheck"])
        for key in ("pi_pack.review", "pi_pack.install", "pi_pack.cancel"):
            self.assertIn("control_policy", refs[key])
            self.assertIn("panel", refs[key])
        self.assertIn("control_policy", refs["controller_profile.scan"])
        self.assertIn("panel", refs["controller_profile.scan"])
        for field in ("action", "test", "slot"):
            self.assertIn("panel", refs["gestures." + field])
        for field in ("binding", "defaults", "long_ms", "gap_ms", "parameter.values", "parameter.levels",
                      "parameter.path", "parameter.macro_id", "parameter.value"):
            self.assertIn("editor", refs["gestures." + field])
        self.assertNotIn("gestures.path", refs)

    def test_preference_writes_require_matching_screen_and_physical_control(self):
        panel = (ROOT / "native/host-linux/src/frame_dump.cpp").read_text()
        routes = list(pi.preference_control_policy(panel))
        self.assertEqual([(ns, path) for ns, path, _ in routes], [
            ("gestures.", "shared/gestures-v1/settings.yaml"),
            ("favorites.", "shared/gestures-v1/favorite-settings.yaml"),
        ])
        for _, path, line in routes:
            self.assertIn(path, panel.splitlines()[line - 1])
        refs = setting_references()
        for key in ("gestures.test", "gestures.parameter.path", "favorites.add", "favorites.macro_id"):
            self.assertEqual(setting_route(key, refs)["permission"], "packaged control and physical activation")
        with self.assertRaisesRegex(ValueError, "policy changed"):
            list(pi.preference_control_policy(panel.replace("!from_input_dispatch", "false")))

    def test_typed_favorites_link_reaches_native_utility(self):
        destination = native_routes()["favorites"]
        control = {"id": "pi_favorites", "visible_when": "pi",
                   "events": {"activate": [{"kind": "gesture", "action": {"kind": "favorites"}}]}}
        row, = actions(control)
        self.assertEqual(row["destination"], destination)
        self.assertEqual(row["guards"], ({"visible_when": "pi"},))
        screens = {"settings": control, destination: {}}
        self.assertEqual(paths(screens, "settings")[destination], ["settings", destination])
        self.assertNotIn(destination, paths(screens, "settings", allowed=set()))

    def test_favorite_handlers_are_scoped_to_their_setting_namespace(self):
        references = setting_references()
        for field in ("add", "select", "up", "down", "remove"):
            self.assertIn("panel", references["favorites." + field])
        for field in ("label", "kind", "path", "macro_id"):
            self.assertIn("editor", references["favorites." + field])
            self.assertNotIn("editor", references.get(field, {}))

    def test_settings_distinguish_schema_from_panel_policy(self):
        references = setting_references()
        self.assertIn("schema", references["inputs.encoder"])
        self.assertIn("schema", references["wifi.password"])
        self.assertIn("storage", references["network.connect"])
        self.assertIn("control_policy", references["program_library.cancel_upload"])
        self.assertIn("panel", references["program_library.cancel_upload"])
        self.assertNotIn("schema", references["program_library.cancel_upload"])

    def test_setting_routes_distinguish_binding_and_persistence(self):
        refs = setting_references()
        for key in ("display.brightness", "display.timeout_s", "sound.enabled", "sound.volume_percent"):
            self.assertIn("setting_read", refs[key])
        self.assertIn("binding", refs["inputs.keyboard"])
        for key in ("pi_orientation.preview", "pi_orientation.keep", "pi_orientation.cancel"):
            self.assertIn("panel", refs[key])
            self.assertEqual(setting_route(key, refs)["permission"], "packaged control and physical activation")
        self.assertIn("panel", refs["pi_startup.desktop"])
        self.assertEqual(setting_route("display.reduced_motion", refs)["consumer"], "gesture preview animation")
        self.assertEqual(setting_route("undefined", refs)["classification"], "missing host adapter")
        self.assertEqual(setting_route("pi_startup.desktop", refs)["permission"],
                         "packaged control and physical activation")
        self.assertIn("verified controller", setting_route("program_library.select", refs)["permission"])

    def test_feedback_is_scoped_to_the_rendered_layout(self):
        hint = {"id": "delivery", "bindings": {"text": "screen.playback_delivery.delivery"}}
        fields = feedback_bindings({
            "root": {"children": [hint, {"visible_when": "screen.stop_delivery"},
                                  {"kind": "empty_state", "bindings": {"title": "screen.job_list_delivery"}}]},
            "variants": [{"root": {"bindings": {"text": "live.pause_request_result.delivery"}}},
                         {"root": hint}]})
        self.assertEqual(fields[(), "screen.playback_delivery"][0]["node"], "delivery")
        self.assertEqual(fields[(), "screen.job_list_delivery"][0]["location"][-1], "title")
        self.assertNotIn(((), "screen.stop_delivery"), fields)
        self.assertNotIn((("variants", 0), "screen.playback_delivery"), fields)
        self.assertIn((("variants", 0), "live.pause_request_result"), fields)
        self.assertIn((("variants", 1), "screen.playback_delivery"), fields)

    def test_related_telemetry_is_separate_from_request_delivery(self):
        jog = {"kind": "jog", "axis": "x"}
        fields = feedback_bindings({"root": {"bindings": {"text": "machine.axes.x.value"},
                                              "enabled_when": "machine.status_machine_axes.x.validity"},
                                    "variants": [{"root": {"bindings": {"label": "machine.work_axes.x.value"}}}]})
        self.assertIn(((), "machine.axes"), fields)
        self.assertNotIn(((), "machine.status_machine_axes"), fields)
        self.assertNotIn(((), "machine.work_axes"), fields)
        self.assertIn("machine.axes", observation_fields(jog))
        self.assertEqual(delivery_fields(jog), ("screen.jog_delivery",))
        self.assertNotIn("machine.probing", observation_fields({"kind": "stop"}))

    def test_delivery_fields_distinguish_intent_parameters(self):
        self.assertEqual(delivery_fields(dict(kind="probe_cycle", target="start")), ("screen.probe_cycle_delivery",))
        self.assertEqual(delivery_fields(dict(kind="set_output", output_id={"expr": "$item.id"}, value=0)),
                         ("screen.output_requests",))
        self.assertEqual(delivery_fields(dict(kind="set_output", value=0)), ("screen.output_zero_delivery",))
        self.assertEqual(delivery_fields(dict(kind="set_output", value=2)), ("screen.output_setpoint_delivery",))
        self.assertEqual(delivery_fields(dict(kind="set_override", target="speed")), ("session.override_speed_delivery",))
        self.assertEqual(delivery_fields(dict(kind="query", query_kind="temperature")), ())
        self.assertEqual(delivery_fields(dict(kind="query", query_kind="machine_config")),
                         ("live.configuration_request_result",))
        self.assertNotIn("live.pause_request_result", delivery_fields(dict(kind="job_resume")))

    def test_alias_supersedes_body_and_cycle_terminates(self):
        screens = {
            "home": {"variants": [{"root": {"kind": "navigate", "target": "alias"}}]},
            "alias": {"extensions": {"smoothie-control:route-alias": {
                "kind": "navigate", "target": "shared/task", "arguments": {}}},
                "root": {"kind": "navigate", "target": "unused"}},
            "shared/task": {"root": {"kind": "navigate", "target": "home"}},
            "unused": {},
        }
        found = paths(screens, "home")
        self.assertEqual(found["shared/task"], ["home", "alias", "shared/task"])
        self.assertNotIn("unused", found)
        del screens["shared/task"]
        with self.assertRaises(ValueError):
            paths(screens, "home")

    def test_query_origin_keeps_timer_and_conditional_guards_separate(self):
        query = {"kind": "machine_request", "if": "supported", "intent": {"kind": "query", "query_kind": "status"}}
        timer = {"kind": "start_timer", "key": "readback", "delay_ms": 1000, "repeat": True, "then": [query]}
        hidden = "!(capabilities.target_pi ?? false)"
        rows = list(actions([timer, dict(timer, repeat=False), {"visible_when": hidden, "events": {"activate": [query]}},
                             {"visible_when": hidden + " || override", "events": {"activate": [query]}}, query]))
        self.assertEqual([row["request_origin"] for row in rows],
                         ["periodic", "delayed", "hidden_on_pi", "unresolved", "unresolved"])
        self.assertEqual(rows[0]["timer"]["delay_ms"], 1000)
        self.assertEqual(rows[0]["guards"], ({"if": "supported"},))
        self.assertIsNone(rows[-1]["timer"])

    def test_repeated_control_keeps_parent_guard_and_source(self):
        pause = {"kind": "machine_request", "intent": {"kind": "job_pause"}}
        button = {"kind": "button", "id": "operator_pause", "enabled_when": "can_pause",
                  "events": {"activate": [pause]}}
        screen = {"root": {"visible_when": "visible", "children": [button]},
                  "variants": [{"root": button}]}
        base, variant = actions(screen)
        self.assertEqual(base["node"], "operator_pause")
        self.assertNotEqual(base["location"], variant["location"])
        self.assertEqual(len(base["guards"]), 2)
        self.assertEqual(len(variant["guards"]), 1)
        self.assertIn("candidate", operation(base, "laser", "run-laser.yaml", {}, {})["disposition"])
        self.assertEqual(operation(base, "cnc", "run-laser.yaml", {}, {})["disposition"], "no generic Pi grant")

    def test_static_controls_are_distinct_from_runtime_gates_and_guidance(self):
        action = {"kind": "machine_request", "intent": {"kind": "stop"}}
        screen = {"root": {"kind": "container", "children": [
            {"id": "disabled", "kind": "button", "enabled_when": "false", "text": "Test",
             "events": {"activate": [action]}},
            {"id": "guarded", "kind": "button", "enabled_when": "machine.ready == false",
             "bindings": {"text": "session.action_label"}, "events": {"activate": [action]}},
            {"id": "info", "kind": "text", "text": "Use the controller"},
            {"id": "report", "kind": "text", "bindings": {"text": "machine.state"}},
            {"id": "empty", "kind": "switch"},
            {"id": "fixed", "kind": "slider", "bindings": {"enabled": False}},
        ]}, "variants": [{"root": {"kind": "button", "id": "test", "enabled": False}}]}
        rows = list(actions(screen))
        self.assertEqual([r["node"] for r in rows if r["category"] == "explicitly_disabled"],
                         ["disabled", "fixed", "test"])
        self.assertEqual([r["node"] for r in rows if r["category"] == "guidance_candidate"], ["info"])
        self.assertEqual([r["node"] for r in rows if r["category"] == "no_direct_handler"], ["empty"])
        disabled, guarded = [r for r in rows if r["category"] == "machine_request"]
        self.assertEqual(disabled["control"]["labels"], {"text": "Test"})
        self.assertEqual(guarded["control"]["bindings"], {"text": "session.action_label"})
        self.assertEqual(guarded["node"], "guarded")

    def test_form_submission_is_scoped_to_exact_draft_and_layout(self):
        field = {"kind": "text_input", "id": "axis"}
        commit = {"kind": "set_setting", "key": "fixture.save", "value_expr": "screen.draft_axis"}
        screen = {"root": {"children": [field, {"kind": "text_input", "id": "ax"},
                                        {"kind": "button", "id": "apply", "events": {"activate": [commit]}}]},
                  "variants": [{"root": field}]}
        linked, prefix, write, variant = screen_actions(screen)
        self.assertEqual(linked["category"], "draft_with_separate_write")
        self.assertEqual(linked["consumers"][0]["setting"], "fixture.save")
        self.assertEqual(linked["consumers"][0]["node"], "apply")
        self.assertEqual(linked["consumers"][0]["location"], write["location"])
        self.assertEqual(prefix["category"], "no_direct_handler")
        self.assertEqual(variant["category"], "no_direct_handler")

    def test_native_pages_and_bound_conditions(self):
        self.assertEqual(native_routes()["brightness"], "shared/gestures-v1/brightness.yaml")
        row, = actions({"bindings": {"visible": "on_pi", "enabled": "idle"},
                        "events": {"activate": [{"kind": "set_setting", "key": "display.brightness"}]}})
        self.assertEqual(row["guards"], ({"bindings.visible": "on_pi"}, {"bindings.enabled": "idle"}))

    def test_generation_overrides_and_unsupported_actions(self):
        contract = json.loads((ROOT / "contracts/types/machine_catalog.json").read_bytes())
        profiles = operation_profiles(contract)
        self.assertNotEqual(profiles["v1"]["stop"]["meaning"], profiles["v2"]["stop"]["meaning"])
        self.assertNotIn("job_delete", profiles["v1"])
        row = {"node": "remove", "action": {"intent": {"kind": "job_delete"}}}
        found = operation(row, "printer", "job.yaml", {}, profiles)
        self.assertEqual(found["profiles"]["v1"]["gate"], "no portable wire operation")
        self.assertEqual(found["profiles"]["v1"]["classification"], "missing portable operation")
        self.assertEqual(found["profiles"]["v2"]["classification"], "missing host adapter")
        self.assertEqual(found["profiles"]["v2"]["capability"], "job.delete")
        self.assertEqual(found["profiles"]["v2"]["gate"], "not enabled by Pi profile")
        self.assertEqual(found["disposition"], "no generic Pi grant")

    def test_observations_require_profile_and_selection_needs_a_separate_grant(self):
        contract = json.loads((ROOT / "contracts/types/machine_catalog.json").read_bytes())
        profiles = operation_profiles(contract)
        for intent, expected in (
                ({"kind": "query", "query_kind": "position"}, "missing host adapter"),
                ({"kind": "refresh_status"}, "awaiting verification"),
                ({"kind": "job_select"}, "missing host adapter")):
            row = {"node": "button", "action": {"intent": intent}}
            result = operation(row, "printer", "job.yaml", {}, profiles)
            for version in ("v1", "v2"):
                with self.subTest(intent=intent, version=version):
                    self.assertEqual(result["profiles"][version]["classification"], expected)

    def test_configuration_read_requires_manual_v2_discovery(self):
        profiles = operation_profiles(json.loads((ROOT / "contracts/types/machine_catalog.json").read_bytes()))
        for node in ("n6", "n7"):
            row = {"node": node, "action": {"intent": {"kind": "query", "query_kind": "machine_config"}}}
            found = operation(row, "cnc", "shared/machine-v1/connection/discovery.yaml", {}, profiles)
            self.assertEqual(found["profiles"]["v2"]["classification"], "awaiting verification")
            self.assertIn("HTTP with pinned installation identity", found["profiles"]["v2"]["gate"])
            self.assertEqual(found["profiles"]["v1"]["classification"], "missing host adapter")
            other = operation(row, "cnc", "job.yaml", {}, profiles)
            self.assertEqual(other["profiles"]["v2"]["classification"], "missing host adapter")

    def test_probe_cycle_uses_the_dedicated_portable_channel(self):
        contract = json.loads((ROOT / "contracts/types/machine_catalog.json").read_bytes())
        profiles = operation_profiles(contract)
        row = {"node": "review", "action": {"intent": {"kind": "probe_cycle", "target": "review"}}}
        found = operation(row, "cnc", "probe.yaml", {}, profiles)["profiles"]
        self.assertEqual(found["v1"]["classification"], "unsupported on that controller")
        self.assertEqual(found["v2"]["classification"], "missing host adapter")
        self.assertEqual(found["v2"]["capability"], "probe_cycle")
        self.assertIn("probe_enabled", (ROOT / found["v2"]["source"]).read_text())

    def test_cancel_is_limited_to_review(self):
        contract = json.loads((ROOT / "contracts/types/machine_catalog.json").read_bytes())
        profiles = operation_profiles(contract)
        row = {"node": "n9", "action": {"intent": {"kind": "job_cancel"}}}
        found = operation(row, "printer", "shared/machine-v1/common/cancel-confirm.yaml", {}, profiles)
        self.assertIn("reviewed cancellation", found["disposition"])
        self.assertEqual(found["profiles"]["v1"]["classification"], "awaiting verification")
        self.assertEqual(found["profiles"]["v2"]["classification"], "missing host adapter")
        self.assertIn("opt-in", found["profiles"]["v1"]["gate"])
        self.assertEqual(found["profiles"]["v2"]["gate"], "not enabled by Pi profile")
        self.assertEqual(operation(row, "printer", "job.yaml", {}, profiles)["disposition"], "no generic Pi grant")

    def test_device_setup_does_not_inherit_the_full_home_graph(self):
        allowed = setup_routes()
        self.assertIn("shared/device-v1/responsive/pi-first-boot.yaml", allowed)
        self.assertIn("shared/device-v1/responsive/storage.yaml", allowed)
        self.assertIn("shared/device-v1/responsive/interfaces.yaml", allowed)
        self.assertNotIn("job.yaml", allowed)
        screens = {"setup": {"root": {"kind": "navigate", "target": "job.yaml"}},
                   "job.yaml": {"root": {"kind": "navigate", "target": "controls"}},
                   "controls": {}}
        denied = set()
        self.assertIn("controls", paths(screens, "setup"))
        self.assertEqual(paths(screens, "setup", allowed=allowed, denied=denied), {"setup": ["setup"]})
        self.assertEqual(denied, {("setup", "job.yaml")})

    def test_static_reading_distinguishes_layouts_and_shared_actions(self):
        heading = {"kind": "text", "text": "Status"}
        def body(child):
            return {"kind": "container", "children": [heading, child]}
        def button(kind):
            return {"kind": "button", "events": {"activate": [{"kind": kind}]}}
        def route(target):
            return {"kind": "button", "events": {"activate": [{"kind": "navigate", "target": target}]}}
        screen = {"root": body(button("back")), "variants": [
            {"root": body(route("file.yaml")), "when": "compact"},
            {"root": body(route("stop.yaml")), "when": "offline"},
            {"root": body(button("machine_request"))},
            {"root": body({"kind": "text", "bindings": {"text": "machine.state"}})},
            {"root": body({"kind": "button"})},
            {"root": body({"kind": "slider"})}]}
        rows = list(guidance_layouts(screen))
        self.assertEqual([(r["layout"], r["category"], r["selector"].get("when")) for r in rows],
                         [(0, "static_reading", None), (1, "navigation_with_text", "compact"),
                          (2, "static_reading", "offline")])
        self.assertEqual(rows[1]["destinations"], ["file.yaml"])
        self.assertEqual(rows[2]["targets"], ["stop.yaml"])
        self.assertFalse(rows[2]["destinations"])
        screen["on_enter"] = [{"kind": "set_setting"}]
        self.assertEqual(list(guidance_layouts(screen)), [])

    def test_recursion_is_an_error(self):
        loop = []
        loop.append(loop)
        with self.assertRaises(ValueError):
            list(actions(loop))


if __name__ == "__main__":
    unittest.main()
