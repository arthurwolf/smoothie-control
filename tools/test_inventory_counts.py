"""Count refresh fixtures confined to disposable directories."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from inventory_counts import Document, catalogue_counts, check_documents


class CountRefresh(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.catalogue = self.root / 'catalogue.json'
        self.page = self.root / 'README.md'
        self.original = b'{"interfaces":[{"id":"mill","screen_count" : 8,"note":"8"}]}\r\n'
        self.table = (b'| `mill` | 8 | Keep 8 |\r\n'
                      b'Inventory includes **8 family screens**, **3 forwarding files** '
                      b'and **4 shared screens**. Keep this line.\r\n')
        self.catalogue.write_bytes(self.original)
        self.page.write_bytes(self.table)

    def refresh(self, *, update=True):
        check_documents({'mill': 12}, 3, 5, update, root=self.root)

    def test_only_numbers_change(self):
        self.catalogue.chmod(0o640)
        self.refresh()
        self.assertEqual(self.catalogue.read_bytes(), self.original.replace(b': 8', b': 12'))
        self.assertEqual(self.catalogue.stat().st_mode & 0o777, 0o640)
        self.assertEqual(self.page.read_bytes(), self.table.replace(b'| 8 |', b'| 12 |')
                         .replace(b'8 family', b'12 family').replace(b'4 shared', b'5 shared'))
        with patch('inventory_counts.os.replace') as replace:
            self.refresh()
            replace.assert_not_called()

    def test_check_reports_both_stale_files_without_writing(self):
        with self.assertRaisesRegex(ValueError, 'catalogue.json, README.md'):
            self.refresh(update=False)
        self.assertEqual(self.catalogue.read_bytes(), self.original)
        self.assertEqual(self.page.read_bytes(), self.table)

    def test_malformed_summary_preserves_catalogue(self):
        self.page.write_bytes(self.table.replace(b'family screens', b'custom text'))
        with self.assertRaisesRegex(ValueError, 'inventory summary'):
            self.refresh()
        self.assertEqual(self.catalogue.read_bytes(), self.original)

    def test_duplicate_fields_and_ambiguous_counts(self):
        for extra in [b'"id":"other"', b'"metadata":{"screen_count":9}']:
            text = self.original.replace(b'"note":"8"', extra).decode()
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                catalogue_counts(text, {'mill': 9})

    def test_replaced_file_is_preserved(self):
        document = Document.read(self.page)
        self.page.write_bytes(b'Another edit')
        with self.assertRaises(ValueError):
            document.replace('Stale edit')
        self.assertEqual(self.page.read_bytes(), b'Another edit')
        self.assertFalse(list(self.root.glob('.inventory-*')))

    def test_linked_document_refused(self):
        elsewhere = self.root / 'elsewhere'
        self.page.rename(elsewhere)
        self.page.symlink_to(elsewhere)
        with self.assertRaisesRegex(ValueError, 'regular content file'):
            self.refresh()
        self.assertEqual(elsewhere.read_bytes(), self.table)
        self.assertEqual(self.catalogue.read_bytes(), self.original)

    def test_failed_replace_preserves_original(self):
        with patch('inventory_counts.os.replace', side_effect=OSError('busy')):
            with self.assertRaisesRegex(OSError, 'busy'):
                self.refresh()
        self.assertEqual(self.catalogue.read_bytes(), self.original)
        self.assertEqual(self.page.read_bytes(), self.table)
        self.assertFalse(list(self.root.glob('.inventory-*')))


if __name__ == '__main__':
    unittest.main()
