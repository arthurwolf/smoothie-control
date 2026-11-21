"""Target manifests (docs/plan/2026-11-21-targets-manifest-and-raspberry-pi.md, step 1)."""
import copy
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'tools/targets'))
import capabilities
import targets
import yaml
from jsonschema import Draft202012Validator


class Targets(unittest.TestCase):
    def test_manifests_valid_and_table_current(self):
        self.assertEqual(targets.main(['--check']), 0, 'run tools/targets/targets.py --write')

    def test_capability_views_are_current(self):
        self.assertEqual(capabilities.main(['--check']), 0, 'run tools/targets/capabilities.py')

    def test_expected_targets_exist(self):
        ids = {m['id'] for _p, m in targets.load()[0]}
        for expected in ('browser', 'electron-linux', 'pi', 'esp32-s3-waveshare-original-touch-185'):
            self.assertIn(expected, ids)

    def test_geometry_is_rejected_anywhere(self):
        self.assertEqual(targets.geometry_errors({'a': {'b': [{'width': 1}]}}), ['a.b[0].width'])
        self.assertEqual(targets.geometry_errors({'build': {'route': 'ni-build'}}), [])

    def test_schema_rejects_unknown_key_and_bad_status(self):
        validator = Draft202012Validator(__import__('json').loads(targets.SCHEMA.read_text()))
        good = yaml.safe_load((ROOT / 'targets/pi.yaml').read_text())
        self.assertEqual(list(validator.iter_errors(good)), [])
        extra = copy.deepcopy(good); extra['width'] = 800
        self.assertTrue(list(validator.iter_errors(extra)))
        bad = copy.deepcopy(good); bad['capabilities']['http'] = 'yes'
        self.assertTrue(list(validator.iter_errors(bad)))

    def test_board_without_manifest_is_reported(self):
        text = 'BoardProfile selected_profile() {\n    BoardProfile p;\n#if CONFIG_SC_BOARD_A\n    p.id = "zzz";\n#endif\n    return p;\n}\n'
        self.assertEqual(targets.esp32_board_ids(text), {'zzz'})


if __name__ == '__main__':
    unittest.main()
