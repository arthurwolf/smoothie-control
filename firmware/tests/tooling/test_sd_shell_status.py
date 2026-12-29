import sys
import unittest
from pathlib import Path
from unittest.mock import Mock

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from sd_shell_client import Shell, run


class FirmwareStatusTests(unittest.TestCase):
    def test_lost_status_reply_is_retried_without_repeating_update(self):
        client = Mock()
        client.pending = bytearray(b'stale')
        client.request.side_effect = [TimeoutError(), 'ready reboot_pending fw_state=5 can_reboot=1']
        self.assertEqual(Shell(client).req('ota-status'), 'ready reboot_pending fw_state=5 can_reboot=1')
        self.assertEqual([call.args[0] for call in client.request.call_args_list], ['fs ota-status'] * 2)
        self.assertEqual(client.pending, bytearray())

    def test_lost_update_reply_is_never_retried(self):
        client = Mock()
        client.request.side_effect = TimeoutError()
        with self.assertRaises(TimeoutError):
            Shell(client).req('ota /update.bin digest')
        client.request.assert_called_once()


class FileTransferTests(unittest.TestCase):
    def setUp(self):
        import os
        import tempfile
        self.directory = tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH'])
        self.addCleanup(self.directory.cleanup)
        self.file = Path(self.directory.name) / 'data'
        self.file.write_bytes(b'old')
        self.client = Mock(request_id=999999)
        self.shell = Shell(self.client)

    def test_large_read_and_exact_tail(self):
        self.client.request.side_effect = ['f 1153 0', '1152 ' + 'YWFh' * 384, '1 Yg==', 'f 1153 0']
        self.assertEqual(self.shell.get('/f', self.file), 1153)
        self.assertEqual(self.file.read_bytes(), b'a' * 1152 + b'b')
        self.assertEqual([c.args[0] for c in self.client.request.call_args_list],
                         ['fs stat /f', 'fs cat /f 0 1152', 'fs cat /f 1152 1', 'fs stat /f'])

    def test_old_firmware_falls_back_only_on_read_size_rejection(self):
        self.client.request.side_effect = ['f 181 0', RuntimeError('syntax'), '180 ' + 'YWFh' * 60, '1 Yg==', 'f 181 0']
        self.shell.get('/f', self.file)
        self.assertEqual(self.file.read_bytes(), b'a' * 180 + b'b')
        self.assertEqual(self.shell.read_limit, 180)

    def test_file_changed_between_chunks_keeps_previous_download(self):
        self.client.request.side_effect = ['f 1153 0', '1152 ' + 'YWFh' * 384, '1 Yg==', 'f 1153 1']
        with self.assertRaisesRegex(RuntimeError, 'changed'):
            self.shell.get('/f', self.file)
        self.assertEqual(self.file.read_bytes(), b'old')
        self.assertEqual(list(self.file.parent.iterdir()), [self.file])

    def test_push_refuses_bad_member_before_making_a_directory(self):
        for name in ('bad name', 'DATA', 'link'):
            with self.subTest(name=name):
                other = self.file.with_name(name)
                if name == 'link':
                    other.symlink_to(self.file)
                else:
                    other.write_bytes(b'bad')
                with self.assertRaises(ValueError):
                    self.shell.push(self.file.parent, '/card')
                self.client.request.assert_not_called()
                other.unlink()

    def test_list_preserves_spaces_and_cursor_like_names(self):
        self.client.request.side_effect = ['total=2 next=1 part one:f:123:0;', 'total=2 next=20:d:0:1;']
        lines = []
        self.shell.ls('/', out=lines.append)
        self.assertEqual([line.split(maxsplit=2)[-1] for line in lines], ['part one', 'next=20/'])

    def test_cat_preserves_text_across_chunk_boundaries(self):
        import contextlib
        import io
        self.shell.read_chunks = Mock(return_value=iter([b'a\xc3', b'\xa9b']))
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            run(self.shell, ['cat', '/data'])
        self.assertEqual(output.getvalue(), 'aéb\n')

    def test_bad_reply_preserves_destination_and_removes_temporary(self):
        for bad in ['0 ', '1 YQ==!', '2 YQ==', '3 YWFh', ConnectionError()]:
            with self.subTest(reply=bad):
                self.client.request.side_effect = ['f 2 0', '1 YQ==', bad]
                with self.assertRaises((RuntimeError, ConnectionError)):
                    self.shell.get('/f', self.file)
                self.assertEqual(self.file.read_bytes(), b'old')
                self.assertEqual(list(self.file.parent.iterdir()), [self.file])

    def test_directory_is_not_an_empty_file(self):
        self.client.request.return_value = 'd 0 0'
        with self.assertRaises(RuntimeError):
            self.shell.get('/folder', self.file)
        self.assertEqual(self.file.read_bytes(), b'old')

    def test_directory_pages_reject_skipped_entries_and_changed_totals(self):
        for replies in (['total=2 a:f:1:0;'], ['total=3 next=2 a:f:1:0;'],
                        ['total=1 bad:f:1:0'], ['total=1 bad:x:1:0;'],
                        ['total=2 next=1 a:f:1:0;', 'total=1 ']):
            with self.subTest(replies=replies):
                self.client.request.side_effect = replies
                lines = []
                with self.assertRaises(RuntimeError):
                    self.shell.ls('/', out=lines.append)
                self.assertEqual(len(lines), len(replies) - 1)

    def test_bad_list_cursor_stops(self):
        self.client.request.return_value = 'total=1 next=0 '
        with self.assertRaises(RuntimeError):
            self.shell.ls('/')
        self.client.request.assert_called_once()

    def test_checked_upload_header_and_final_verification(self):
        self.file.write_bytes(b'abc')
        self.client.request.side_effect = [RuntimeError('missing'), '3', '', 'crc=352441c2 size=3']
        self.assertEqual(self.shell.put(self.file, '/f'), 'sent')
        self.assertEqual([c.args[0] for c in self.client.request.call_args_list],
                         ['fs crc /f', 'fs put /f 0 @3:891568578 YWJj', 'fs close', 'fs crc /f'])

    def test_empty_file_has_an_explicit_payload(self):
        self.file.write_bytes(b'')
        self.client.request.side_effect = [RuntimeError('missing'), '0', '', 'crc=00000000 size=0']
        self.assertEqual(self.shell.put(self.file, '/f'), 'sent')
        self.assertEqual(self.client.request.call_args_list[1].args[0], 'fs put /f 0 @0:0 -')

    def test_legacy_upload_keeps_verified_snapshot(self):
        self.file.write_bytes(b'abc')
        self.client.request.side_effect = [RuntimeError('missing'), RuntimeError('syntax'), '3', '', 'crc=352441c2 size=3']
        self.assertEqual(self.shell.put(self.file, '/f'), 'sent')
        self.assertEqual(self.client.request.call_args_list[2].args[0], 'fs put /f 0 YWJj')

    def test_unreadable_destination_never_triggers_replacement(self):
        for failure in [RuntimeError('read'), 'bad reply']:
            self.client.request.reset_mock()
            self.client.request.side_effect = [failure]
            with self.assertRaises(RuntimeError):
                self.shell.put(self.file, '/f')
            self.client.request.assert_called_once_with('fs crc /f')
