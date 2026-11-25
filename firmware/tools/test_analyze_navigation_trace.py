"""Synthetic trace tests; these never contact an ESP32 or prove device latency."""
import unittest
from analyze_navigation_trace import analyze_trial


def trial():
    names = [
        ("input_admitted", 0, 42),
        ("frame_scene", 7, 10),
        ("frame_assets", 2, 10),
        ("frame_submit", 100, 10),
        ("frame_complete", 0, 100),
        ("frame_scene", 7, 11),
        ("frame_assets", 0, 11),
        ("frame_submit", 101, 11),
        ("frame_complete", 0, 101),
    ]
    events = [{"at_us": 1000 + i * 100, "event": name,
               "duration_us": duration, "value": value}
              for i, (name, duration, value) in enumerate(names)]
    events.insert(1, {"at_us": 1050, "event": "nav_origin", "duration_us": 900, "value": 42})
    events.insert(2, {"at_us": 1075, "event": "nav_activate", "duration_us": 25, "value": 900})
    events.insert(4, {"at_us": 1150, "event": "nav_present", "duration_us": 100, "value": 900})
    for i, event in enumerate(events):
        event["sequence"] = i + 1
    return {"input_request_id": 42, "target_screen_instance_id": 7,
            "source_screen_instance_id": 6, "trace_complete": True,
            "events": events}


class NavigationTraceTests(unittest.TestCase):
    def test_input_without_navigation_origin_is_rejected(self):
        value = trial()
        value["events"][1]["event"] = "unrelated"
        with self.assertRaisesRegex(ValueError, "navigation origin"):
            analyze_trial(value)

    def test_unrelated_navigation_origin_is_rejected(self):
        value = trial()
        value["events"][1]["value"] = 43
        with self.assertRaisesRegex(ValueError, "navigation origin"):
            analyze_trial(value)

    def test_duplicate_navigation_origin_is_rejected(self):
        value = trial()
        value["events"][4].update(event="nav_origin", duration_us=901, value=42)
        with self.assertRaisesRegex(ValueError, "navigation origin"):
            analyze_trial(value)

    def test_unrelated_navigation_stages_are_rejected(self):
        value = trial()
        for event in value["events"]:
            if event["event"] in ("nav_activate", "nav_present"):
                event["value"] = 901
        with self.assertRaisesRegex(ValueError, "navigation stages"):
            analyze_trial(value)

    def test_navigation_presentation_for_another_instance_is_rejected(self):
        value = trial()
        value["events"][3]["duration_us"] = 8
        with self.assertRaisesRegex(ValueError, "target instance"):
            analyze_trial(value)

    def test_fallback_is_not_final_screen_completion(self):
        result = analyze_trial(trial())
        self.assertEqual(result["final_revision"], 11)
        self.assertEqual(result["navigation_request_id"], 900)
        self.assertEqual(result["lcd_complete_ms"], 0.8)
        self.assertEqual(result["first_target_frame_ms"], 0.1)
        self.assertEqual(result["navigation_to_lcd_complete_ms"], 0.75)
        self.assertEqual(result["activation_to_lcd_complete_ms"], 0.725)
        self.assertIsNone(result["sampled_min_internal_free_bytes"])
        self.assertIsNone(result["sampled_min_internal_largest_block_bytes"])

    def test_heap_samples_are_bounded_by_input_and_completion(self):
        value = trial()
        events = value["events"]
        events.insert(0, dict(event="nav_heap_int", at_us=900, duration_us=10, value=5))
        events.insert(6, dict(event="nav_heap_int", at_us=1175, duration_us=200, value=90))
        events.insert(8, dict(event="nav_heap_int", at_us=1250, duration_us=210, value=80))
        events.append(dict(event="nav_heap_int", at_us=1900, duration_us=100, value=40))
        for sequence, event in enumerate(events, 1):
            event["sequence"] = sequence
        result = analyze_trial(value)
        self.assertEqual(result["sampled_min_internal_free_bytes"], 200)
        self.assertEqual(result["sampled_min_internal_largest_block_bytes"], 80)

    def test_same_revision_asset_repaint_has_its_own_submission(self):
        value = trial()
        for event in value["events"]:
            if event["event"] in ("frame_scene", "frame_assets", "frame_submit"):
                event["value"] = 10
        self.assertEqual(analyze_trial(value)["lcd_complete_ms"], 0.8)

    def test_late_fallback_completion_cannot_certify_asset_ready_repaint(self):
        value = trial()
        for event in value["events"]:
            if event["event"] in ("frame_scene", "frame_assets", "frame_submit"):
                event["value"] = 10
        del value["events"][-2]  # No new submission: only old fallback DMA completes.
        value["events"][-1]["value"] = 100
        for i, event in enumerate(value["events"]):
            event["sequence"] = i + 1
        with self.assertRaisesRegex(ValueError, "submission"):
            analyze_trial(value)

    def test_dropped_records_are_rejected(self):
        value = trial()
        value["events"][3]["sequence"] += 1
        with self.assertRaisesRegex(ValueError, "sequence"):
            analyze_trial(value)

    def test_incomplete_assets_are_rejected(self):
        value = trial()
        value["events"][9]["duration_us"] = 1
        with self.assertRaisesRegex(ValueError, "asset-ready"):
            analyze_trial(value)

    def test_final_frame_requires_its_own_completion(self):
        value = trial()
        value["events"][-1]["value"] = 10
        with self.assertRaisesRegex(ValueError, "completion"):
            analyze_trial(value)

    def test_overlapping_inputs_are_rejected(self):
        value = trial()
        value["events"][3]["event"] = "input_admitted"
        with self.assertRaisesRegex(ValueError, "overlapping"):
            analyze_trial(value)

    def test_failed_asset_cannot_count_as_ready(self):
        value = trial()
        value["events"][3]["event"] = "asset_failed"
        with self.assertRaisesRegex(ValueError, "asset failure"):
            analyze_trial(value)

    def test_same_screen_is_not_navigation(self):
        value = trial()
        value["source_screen_instance_id"] = 7
        with self.assertRaisesRegex(ValueError, "same screen"):
            analyze_trial(value)


if __name__ == "__main__":
    unittest.main()
