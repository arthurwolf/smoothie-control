"""Card overlays retain the firmware index, alignment and writable flags."""
import os
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

from firmware.tools.pack_emulated_content import OVERLAY_CAPACITY, pack, pack_to_file, unpack


class EmulatedContent(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH'])
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        (self.root / 'files').mkdir()

    def test_empty_directory_and_capacity(self):
        image = pack(self.root, ['files'], 48)
        self.assertEqual(len(image), 48)
        self.assertEqual(unpack(image), {'/files': (True, b'')})
        with self.assertRaisesRegex(SystemExit, 'overlay is 48 bytes, partition holds 47'):
            pack(self.root, ['files'], 47)

    def test_index_and_payload(self):
        for size in (0, 1, 15, 16, 17):
            (self.root / 'files' / str(size)).write_bytes(bytes(range(size)))
        image = pack(self.root, ['files'], 4096, {'files/16'})
        self.assertEqual(image[:8], b'SCROFS1\0')
        count, index_bytes = struct.unpack_from('<II', image, 8)
        self.assertEqual(count, 6)
        cursor = 16
        end = (cursor + index_bytes + 15) & ~15
        for name in ('', '0', '1', '15', '16', '17'):
            path = ('/files/' + name if name else '/files').encode()
            size = int(name or 0)
            expected = (int(not name), int(name == '16'), len(path), end if name else 0, size)
            self.assertEqual(struct.unpack_from('<BBHII', image, cursor), expected)
            self.assertEqual(image[cursor + 12:cursor + 12 + len(path)], path)
            cursor += 12 + len(path)
            self.assertEqual(image[end:end + size], bytes(range(size)))
            end += (size + 15) & ~15
        self.assertEqual(cursor, 16 + index_bytes)
        self.assertEqual(end, len(image))

    def test_rejects_links(self):
        (self.root / 'files/link').symlink_to('absent')
        with self.assertRaisesRegex(SystemExit, 'symlink not allowed'):
            pack(self.root, ['files'], 4096)

    def test_oversized_overlay_fails_before_reading_payloads(self):
        with (self.root / 'files/huge').open('wb') as file:
            file.truncate(1024 * 1024)
        unexpected = AssertionError('unexpected payload read')
        with patch('builtins.open', side_effect=unexpected), patch.object(Path, 'open', side_effect=unexpected):
            with self.assertRaisesRegex(SystemExit, 'overlay is 1048640 bytes, partition holds 1024'):
                pack(self.root, ['files'], 1024)

    def test_partition_capacity(self):
        table = Path(__file__).resolve().parents[2] / 'partitions/qemu-16mb.csv'
        row = next(line for line in table.read_text().splitlines() if line.startswith('content,'))
        self.assertEqual(OVERLAY_CAPACITY, int(row.split(',')[4], 0))

    def test_only_optional_members_move_to_the_host_on_overflow(self):
        for name, size in [('home.yaml', 128), ('big.yaml', 49), ('small.yaml', 12)]:
            (self.root / 'files' / name).write_bytes(bytes(range(size)))
        full = pack(self.root, ['files'], 4096)
        self.assertEqual(full, pack(self.root, ['files'], len(full), defer_subtrees=['files']))
        limit = len(full) - 48
        image = pack(self.root, ['files'], limit, defer_subtrees=['files'])
        self.assertEqual(len(image), len(full) - 64)
        self.assertEqual(unpack(image)['/files/home.yaml'][1], bytes(range(128)))
        self.assertEqual(unpack(image)['/files/small.yaml'][1], bytes(range(12)))
        offset = image.index(b'/files/big.yaml') - 12
        self.assertEqual(struct.unpack_from('<BBHII', image, offset), (0, 1, 15, 0, 0))
        with self.assertRaisesRegex(SystemExit, 'partition holds'):
            pack(self.root, ['files'], limit, defer_subtrees=['file'])
        with self.assertRaisesRegex(SystemExit, 'partition holds'):
            pack(self.root, ['files'], len(full) - 96, defer_subtrees=['files'])

    def test_streamed_overlay_matches_memory_image_and_handles_overlap(self):
        nested = self.root / 'files/nested'
        nested.mkdir()
        (nested / 'wide').write_bytes(bytes(range(256)) * 1025)
        (self.root / 'files/empty').touch()
        expected = pack(self.root, ['files'], OVERLAY_CAPACITY)
        output = self.root / 'image'
        paths = ['files/nested', 'files', 'files']
        self.assertEqual(pack_to_file(output, self.root, paths, OVERLAY_CAPACITY), len(expected))
        self.assertEqual(output.read_bytes(), expected)
        with self.assertRaisesRegex(SystemExit, 'missing subtree'):
            pack_to_file(output, self.root, ['files', 'files/missing'], OVERLAY_CAPACITY)
        self.assertEqual(output.read_bytes(), expected)

    def test_keeps_previous_image_after_source_changes(self):
        source = self.root / 'files/sample'
        source.write_bytes(b'old')
        output = self.root / 'image'
        output.write_bytes(b'previous image')
        from firmware.tools.content_tree import read_snapshot

        def replace_before_read(path, info, **kwargs):
            source.write_bytes(b'new and longer')
            return read_snapshot(path, info, **kwargs)

        with patch('firmware.tools.pack_emulated_content.read_snapshot', side_effect=replace_before_read):
            with self.assertRaisesRegex(ValueError, 'changed while reading'):
                pack_to_file(output, self.root, ['files'], 512)
        self.assertEqual(output.read_bytes(), b'previous image')
        self.assertEqual(sorted(p.name for p in self.root.iterdir()), ['files', 'image'])

    def test_keeps_local_reads_before_redundant_writable_payloads(self):
        (self.root / 'files/config').write_bytes(b'c' * 64)
        (self.root / 'files/slow').write_bytes(b's' * 128)
        full = pack(self.root, ['files'], 512, {'files/config'})
        image = pack(self.root, ['files'], len(full) - 64, {'files/config'}, defer_subtrees=['files'])
        self.assertEqual(unpack(image)['/files/slow'][1], b's' * 128)
        self.assertEqual(unpack(image)['/files/config'][1], b'')

    def test_rejects_special_files_and_linked_subtree(self):
        (self.root / 'link').symlink_to('files', target_is_directory=True)
        for directory in ('link', '../files', '/files'):
            with self.assertRaises(SystemExit):
                pack(self.root, [directory], 1024)
        os.mkfifo(self.root / 'files/pipe')
        with self.assertRaisesRegex(SystemExit, 'not a regular file'):
            pack(self.root, ['files'], 1024)
