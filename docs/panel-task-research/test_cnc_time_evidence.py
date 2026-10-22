"""Preserve task-time study denominators without calibrating panel attention."""
import copy
import importlib
import json
from pathlib import Path
import unittest

class CncTimeEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.data=json.loads(Path(__file__).with_name('cnc-operator-time-evidence.json').read_text())

    def validate(self,data):
        return importlib.import_module('cnc_time_evidence').validate_cnc_time_evidence(data)

    def test_source_record_reconciles_without_mutation(self):
        original=copy.deepcopy(self.data)
        self.validate(self.data)
        self.assertEqual(self.data,original)

    def test_rejects_projected_parts_as_observed_cycles(self):
        self.data['scope']['measured_cycles_per_mode_reported']=100
        with self.assertRaises(ValueError): self.validate(self.data)

    def test_rejects_automatic_time_as_human_work(self):
        row=next(r for r in self.data['operation_rows'] if r['id']=='workpiece_machining')
        row['baseline']['category']='manual_on_site'
        with self.assertRaises(ValueError): self.validate(self.data)

    def test_rejects_erased_remote_work(self):
        self.data['reported_100_part_summaries']['remote_mode']['remote_execution_seconds']=0
        with self.assertRaises(ValueError): self.validate(self.data)

    def test_rejects_changed_projection_incidence(self):
        row=next(r for r in self.data['operation_rows'] if r['id']=='replace_worn_tool')
        row['incidence']='per_workpiece'
        with self.assertRaises(ValueError): self.validate(self.data)

    def test_rejects_unjustified_attention_calibration(self):
        self.data['model_integration']['numeric_calibration_allowed']=True
        with self.assertRaises(ValueError): self.validate(self.data)

    def test_limit_retains_periodic_interventions(self):
        self.data['equation_2']['asymptotic_reduction_percent']=100/3
        with self.assertRaises(ValueError): self.validate(self.data)

    def test_completion_audit_keeps_study_separate_from_calibration(self):
        from completion_audit import generate
        audit=generate()
        self.assertEqual(audit['cnc_operator_time_evidence'],self.data)
        self.assertFalse(audit['complete'])
        self.assertIn('cnc-operator-time-evidence.json',audit['input_sha256'])
        self.assertIn('one experienced operator',next(r for r in audit['requirements'] if r['id']=='frequency-duration')['evidence'])

if __name__=='__main__': unittest.main()
