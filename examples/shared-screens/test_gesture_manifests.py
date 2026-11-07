"""Focused byte-preservation tests for gesture-library inventory updates."""
import unittest
from pathlib import Path
from sync_gesture_manifests import update_manifest, library


class GestureManifestTests(unittest.TestCase):
    def test_refresh_keeps_device_editors_registered(self):
        files = library(Path(__file__).resolve().parents[2])
        updated = update_manifest('files:\n', files)
        # Losing either record makes the Settings navigation target unreadable
        # even though its authored YAML remains present on disk.
        self.assertIn('path: "shared/gestures-v1/settings.yaml"', updated)
        self.assertIn('path: "shared/gestures-v1/favorite-settings.yaml"', updated)
        self.assertEqual(update_manifest(updated, files), updated)

    def test_preserves_unrelated_bytes_and_is_idempotent(self):
        original = '# user comment\npackage_id: "fixture"\nfiles:\n  -\n    path: "home.yaml"\n    byte_length: 2\n    sha256: "' + 'a' * 64 + '"\n    media_type: "application/yaml"\nextensions: {custom: true}\n'
        updated = update_manifest(original, {'shared/gestures-v1/context.yaml': b'new'})
        self.assertIn(original.split('files:\n')[1], updated)
        self.assertTrue(updated.startswith(original.split('files:\n')[0]))
        self.assertEqual(update_manifest(updated, {'shared/gestures-v1/context.yaml': b'new'}), updated)
        replaced = update_manifest(updated, {'shared/gestures-v1/context.yaml': b'revised'})
        self.assertIn('byte_length: 7', replaced)
        self.assertEqual(replaced.count('path: "shared/gestures-v1/context.yaml"'), 1)

    def test_preserves_crlf(self):
        updated = update_manifest('files:\r\nextensions: {}\r\n', {'shared/gestures-v1/context.yaml': b'new'})
        self.assertNotIn('\n', updated.replace('\r\n', ''))

    def test_refuses_unfamiliar_owned_record(self):
        with self.assertRaises(ValueError):
            update_manifest('files:\n  -\n    path: "shared/gestures-v1/context.yaml"\n    custom: true\n', {})


if __name__ == '__main__':
    unittest.main()
