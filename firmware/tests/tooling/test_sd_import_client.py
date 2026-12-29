import unittest
import base64
import importlib.util
import hashlib
import json
from pathlib import Path
import tempfile
import os
import io
import contextlib
from unittest import mock
from firmware.tests.tooling.test_shared_screen_staging import framed_font

MODULE = Path(__file__).resolve().parents[2] / 'tools/sd_import_client.py'
if MODULE.exists():
    spec = importlib.util.spec_from_file_location('sd_import_client', MODULE)
    client = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(client)
else:
    client = None


def interface_dir(root, folder='cnc', home=b'a' * 145):
    root.mkdir(parents=True, exist_ok=True)
    (root / 'package.yaml').write_bytes(b'schema_version: "0.1"\npackage_id: p\npackage_version: "1"\nentry_screen: home.yaml\n')
    (root / 'interface.yaml').write_bytes(f'schema_version: "0.1"\nid: {folder}\ntitle: T\n'.encode())
    (root / 'home.yaml').write_bytes(home)
    return root


class ScriptedLink:
    def __init__(self, expected):
        self.expected = list(expected)
        self.seen = []

    def request(self, command, deadline=None):
        self.seen.append(command)
        if not self.expected:
            raise AssertionError('unexpected command')
        wanted, response = self.expected.pop(0)
        if command != wanted:
            raise AssertionError(f'expected {wanted!r}, received {command!r}')
        if isinstance(response, BaseException):
            raise response
        return response


