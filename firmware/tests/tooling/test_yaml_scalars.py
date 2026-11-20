"""The shared restricted-YAML scalar writer folds long text without changing what it decodes to."""
import sys
import unittest
from pathlib import Path
import yaml

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'examples'))
from yaml_scalars import FOLD_WIDTH, can_fold, folded_lines, scalar_lines  # noqa: E402


def decode(lines):
    """Parse `key: value` lines produced by scalar_lines with a full YAML parser."""
    return yaml.safe_load('\n'.join(lines))['key']


class YamlScalars(unittest.TestCase):
    LONG = ('machine.connection_state == "connected" && machine.capabilities.set_output == true && '
            '(machine.interface_profile.fan_output ?? "") != ""')

    def test_long_text_folds_and_decodes_to_the_original(self):
        lines = scalar_lines('key: ', self.LONG, 2)
        self.assertEqual(lines[0], 'key: >-')
        self.assertTrue(all(len(row) <= FOLD_WIDTH for row in lines))
        self.assertEqual(decode(lines), self.LONG)

    def test_nested_sequence_items_decode_inside_a_list(self):
        lines = ['key:'] + scalar_lines('  - ', self.LONG, 4)
        self.assertEqual(yaml.safe_load('\n'.join(lines))['key'], [self.LONG])

    def test_short_text_stays_a_quoted_scalar(self):
        self.assertEqual(scalar_lines('key: ', 'short', 2), ['key: "short"'])
        self.assertEqual(scalar_lines('key: ', 12, 2), ['key: 12'])
        self.assertEqual(scalar_lines('key: ', None, 2), ['key: null'])

    def test_text_that_cannot_fold_exactly_stays_quoted(self):
        filler = 'word ' * 20
        for text in (filler + '\nnext line', 'tab\t' + filler, filler.strip() + '  doubled', ' ' + filler.strip(), filler.strip() + ' ',
                     'x' * 200, 'nbsp ' + filler):
            self.assertFalse(can_fold(text), repr(text))
            self.assertIsNone(folded_lines(text, 2))
            self.assertEqual(decode(scalar_lines('key: ', text, 2)), text)

    def test_deep_indentation_keeps_a_minimum_text_width(self):
        rows = folded_lines(self.LONG, 70)
        self.assertEqual(' '.join(row.strip() for row in rows), self.LONG)


if __name__ == '__main__':
    unittest.main()
