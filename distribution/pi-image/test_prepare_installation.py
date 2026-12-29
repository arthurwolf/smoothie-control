import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from prepare_installation import MARKER, provision


class CardTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.card = Path(work.name)
        self.config = self.card / 'config.ini'
        self.config.write_text('[general]\n')
        self.web = self.card / 'www'
        self.web.mkdir()
        self.marker = self.web / MARKER

    def test_exact_firmware_marker_and_no_overwrite(self):
        identifier = provision(self.card, self.card.stat())
        self.assertRegex(identifier, r'^[0-9a-f]{32}$')
        expected = f'sc-installation-v1:{identifier}\n'.encode()
        self.assertEqual(self.marker.read_bytes(), expected)
        with self.assertRaises(FileExistsError):
            provision(self.card, self.card.stat())
        self.assertEqual(self.marker.read_bytes(), expected)

    def test_card_changed_before_open(self):
        with self.assertRaises(OSError):
            provision(self.card, self.web.stat())
        self.assertFalse(self.marker.exists())

    def test_existing_partial_record(self):
        self.marker.write_bytes(b'sc-')
        with self.assertRaises(FileExistsError):
            provision(self.card, self.card.stat())
        self.assertEqual(self.marker.read_bytes(), b'sc-')

    def test_linked_marker(self):
        self.marker.symlink_to(self.config)
        with self.assertRaises(FileExistsError):
            provision(self.card, self.card.stat())
        self.assertEqual(self.config.read_text(), '[general]\n')

    def test_linked_web_root(self):
        self.web.rename(self.card / 'other')
        self.web.symlink_to(self.card / 'other')
        with self.assertRaises(OSError):
            provision(self.card, self.card.stat())
        self.assertFalse(self.marker.exists())

    def test_invalid_configuration(self):
        self.config.write_bytes(b'')
        with self.assertRaises(ValueError):
            provision(self.card, self.card.stat())
        self.assertFalse(self.marker.exists())

    def test_failed_flush(self):
        with patch('os.fsync', side_effect=OSError('full')), self.assertRaises(OSError):
            provision(self.card, self.card.stat())
        with self.assertRaises(FileExistsError):
            provision(self.card, self.card.stat())

    def test_replaced_directory(self):
        sync = os.fsync

        def replace(fd):
            sync(fd)
            if self.marker.exists() and not (self.card / 'old').exists():
                self.web.rename(self.card / 'old')
                self.web.mkdir()
        with patch('os.fsync', side_effect=replace), self.assertRaises(OSError):
            provision(self.card, self.card.stat())
        self.assertFalse(self.marker.exists())


if __name__ == '__main__':
    unittest.main()
