"""Acceptance must reject subsets, duplicates, failures and panics."""
import importlib.util
from pathlib import Path
import unittest
spec = importlib.util.spec_from_file_location("network_acceptance", Path(__file__).parents[1] / "tools/emulated_network_test.py")
acceptance = importlib.util.module_from_spec(spec)
spec.loader.exec_module(acceptance)

class NetworkTranscriptTests(unittest.TestCase):
    def setUp(self):
        self.complete = "\n".join("SC_NET_CASE " + name + " PASS" for name in acceptance.EXPECTED_CASES) + "\nSC_NET_FINISHED PASS\n"

    def test_complete_run_is_accepted(self):
        acceptance.validate_transcript(self.complete)

    def test_partial_duplicate_failed_and_panicking_runs_are_rejected(self):
        for transcript in (
            self.complete.replace("SC_NET_CASE dns PASS\n", ""),
            self.complete + "SC_NET_CASE dns PASS\n",
            self.complete.replace("SC_NET_CASE tls_rejection PASS", "SC_NET_CASE tls_rejection FAIL"),
            self.complete.replace("SC_NET_FINISHED PASS\n", ""),
            self.complete + "Guru Meditation Error",
            self.complete + "abort()",
        ):
            with self.subTest(transcript=transcript), self.assertRaises(RuntimeError):
                acceptance.validate_transcript(transcript)

if __name__ == "__main__":
    unittest.main()
