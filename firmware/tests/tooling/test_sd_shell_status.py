import sys
import unittest
from pathlib import Path
from unittest.mock import Mock

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from sd_shell_client import Shell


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
