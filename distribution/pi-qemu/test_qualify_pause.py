import contextlib
import io
import json
import unittest

from unittest.mock import Mock, patch

from qualify_pause import validate_discovery, validate, validate_denial, validate_stop
from pause_controller_fixture import serve_serial


def transcript(commands, lost=True):
    events = []
    for command in commands.split():
        events.append(dict(type="command", wire_hex=(command + "\n").encode().hex()))
        if lost and command == "M25":
            events.append(dict(type="pause_ack_withheld"))
    events.append(dict(type="result", pause_received=True, stop_received=False))
    return events


class PauseReplayTest(unittest.TestCase):
    def test_manual_discovery_requires_idle_verified_session_and_resumed_polling(self):
        before = b"M115\n$G\nget status\nM27\n"
        read = b"cat /sd/config.ini -d\n"
        after = b"M27\n$G\nget status\n"
        marker = Mock()
        marker.is_file.return_value = True
        def peer(wire):
            output = io.StringIO()
            replies = []
            with contextlib.redirect_stdout(output), patch("pause_controller_fixture.time.sleep") as delay:
                serve_serial(io.BytesIO(wire), replies.append, False, idle=True, v2_greeting=True, discovery=marker)
            if read in wire:
                delay.assert_called_once_with(5)
                self.assertIn(b"[extruder]\nhotend.enable = true\n[temperature control]\nbed.enable = true\n\x1a", replies)
            validate_discovery([{"type":"ready"}] + [json.loads(line) for line in output.getvalue().splitlines()])
        peer(before + read + after)
        for invalid in (before + after, before + read, before + read + read + after,
                        before + read + before, b"M115\n" + read + after,
                        before + read + b"M24\n" + after):
            with self.subTest(wire=invalid), self.assertRaises(ValueError):
                peer(invalid)
        marker.is_file.return_value = False
        with self.assertRaisesRegex(ValueError, "before operator activation"):
            peer(before + read + after)

    def test_controller_fixture(self):
        start = b"M115\nprogress\n"
        for request, wire in (
            ("pause", start + b"M25\nprogress\n"),
            ("lost", start + b"M25\n" + start),
            ("stop", start + b"M112\n"),
            ("denied", start),
            ("mismatch", b""),
        ):
            with self.subTest(request=request):
                output = io.StringIO()
                replies = []
                with contextlib.redirect_stdout(output):
                    serve_serial(io.BytesIO(wire), replies.append, request in ("pause", "lost"),
                                 expect_stop=request == "stop", drop_pause_ack=request == "lost")
                events = [json.loads(line) for line in output.getvalue().splitlines()]
                if request in ("pause", "lost"):
                    validate(events, request == "lost")
                    self.assertIn(b"paused", replies[-1])
                    self.assertEqual(len(replies), 4)
                elif request == "stop":
                    validate_stop(events)
                    self.assertIn(b"Emergency Stop Requested", replies[-1])
                else:
                    validate_denial(events, request == "mismatch")

    def test_stop_requires_exactly_one_request_after_identity_and_status(self):
        events = transcript("M115 progress M112", False)
        events[-1] = dict(type="result", pause_received=False, stop_received=True)
        validate_stop(events)
        for invalid in (events[1:], events[:1] + events[2:], events[:2] + events[-1:],
                        events[:3] + events[2:], events[:-1], events + transcript("M25", False)[:1]):
            with self.assertRaises(ValueError):
                validate_stop(invalid)

    def test_lost_stop_requires_fresh_identity_without_replay(self):
        output = io.StringIO()
        replies = []
        with contextlib.redirect_stdout(output):
            serve_serial(io.BytesIO(b"M115\nprogress\nM112\nM115\nprogress\n"),
                         replies.append, False, expect_stop=True, drop_stop_ack=True)
        events = [json.loads(line) for line in output.getvalue().splitlines()]
        self.assertEqual(len(replies), 4)
        self.assertEqual(replies[:2], replies[2:])
        self.assertEqual(events[3], {"type": "stop_ack_withheld"})
        validate_stop(events, True)
        with self.assertRaises(ValueError):
            validate_stop(events)
        for invalid in (events[:3] + events[4:], events[:4] + events[5:],
                        events[:5] + events[6:], events[:3] + [dict(type="pause_ack_withheld")] + events[4:],
                        events[:4] + events[3:], events[:-1] + [events[2], events[-1]]):
            with self.assertRaises(ValueError):
                validate_stop(invalid, True)

    def test_denial_requires_read_only_observations(self):
        events = transcript("M115 progress", False)
        events[-1]["pause_received"] = False
        validate_denial(events, False)
        for command in ("M25", "M112", "M24", "abort"):
            with self.subTest(command=command), self.assertRaises(ValueError):
                validate_denial(events[:-1] + transcript(command, False)[:1] + events[-1:], False)

    def test_identity_mismatch_requires_silence(self):
        result = dict(type="result", pause_received=False, stop_received=False)
        validate_denial([result], True)
        with self.assertRaises(ValueError):
            validate_denial(transcript("M115", False)[:1] + [result], True)
        with self.assertRaises(ValueError):
            validate_denial([result], False)

    def test_acknowledged(self):
        validate(transcript("M115 progress M25 progress", False), False)

    def test_reconnected(self):
        validate(transcript("M115 progress M25 M115 progress"), True)

    def test_reject_stale_observations_and_unexpected_writes(self):
        for commands in (
            "progress M115 M25 M115 progress",
            "M115 progress M115 M25 M115 progress",
            "M115 progress M25 progress",
            "M115 progress M25 progress M115",
            "M115 progress M25 M115 progress M115",
            "M115 progress M25 M115 progress M25",
            "M115 progress M25 M115 progress M112",
            "M115 progress M25 M115 progress M24",
        ):
            with self.subTest(commands=commands), self.assertRaises(ValueError):
                validate(transcript(commands), True)


if __name__ == "__main__":
    unittest.main()
