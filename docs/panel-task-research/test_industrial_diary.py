"""Keep operator diary denominators and censored task-time shares separate."""
import copy
import importlib
import json
import unittest
from pathlib import Path

class IndustrialDiaryTests(unittest.TestCase):
    def setUp(self):
        self.data=json.loads(Path(__file__).with_name('industrial-am-diary-evidence.json').read_text())

    def validate(self,data):
        return importlib.import_module('diary_evidence').validate_diary_evidence(data)

    def test_original_evidence_keeps_seven_operators_and_33_measurements(self):
        original=copy.deepcopy(self.data)
        self.validate(self.data)
        self.assertEqual(self.data,original)

    def test_rejects_operator_measurement_conflation(self):
        self.data['denominators']['operators']=33
        with self.assertRaises(ValueError):self.validate(self.data)

    def test_rejects_missing_facility(self):
        for replacement in [[],['<1','1','1']]:
            data=copy.deepcopy(self.data)
            data['weekly_work_time_percent']['prepare_start_print']=replacement
            with self.assertRaises(ValueError):self.validate(data)

    def test_rejects_numeric_values_or_inverted_daily_ranges(self):
        for value in [True,15,'15 (72–1)','101','15 (<1–101)']:
            data=copy.deepcopy(self.data)
            data['weekly_work_time_percent']['post_processing'][0]=value
            with self.assertRaises(ValueError):self.validate(data)

    def test_audit_tracks_diary_separately_from_prevalence(self):
        from completion_audit import generate
        audit=generate()
        self.assertEqual(audit['industrial_diary_evidence'],self.data)
        self.assertIn('industrial-am-diary-evidence.json',audit['input_sha256'])
        frequency=next(row for row in audit['requirements'] if row['id']=='frequency-duration')
        self.assertIn('7 operators',frequency['evidence'])
        self.assertIn('33 measurements',frequency['evidence'])
        self.assertEqual(len(audit['profile_prevalence_evidence']['sources']),15)
        self.assertFalse(audit['complete'])

if __name__=='__main__':unittest.main()