class SerialImportClientTest(unittest.TestCase):
    def setUp(self):
        self.assertIsNotNone(client, 'SD import client must provide a bounded upload session')

    def test_session_state_is_read_only_and_preserves_active_identity(self):
        link = ScriptedLink([('sd-import state', 'last=12 active=19')])
        session = client.UploadSession(link, 20, poll_delay=0)
        self.assertEqual(session.state(), (12, 19))
        self.assertEqual(session.sequence, 0)
        self.assertEqual(link.seen, ['sd-import state'])

    def test_session_state_rejects_malformed_or_out_of_range_values(self):
        for response in ('last=1', 'last=-1 active=0', 'last=1 active=18446744073709551616',
                         'last=1 active=0 extra=1', 'last=1 active=1'):
            with self.subTest(response=response):
                session = client.UploadSession(ScriptedLink([('sd-import state', response)]), 2)
                with self.assertRaises(ValueError):
                    session.state()

    def test_pending_operation_waits_for_terminal_result_and_acknowledges(self):
        link = ScriptedLink([
            ('sd-import enable', 'enabled'),
            ('sd-import begin 42 1 demo 3', 'pending'),
            ('sd-import status 42 1', 'pending'),
            ('sd-import status 42 1', 'complete result=ok'),
            ('sd-import ack 42 1', 'acknowledged'),
        ])
        session = client.UploadSession(link, 42, poll_delay=0)
        session.enable()
        session.mutate('begin', 'demo', '3')
        self.assertEqual(session.sequence, 1)
        self.assertEqual(link.expected, [])

    def test_ready_retained_result_does_not_wait_before_first_status(self):
        link = ScriptedLink([('sd-import begin 42 1 demo 3', 'pending'),
                             ('sd-import status 42 1', 'complete result=ok'),
                             ('sd-import ack 42 1', 'acknowledged')])
        session = client.UploadSession(link, 42)
        with mock.patch.object(client.time, 'sleep', side_effect=AssertionError('status was ready without a delay')):
            session.mutate('begin', 'demo', '3')
        self.assertEqual(link.expected, [])
        self.assertFalse(session.unknown)

    def test_repeated_pending_status_waits_only_between_status_requests(self):
        link = ScriptedLink([('sd-import begin 42 1 demo 3', 'pending'),
                             ('sd-import status 42 1', 'pending'),
                             ('sd-import status 42 1', 'complete result=ok'),
                             ('sd-import ack 42 1', 'acknowledged')])
        session = client.UploadSession(link, 42)
        with mock.patch.object(client.time, 'sleep') as delay:
            session.mutate('begin', 'demo', '3')
        delay.assert_called_once_with(0.05)
        self.assertEqual(link.expected, [])
        self.assertFalse(session.unknown)

    def test_lost_admission_is_unknown_and_never_replayed(self):
        link = ScriptedLink([
            ('sd-import begin 42 1 demo 3', TimeoutError('lost reply')),
        ])
        session = client.UploadSession(link, 42, poll_delay=0)
        with self.assertRaises(client.UploadOutcomeUnknown):
            session.mutate('begin', 'demo', '3')
        with self.assertRaises(client.UploadOutcomeUnknown):
            session.mutate('abort')
        self.assertEqual(link.seen, ['sd-import begin 42 1 demo 3'])

    def test_terminal_error_is_acknowledged_then_returned(self):
        link = ScriptedLink([
            ('sd-import begin 42 1 demo 3', 'complete result=content_update_busy'),
            ('sd-import ack 42 1', 'acknowledged'),
        ])
        session = client.UploadSession(link, 42, poll_delay=0)
        with self.assertRaises(client.UploadRejected) as failure:
            session.mutate('begin', 'demo', '3')
        self.assertEqual(failure.exception.code, 'content_update_busy')
        self.assertEqual(link.expected, [])

    def test_lost_status_or_acknowledgement_stops_future_mutations(self):
        for failure_point in ('status', 'ack'):
            with self.subTest(failure_point=failure_point):
                responses = [('sd-import begin 42 1 demo 3', 'pending')]
                if failure_point == 'status':
                    responses.append(('sd-import status 42 1', TimeoutError('lost status')))
                else:
                    responses.extend([('sd-import status 42 1', 'complete result=ok'),
                                      ('sd-import ack 42 1', TimeoutError('lost acknowledgement'))])
                link = ScriptedLink(responses)
                session = client.UploadSession(link, 42, poll_delay=0)
                with self.assertRaises(client.UploadOutcomeUnknown):
                    session.mutate('begin', 'demo', '3')
                with self.assertRaises(client.UploadOutcomeUnknown):
                    session.mutate('abort')
                self.assertEqual(link.expected, [])

    def test_lost_status_can_be_resolved_without_resubmitting_mutation(self):
        link = ScriptedLink([
            ('sd-import begin 42 1 demo 3', 'pending'),
            ('sd-import status 42 1', TimeoutError('lost status')),
            ('sd-import status 42 1', 'complete result=ok'),
            ('sd-import ack 42 1', 'acknowledged'),
            ('sd-import abort 42 2', 'complete result=ok'),
            ('sd-import ack 42 2', 'acknowledged'),
        ])
        session = client.UploadSession(link, 42, poll_delay=0)
        with self.assertRaises(client.UploadOutcomeUnknown):
            session.mutate('begin', 'demo', '3')
        session.resolve_unknown()
        session.mutate('abort')
        self.assertEqual(link.expected, [])

    def test_unavailable_result_after_lost_acknowledgement_remains_unknown(self):
        link = ScriptedLink([
            ('sd-import begin 42 1 demo 3', 'complete result=ok'),
            ('sd-import ack 42 1', TimeoutError('lost acknowledgement')),
            ('sd-import status 42 1', RuntimeError('unknown operation')),
        ])
        session = client.UploadSession(link, 42, poll_delay=0)
        with self.assertRaises(client.UploadOutcomeUnknown):
            session.mutate('begin', 'demo', '3')
        with self.assertRaises(client.UploadOutcomeUnknown):
            session.resolve_unknown()
        with self.assertRaises(client.UploadOutcomeUnknown):
            session.mutate('abort')
        self.assertEqual(link.expected, [])

    def test_upload_folder_sends_every_file_then_publishes(self):
        with tempfile.TemporaryDirectory() as directory:
            root = interface_dir(Path(directory) / 'cnc')
            (root / 'screens').mkdir(); (root / 'screens' / 'jog.yaml').write_bytes(b'id: jog\n')
            (root / '.hidden').write_bytes(b'skip')
            class Recorder:
                def __init__(self): self.commands = []
                def mutate(self, *args): self.commands.append(args)
            recorder = Recorder()
            folder, members, total = client.prepare_folder('cnc', root)
            self.assertEqual(sorted(members), ['home.yaml', 'interface.yaml', 'package.yaml', 'screens/jog.yaml'])
            self.assertEqual(client.upload_folder(recorder, 'cnc', root), 'cnc')
            self.assertEqual(recorder.commands[0], ('begin', 'cnc', str(total)))
            self.assertEqual(recorder.commands[-1], ('publish',))
            chunks = [command for command in recorder.commands if command[0] == 'chunk']
            self.assertTrue(all(len(bytes.fromhex(command[3])) <= 72 for command in chunks))
            self.assertTrue(any(command[1:3] == ('144', '1') and command[3] == '61' for command in chunks))

    def test_folder_is_checked_before_anything_is_sent(self):
        with tempfile.TemporaryDirectory() as directory:
            root = interface_dir(Path(directory) / 'cnc')
            class Recorder:
                def __init__(self): self.commands = []
                def mutate(self, *args): self.commands.append(args)
            for name in ('Cnc', '2cnc', '../cnc', 'a' * 49, ''):
                with self.subTest(name=name), self.assertRaises(ValueError):
                    client.upload_folder(Recorder(), name, root)
            (root / 'interface.yaml').unlink()
            recorder = Recorder()
            with self.assertRaises(ValueError):
                client.upload_folder(recorder, 'cnc', root)
            self.assertEqual(recorder.commands, [])
            # The shared library needs no metadata files.
            shared = Path(directory) / 'shared'; shared.mkdir(); (shared / 'a.yaml').write_bytes(b'id: a\n')
            self.assertEqual(client.prepare_folder('shared', shared)[1], {'a.yaml': b'id: a\n'})
            (shared / 'link.yaml').symlink_to(shared / 'a.yaml')
            with self.assertRaises(ValueError):
                client.prepare_folder('shared', shared)

    def test_preflight_rejects_excess_before_reading_any_file(self):
        with tempfile.TemporaryDirectory() as directory:
            root = interface_dir(Path(directory) / 'cnc')
            with mock.patch.object(client._staging.content_tree, 'read_snapshot', side_effect=AssertionError('premature read')):
                for limit in ('MAX_FOLDER_FILES', 'MAX_FOLDER_BYTES'):
                    with mock.patch.object(client, limit, 2), self.assertRaisesRegex(ValueError, 'exceeds'):
                        client.prepare_folder('cnc', root)
                (root / 'HOME.yaml').write_bytes(b'different')
                if not (root / 'HOME.yaml').samefile(root / 'home.yaml'):
                    with self.assertRaisesRegex(ValueError, 'case collision'):
                        client.prepare_folder('cnc', root)

    def test_snapshots_share_identical_bytes_and_keep_member_order(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'a').mkdir()
            (root / 'a.yaml').write_bytes(b'x' * 1024)
            (root / 'a' / 'z').write_bytes(b'x' * 1024)
            (root / '.ignored').mkdir()
            (root / '.ignored' / 'link').symlink_to(root)
            pool = {}
            _, members, total = client.prepare_folder('shared', root, pool=pool)
            self.assertEqual(list(members), ['a/z', 'a.yaml'])
            self.assertIs(members['a/z'], members['a.yaml'])
            self.assertEqual(total, 2048)
            (root / 'a.yaml').write_bytes(b'replacement')
            _, updated, _ = client.prepare_folder('shared', root, pool=pool)
            self.assertIs(updated['a/z'], members['a/z'])
            self.assertEqual(updated['a.yaml'], b'replacement')
            self.assertEqual(members['a.yaml'], b'x' * 1024)

    def test_replaced_member_is_rejected_after_inventory(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'a'
            path.write_bytes(b'old')
            info = path.stat()
            other = path.with_name('b')
            other.write_bytes(b'new')
            other.replace(path)
            with self.assertRaisesRegex(ValueError, 'changed'):
                client._staging.content_tree.read_snapshot(path, info)

    def test_upload_can_use_smaller_frames_without_changing_file_bytes(self):
        with tempfile.TemporaryDirectory() as directory:
            root = interface_dir(Path(directory) / 'cnc', home=b'a' * 70)
            class Receiver:
                def __init__(self): self.path = b''; self.files = {}
                def mutate(self, op, *args):
                    if op == 'path-begin': self.path = b''
                    elif op == 'path-fragment': self.path += bytes.fromhex(args[1])
                    elif op == 'chunk':
                        name = self.path.decode()
                        data = self.files.setdefault(name, bytearray())
                        if len(data) != int(args[0]): raise AssertionError('wrong chunk offset')
                        if args[2] != '-': data.extend(bytes.fromhex(args[2]))
                        if args[2] != '-' and len(bytes.fromhex(args[2])) > 32: raise AssertionError('oversized frame')
            receiver = Receiver()
            client.upload_folder(receiver, 'cnc', root, chunk_size=32)
            self.assertEqual(receiver.files['home.yaml'], b'a' * 70)
            self.assertEqual(receiver.files['package.yaml'], (root / 'package.yaml').read_bytes())
            for size in (0, 73, True):
                with self.subTest(size=size), self.assertRaises(ValueError):
                    client.upload_folder(Receiver(), 'cnc', root, chunk_size=size)

    def test_failed_folder_upload_reports_the_folder(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = interface_dir(Path(directory) / 'cnc', home=b'abc')
            for failure_type, code in ((client.UploadOutcomeUnknown, None), (client.UploadRejected, 'storage_io_error')):
                for failed_operation in ('begin', 'chunk'):
                    class Failing:
                        def mutate(self, operation, *args):
                            if operation == failed_operation:
                                raise failure_type('lost reply' if code is None else code)
                    with self.subTest(failure=failure_type.__name__, operation=failed_operation):
                        with self.assertRaises(failure_type) as failure:
                            client.upload_folder(Failing(), 'cnc', root)
                        self.assertEqual(failure.exception.folder, 'cnc')
                        self.assertIn('cnc', str(failure.exception))
                        if code: self.assertEqual(failure.exception.code, code)

    def test_font_is_validated_before_bounded_upload(self):
        class Recorder:
            def __init__(self): self.commands = []
            def mutate(self, *args): self.commands.append(args)
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            font = Path(directory) / 'montserrat-12.bin'
            data = framed_font(12)
            font.write_bytes(data)
            recorder = Recorder()
            result = client.upload_font(recorder, font, 12, staging_id='a'*32)
            self.assertEqual(result, {'sha256': hashlib.sha256(data).hexdigest(), 'restart_required': True})
            self.assertEqual(recorder.commands[0], ('font-begin', '12', str(len(data)), hashlib.sha256(data).hexdigest(), 'a'*32))
            self.assertEqual(recorder.commands[-1], ('publish',))
            chunks = recorder.commands[1:-1]
            self.assertTrue(all(command[0]=='font-chunk' and len(bytes.fromhex(command[2]))<=72 for command in chunks))
            self.assertEqual(b''.join(bytes.fromhex(command[2]) for command in chunks), data)
            self.assertEqual([int(command[1]) for command in chunks], list(range(0, len(data), 72)))
            font.write_bytes(b'invalid')
            rejected = Recorder()
            with self.assertRaises(ValueError): client.upload_font(rejected, font, 12, staging_id='b'*32)
            self.assertEqual(rejected.commands, [])

    def test_font_commands_use_the_same_unknown_outcome_rules(self):
        link = ScriptedLink([('sd-import font-chunk 42 1 0 6162', TimeoutError('lost reply'))])
        session = client.UploadSession(link,42,poll_delay=0)
        with self.assertRaises(client.UploadOutcomeUnknown): session.mutate('font-chunk','0','6162')
        with self.assertRaises(client.UploadOutcomeUnknown): session.mutate('abort')
        self.assertEqual(link.seen, ['sd-import font-chunk 42 1 0 6162'])

    def test_unknown_font_upload_reports_its_staging_identity(self):
        class LostReply:
            def mutate(self, *args):
                raise client.UploadOutcomeUnknown('lost reply')
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            font = Path(directory) / 'montserrat-12.bin'
            font.write_bytes(framed_font(12))
            with self.assertRaises(client.UploadOutcomeUnknown) as failure:
                client.upload_font(LostReply(), font, 12, staging_id='c' * 32)
            self.assertEqual(failure.exception.staging_id, 'c' * 32)
            self.assertIn('c' * 32, str(failure.exception))

    def test_rejected_font_upload_reports_its_staging_identity(self):
        class Rejected:
            def mutate(self, *args):
                raise client.UploadRejected('storage_io_error')
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            font = Path(directory) / 'montserrat-12.bin'
            font.write_bytes(framed_font(12))
            with self.assertRaises(client.UploadRejected) as failure:
                client.upload_font(Rejected(), font, 12, staging_id='d' * 32)
            self.assertEqual(failure.exception.code, 'storage_io_error')
            self.assertEqual(failure.exception.staging_id, 'd' * 32)
            self.assertIn('d' * 32, str(failure.exception))


class ImportCommandTest(unittest.TestCase):
    def invoke(self, arguments, link, before_connect=None):
        self.assertTrue(hasattr(client, 'main'), 'SD provisioning needs an executable command')
        output = io.StringIO()
        opened = []
        def connect(port, timeout, *, baudrate=115200):
            opened.append((port, timeout, baudrate))
            if before_connect: before_connect()
            return link
        with contextlib.redirect_stdout(output):
            code = client.main(['--port', '/dev/serial/by-id/test-panel', *arguments], connector=connect)
        return code, [json.loads(line) for line in output.getvalue().splitlines()], opened

    def test_baud_selection_reaches_transport_and_defaults_to_115200(self):
        for options, baudrate in (([], 115200), (['--baud', '460800'], 460800)):
            with self.subTest(baudrate=baudrate):
                link = ScriptedLink([('hello', 'protocol=SCDBG1'), ('sd-import enable', 'enabled'),
                                     ('sd-import state', 'last=12 active=0')])
                link.close = lambda: None
                code, output, opened = self.invoke([*options, 'state'], link)
                self.assertEqual(code, 0)
                self.assertEqual(opened, [('/dev/serial/by-id/test-panel', 60, baudrate)])
                self.assertEqual(link.expected, [])

    def test_unsupported_baud_is_rejected_before_connection(self):
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as failure:
            self.invoke(['--baud', '230400', 'state'], None)
        self.assertEqual(failure.exception.code, 2)

    def test_status_reads_retained_operation_without_acknowledging_or_replaying(self):
        link = ScriptedLink([('hello', 'protocol=SCDBG1'), ('sd-import enable', 'enabled'),
                             ('sd-import status 42 7', 'complete result=ok')])
        link.close = lambda: None
        code, output, opened = self.invoke(['status', '--transfer', '42', '--sequence', '7'], link)
        self.assertEqual(code, 0)
        self.assertEqual(output[-1]['reply'], 'complete result=ok')
        self.assertEqual(link.expected, [])

    def test_upload_refuses_active_transfer_without_writing_to_device(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = Path(directory)
            fonts = root / 'fonts'; fonts.mkdir()
            for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
                (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
            link = ScriptedLink([('hello', 'protocol=SCDBG1'), ('sd-import enable', 'enabled'),
                                 ('sd-import state', 'last=12 active=19')])
            link.close = lambda: None
            code, output, opened = self.invoke(['upload', '--fonts', str(fonts), '--transfer-base', '20',
                                                '--journal', str(root / 'upload.jsonl')], link)
            self.assertEqual(code, 2)
            self.assertEqual(output[-1]['code'], 'active_transfer')
            self.assertEqual(link.expected, [])

    def test_upload_validates_every_font_before_opening_serial(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = Path(directory); fonts = root / 'fonts'; fonts.mkdir()
            for size in (12, 14, 16, 18, 20, 22, 24, 28):
                (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
            code, output, opened = self.invoke(['upload', '--fonts', str(fonts), '--transfer-base', '20',
                                                '--journal', str(root / 'upload.jsonl')], None)
            self.assertEqual(code, 2)
            self.assertEqual(opened, [])
            self.assertFalse((root / 'upload.jsonl').exists())

    def test_unknown_upload_keeps_exact_journal_identity_and_never_aborts(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = Path(directory); package = interface_dir(root / 'cnc', home=b'abc')
            total = client.prepare_folder('cnc', package)[2]
            journal = root / 'upload.jsonl'
            class LostBegin(ScriptedLink):
                def request(self, command, deadline=None):
                    if command.startswith('sd-import begin'):
                        records = [json.loads(line) for line in journal.read_text().splitlines()]
                        assert records[-1]['type'] == 'intent'
                        assert records[-1]['transfer'] == 42 and records[-1]['sequence'] == 1
                    return super().request(command, deadline)
            link = LostBegin([('hello', 'protocol=SCDBG1'), ('sd-import enable', 'enabled'),
                              ('sd-import state', 'last=0 active=0'),
                              (f'sd-import begin 42 1 cnc {total}', TimeoutError('lost reply'))])
            link.close = lambda: None
            code, output, opened = self.invoke(['upload', '--folder', f'cnc={package}', '--transfer-base', '42',
                                                '--journal', str(journal)], link)
            self.assertEqual(code, 3)
            self.assertEqual(output[-1]['transfer'], 42)
            self.assertEqual(output[-1]['sequence'], 1)
            self.assertEqual(output[-1]['folder'], 'cnc')
            self.assertEqual(link.expected, [])
            self.assertEqual(json.loads(journal.read_text().splitlines()[-1])['type'], 'unknown')

    def test_negotiated_folder_encoding_at_serial_limits(self):
        class Receiver:
            def __init__(self):
                self.data = bytearray()
                self.path = bytearray()
                self.lengths = []

            def close(self):
                pass

            def request(self, command, deadline=None):
                if command == 'hello': return '1 input=0 folder_b64=108'
                if command == 'sd-import enable': return 'enabled'
                if command == 'sd-import state': return 'last=0 active=0'
                assert len(f'{2**64 - 1} {command}') <= 256
                _, operation, transfer, sequence, *args = command.split()
                if operation == 'ack': return 'acknowledged'
                if operation in ('chunk', 'path-fragment'):
                    assert args[-1].startswith('@')
                    payload = base64.b64decode(args[-1][1:], validate=True)
                    target = self.path if operation == 'path-fragment' else self.data
                    assert len(target) == int(args[0])
                    target.extend(payload)
                    if operation == 'chunk': self.lengths.append(len(payload))
                return 'complete result=ok'

        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            shared = root / 'shared'
            shared.mkdir()
            path = shared / ('x' * 110)
            path.write_bytes(bytes(range(218)))
            receiver = Receiver()
            code, output, _ = self.invoke(['upload', '--folder', f'shared={shared}',
                                          '--transfer-base', str(2**64 - 1),
                                          '--journal', str(root / 'journal')], receiver)
            self.assertEqual(code, 0)
            self.assertEqual(receiver.path, path.name.encode())
            self.assertEqual(receiver.data, path.read_bytes())
            self.assertEqual(receiver.lengths, [108, 108, 2])
            self.assertEqual(output[-1]['completed_bytes'], 218)

    def test_command_publishes_one_folder_and_nine_fonts_with_distinct_ids(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = Path(directory); package = interface_dir(root / 'cnc', home=b'abc')
            expected = {name: (package / name).read_bytes() for name in ('package.yaml', 'interface.yaml', 'home.yaml')}
            fonts = root / 'fonts'; fonts.mkdir()
            for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
                (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
            journal = root / 'upload.jsonl'
            class Receiver:
                def __init__(self): self.published = []; self.members = {}; self.font = None; self.closed = False
                def close(self): self.closed = True
                def request(self, command, deadline=None):
                    if command == 'hello': return '1 input=0 trace=0 trace_available=1 pixels=1'
                    if command == 'sd-import enable': return 'enabled'
                    if command == 'sd-import state': return 'last=41 active=0'
                    words = command.split(); op = words[1]; transfer, sequence = map(int, words[2:4]); args = words[4:]
                    if op == 'ack': return 'acknowledged'
                    record = json.loads(journal.read_text().splitlines()[-1])
                    assert record['type'] == 'intent' and record['transfer'] == transfer and record['sequence'] == sequence
                    if op == 'begin': self.members = {}; self.font = None
                    elif op == 'path-begin': self.path = bytearray()
                    elif op == 'path-fragment':
                        assert int(args[0]) == len(self.path); self.path.extend(bytes.fromhex(args[1]))
                    elif op == 'chunk':
                        data = self.members.setdefault(self.path.decode(), bytearray()); assert len(data) == int(args[0])
                        if args[2] != '-': data.extend(bytes.fromhex(args[2]))
                    elif op == 'font-begin': self.font = bytearray(); self.font_size = int(args[0]); self.digest = args[2]
                    elif op == 'font-chunk':
                        assert len(self.font) == int(args[0]); self.font.extend(bytes.fromhex(args[1]))
                    elif op == 'publish':
                        if self.font is None:
                            assert self.members == expected
                        else:
                            assert self.font == framed_font(self.font_size)
                            assert hashlib.sha256(self.font).hexdigest() == self.digest
                        self.published.append(transfer)
                    else: raise AssertionError(op)
                    return 'complete result=ok'
            receiver = Receiver()
            def remove_sources():
                for path in [*package.iterdir(), *fonts.iterdir()]: path.unlink()
            # This test checks validated bytes and operation ordering. Dedicated
            # journal failure tests exercise synchronization before transmission.
            with mock.patch.object(client.os, 'fsync'):
                code, output, opened = self.invoke(['upload', '--folder', f'cnc={package}', '--fonts', str(fonts),
                                                    '--transfer-base', '42', '--journal', str(journal)], receiver,
                                                   before_connect=remove_sources)
            self.assertEqual(code, 0)
            self.assertEqual(receiver.published, list(range(42, 52)))
            self.assertTrue(receiver.closed)
            self.assertEqual(output[-1]['published'], 10)
            self.assertFalse(output[-1]['activated'])
            self.assertTrue(output[-1]['restart_required'])
            self.assertEqual(json.loads(journal.read_text().splitlines()[0])['baudrate'], 115200)

    def test_existing_journal_is_preserved_before_serial_opens(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = Path(directory); fonts = root / 'fonts'; fonts.mkdir()
            for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
                (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
            journal = root / 'upload.jsonl'; journal.write_text('original user data')
            code, output, opened = self.invoke(['upload', '--fonts', str(fonts), '--transfer-base', '42',
                                                '--journal', str(journal)], None)
            self.assertEqual(code, 2)
            self.assertEqual(opened, [])
            self.assertEqual(journal.read_text(), 'original user data')

    def test_failed_intent_flush_never_sends_the_mutation(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = Path(directory); fonts = root / 'fonts'; fonts.mkdir()
            for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
                (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
            link = ScriptedLink([('hello', '1 input=0 trace=0 trace_available=1 pixels=1'),
                                 ('sd-import enable', 'enabled'), ('sd-import state', 'last=0 active=0')])
            link.close = lambda: None
            self.assertTrue(hasattr(client, 'ImportJournal'))
            def fail_intent_sync(descriptor):
                records = [json.loads(line) for line in (root / 'upload.jsonl').read_text().splitlines()]
                if records[-1]['type'] == 'intent': raise OSError('partial journal flush failed')
            with mock.patch.object(client.os, 'fsync', fail_intent_sync):
                code, output, opened = self.invoke(['upload', '--fonts', str(fonts), '--transfer-base', '42',
                                                    '--journal', str(root / 'upload.jsonl')], link)
            self.assertEqual(code, 2)
            self.assertEqual(link.expected, [])
            self.assertEqual(link.seen[-1], 'sd-import state')

    def test_linked_font_is_rejected_before_serial_connection(self):
        with tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH']) as directory:
            root = Path(directory); fonts = root / 'fonts'; fonts.mkdir()
            for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
                (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
            original = fonts / 'montserrat-12.bin'; original.rename(root / 'source-font.bin')
            original.symlink_to(root / 'source-font.bin')
            link = ScriptedLink([('hello', '1 input=0 trace=0 trace_available=1 pixels=1'),
                                 ('sd-import enable', 'enabled'), ('sd-import state', 'last=0 active=19')])
            link.close = lambda: None
            code, output, opened = self.invoke(['upload', '--fonts', str(fonts), '--transfer-base', '42',
                                                '--journal', str(root / 'upload.jsonl')], link)
            self.assertEqual(code, 2)
            self.assertEqual(opened, [])
            self.assertFalse((root / 'upload.jsonl').exists())


if __name__ == '__main__':
    unittest.main()
