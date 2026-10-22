"""Retained web evidence binds exact bytes and states, never interpretation."""
import copy
import hashlib
import unittest

import test_purpose_reviews as fixtures


class WebDocumentEvidenceTest(unittest.TestCase):
    evaluate = fixtures.PurposeReviewsTest.evaluate
    row = fixtures.PurposeReviewsTest.row
    refresh_artifact = fixtures.PurposeReviewsTest.refresh_artifact

    def setUp(self):
        fixtures.PurposeReviewsTest.setUp(self)
        (self.root / '.scratch-reaper').touch()
        self.html = self.root / 'guide.html'
        self.html.write_text('<html>\n<p>Control screen</p>\n</html>\n', encoding='utf-8')
        self.image = self.root / 'control.png'
        # A retained image binding checks bytes, not image decoding/native provenance.
        self.image.write_bytes(b'fixture screenshot bytes')
        self.file_entry = {'path': 'guide.html', 'sha256': hashlib.sha256(self.html.read_bytes()).hexdigest(), 'line_ranges': [[2, 2]]}
        self.image_entry = {'path': 'control.png', 'sha256': hashlib.sha256(self.image.read_bytes()).hexdigest()}
        self.artifact = {'interface_id': 'machine', 'records': [{'screen_id': 'edit', 'evidence': [copy.deepcopy(self.file_entry)], 'images': [copy.deepcopy(self.image_entry)]}]}
        self.resolution['source'] = {'evidence_kind': 'web_document', 'artifact_path': 'docs/panel-task-research/evidence.json', 'files': [self.file_entry], 'images': [self.image_entry]}
        self.refresh_artifact()

    def assert_rejected(self):
        result = self.evaluate()
        self.assertTrue(result['errors'])
        self.assertEqual(self.row(result)['status'], 'uncertain')
        self.assertEqual(self.row(result)['validated_resolutions'], [])

    def test_exact_html_and_image_resolve(self):
        self.assertEqual(self.row(self.evaluate())['status'], 'resolved')

    def test_images_required_and_structured(self):
        for value in [None, [], {}, [None], [{'path': []}]]:
            with self.subTest(value=value):
                self.resolution['source']['images'] = value
                self.assert_rejected()

    def test_image_paths_and_hashes_rejected(self):
        for field, value in [('path', '/control.png'), ('path', '../control.png'), ('path', 'missing.png'), ('sha256', None), ('sha256', '0' * 64)]:
            with self.subTest(field=field, value=value):
                self.resolution['source']['images'] = [dict(self.image_entry, **{field: value})]
                self.assert_rejected()

    def test_duplicate_images_rejected(self):
        self.resolution['source']['images'] *= 2
        self.assert_rejected()

    def test_changed_image_bytes_rejected(self):
        self.image.write_bytes(b'changed')
        self.assert_rejected()

    def test_image_must_bind_same_state_and_interface_as_text(self):
        for field, value in [('screen_id', 'other'), ('interface_id', 'other')]:
            with self.subTest(field=field):
                original = copy.deepcopy(self.artifact['records'][0])
                self.artifact['records'] = [dict(original, images=[]), dict(original, **{field: value})]
                self.refresh_artifact()
                self.assert_rejected()
                self.artifact['records'] = [original]

    def test_symlink_escape_rejected(self):
        self.image.unlink()
        self.image.symlink_to(self.artifact_path.parent.parent.parent.parent / 'outside.png')
        self.assert_rejected()

    def test_html_integrity_ranges_and_duplicates_rejected(self):
        for field, value in [('path', '../guide.html'), ('sha256', '0' * 64), ('line_ranges', []), ('line_ranges', [[True, 2]]), ('line_ranges', [[0, 2]]), ('line_ranges', [[2, 1]]), ('line_ranges', [[1, 4]])]:
            with self.subTest(field=field, value=value):
                self.resolution['source']['files'] = [dict(self.file_entry, **{field: value})]
                self.assert_rejected()
        self.resolution['source']['files'] = [self.file_entry, self.file_entry]
        self.assert_rejected()

    def test_missing_image_state_binding_rejected(self):
        self.artifact['records'][0]['images'] = []
        self.refresh_artifact()
        self.assert_rejected()

    def test_changed_html_and_wrong_text_state_bindings_rejected(self):
        self.html.write_text('<html>changed</html>')
        self.assert_rejected()
        self.file_entry['sha256'] = hashlib.sha256(self.html.read_bytes()).hexdigest()
        self.file_entry['line_ranges'] = [[1, 1]]
        self.artifact['records'][0]['evidence'] = [copy.deepcopy(self.file_entry)]
        self.artifact['records'][0]['screen_id'] = 'other'
        self.refresh_artifact()
        self.assert_rejected()

    def test_web_document_requires_retained_utf8_html(self):
        self.html.write_bytes(b'\xff')
        self.file_entry['sha256'] = hashlib.sha256(self.html.read_bytes()).hexdigest()
        self.artifact['records'][0]['evidence'] = [copy.deepcopy(self.file_entry)]
        self.refresh_artifact()
        self.assert_rejected()
        self.html.write_text('<html></html>')
        self.html.rename(self.root / 'guide.txt')
        entry = dict(self.file_entry, path='guide.txt', sha256=hashlib.sha256((self.root / 'guide.txt').read_bytes()).hexdigest(), line_ranges=[[1, 1]])
        self.resolution['source']['files'] = [entry]
        self.artifact['records'][0]['evidence'] = [copy.deepcopy(entry)]
        self.refresh_artifact()
        self.assert_rejected()
