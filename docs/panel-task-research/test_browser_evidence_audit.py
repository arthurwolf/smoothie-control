"""Retained browser observations must not imply full research acceptance."""
import unittest
import completion_audit
class BrowserEvidenceAudit(unittest.TestCase):
 def test_missing_observation_does_not_invent_a_pass(self):
  self.assertIsNone(completion_audit.presentation_evidence({}))
 def test_full_image_loading_keeps_acceptance_limits(self):
  report=completion_audit.generate()
  row=next(r for r in report['requirements'] if r['id']=='html-presentation')
  self.assertIn('2102 desktop images loaded',row['evidence'])
  self.assertIn('not source-fidelity or native-runtime acceptance',row['evidence'])
  self.assertIn('cache freshness',row['remaining'])
  self.assertFalse(report['complete'])
