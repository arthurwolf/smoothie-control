"""Compare saved evidence using small disposable records."""
from contextlib import redirect_stdout
import hashlib
from io import StringIO
import json
from pathlib import Path
import tempfile
import unittest

from authoring_drift import Inputs, differences, main


class InputComparison(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)

    def save(self, name, data, outcome='passed'):
        folder = self.root / name
        folder.mkdir()
        raw = json.dumps(data).encode()
        (folder / 'inputs.json').write_bytes(raw)
        summary = dict(input_sha256=hashlib.sha256(raw).hexdigest(), outcome=outcome)
        (folder / 'results.json').write_text(json.dumps(dict(summary=summary)))
        return folder

    def compare(self, first, second):
        buffer = StringIO()
        with redirect_stdout(buffer):
            result = main([str(first), '--against', str(second)])
        return result, [json.loads(line) for line in buffer.getvalue().splitlines()]

    def test_outcome_survives_matching_bytes(self):
        files = {'page.yaml': '2' * 64}
        code, rows = self.compare(self.save('a', files, 'failed'), self.save('b', files))
        self.assertEqual(code, 0)
        self.assertEqual(rows, [dict(type='summary', changed=0, before_files=1, after_files=1,
                                     before_outcome='failed', after_outcome='passed')])

    def test_count_only_change(self):
        first = self.save('a', {'README.md': 'a' * 64, 'home.yaml': 'b' * 64})
        second = self.save('b', {'README.md': 'c' * 64, 'home.yaml': 'b' * 64})
        code, rows = self.compare(first, second)
        self.assertEqual(code, 1)
        self.assertEqual(rows[0], dict(type='difference', path='README.md', change='modified',
                                       before='a' * 64, after='c' * 64))
        self.assertEqual(rows[1]['changed'], 1)

    def test_current_includes_deleted_top_level_inputs(self):
        (self.root / 'same').write_text('same')
        before = Inputs.current(self.root, ['same'])
        (self.root / 'same').touch()
        (self.root / 'other').write_text('new')
        after = Inputs.current(self.root, ['same', 'other'])
        self.assertEqual([x['change'] for x in differences(before, after)], ['added'])
        self.assertEqual([x['change'] for x in differences(after, before)], ['removed'])
        self.assertEqual(after.outcome, 'not-tested')

    def test_replaced_list_is_not_accepted(self):
        folder = self.save('a', {'home.yaml': 'd' * 64})
        (folder / 'inputs.json').write_text('{}')
        code, rows = self.compare(folder, folder)
        self.assertEqual(code, 2)
        self.assertIn('digest mismatch', rows[0]['error'])

    def test_reject_ambiguous_names_and_non_digests(self):
        for i, data in enumerate([{}, {'a': None}, {'a': '123'}, {'../x': '0' * 64},
                                  {'a//b': '0' * 64}, {'/file': '0' * 64}]):
            folder = self.save(str(i), data)
            with self.subTest(data=data), self.assertRaises(ValueError):
                Inputs.saved(folder)

    def test_reject_link_instead_of_a_receipt(self):
        folder = self.save('a', {'home.yaml': 'd' * 64})
        path = folder / 'results.json'
        path.rename(folder / 'other')
        path.symlink_to('other')
        with self.assertRaisesRegex(ValueError, 'regular'):
            Inputs.saved(folder)


if __name__ == '__main__':
    unittest.main()
