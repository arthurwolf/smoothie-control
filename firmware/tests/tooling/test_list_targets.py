"""The compiled-pack target list (plan Task 3.4) stays in step with the board profiles."""
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'firmware/tools'))
import list_targets


class ListTargets(unittest.TestCase):
    def test_targets_file_is_up_to_date(self):
        self.assertEqual(list_targets.main(['--check']), 0, 'run firmware/tools/list_targets.py --write')

    def test_supported_s3_boards(self):
        found = list_targets.targets(list_targets.PROFILES.read_text())
        self.assertEqual(found['round-360'][0], 'waveshare-original-touch-185')
        self.assertEqual(found['rect-800x480'], ['elecrow-crowpanel-advance-50'])
        self.assertEqual(found['rect-172x640'], ['waveshare-349-bar'])
        self.assertEqual(found['rect-600x450'], ['waveshare-241-amoled'])
        self.assertNotIn('rect-480x480', found)  # ESP32-C6 board excluded (project rule 2026-11-07)

    def test_branch_defaults(self):
        text = ('BoardProfile selected_profile() {\n    BoardProfile p;\n#if CONFIG_SC_BOARD_A\n    p.id = "a";\n'
                '#elif CONFIG_SC_BOARD_B\n    p.id = "b";\n    p.width = 320; p.height = 240; p.round_panel = false;\n#endif\n    return p;\n}\n')
        self.assertEqual(list_targets.targets(text), {'round-360': ['a'], 'rect-320x240': ['b']})

    def test_nested_option_is_a_variant_not_the_base(self):
        # The emulator's short-rectangle option must not change the default emulated board's target.
        text = ('BoardProfile selected_profile() {\n    BoardProfile p;\n#if CONFIG_SC_BOARD_A\n    p.id = "a";\n'
                '#elif CONFIG_SC_BOARD_EMU\n    p.id = "emu-360";\n#if CONFIG_SHORT\n    p.id = "emu-short";\n'
                '    p.width = 640;\n    p.height = 172;\n    p.round_panel = false;\n#endif\n    p.complete = true;\n'
                '#endif\n    return p;\n}\n')
        self.assertEqual(list_targets.targets(text), {'round-360': ['a', 'emu-360']})
        self.assertEqual(list_targets.target_for_config(text, 'EMU'), 'round-360')
        self.assertEqual(list_targets.target_for_config(text, 'EMU', ['CONFIG_SHORT']), 'rect-640x172')
        self.assertEqual(list_targets.target_for_config(text, 'A', ['CONFIG_SHORT']), 'round-360')
        real = list_targets.PROFILES.read_text()
        self.assertEqual(list_targets.target_for_config(real, 'EMULATED'), 'round-360')
        self.assertIn('qemu-virtual-360', list_targets.targets(real)['round-360'])


if __name__ == '__main__':
    unittest.main()
