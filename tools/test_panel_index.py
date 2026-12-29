"""Synthetic panel graphs and viewer metadata for the research index."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from index_panel_research import build_index, publish_index


class PanelIndex(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.data = self.root / 'docs/research/panel-research/data'
        self.data.mkdir(parents=True)
        self.source = self.data / 'panels.json'
        self.output = self.root / 'result.json'
        self.panel = dict(id='mill', initial_screen='home',
                          screens=[dict(id='home'), dict(id='jog')],
                          transitions=[{'from': 'home', 'to': 'jog'}])

    def collect(self, source):
        self.source.write_text(json.dumps(source), encoding='utf-8')
        return build_index(self.root, self.output)['records']

    def test_graph_scope_and_raw_digest(self):
        records = self.collect([self.panel, dict(self.panel, id='laser')])
        digest = hashlib.sha256(self.source.read_bytes()).hexdigest()
        self.assertEqual(records, [
            dict(id=key, screens=2, transitions=1, sha256=digest, record_index=index,
                 record='docs/research/panel-research/data/panels.json')
            for index, key in enumerate(('mill', 'laser'))
        ])

    def test_positions_address_original_list_including_metadata(self):
        records = self.collect([{'status': 'draft'}, self.panel, {'notes': []},
                                dict(self.panel, id='laser')])
        self.assertEqual([row['record_index'] for row in records], [1, 3])
        for row in records:
            raw = (self.root / row['record']).read_bytes()
            self.assertEqual(hashlib.sha256(raw).hexdigest(), row['sha256'])
            self.assertEqual(json.loads(raw)[row['record_index']]['id'], row['id'])

    def test_single_object_and_one_element_list_are_distinct(self):
        single, = self.collect(self.panel)
        batch, = self.collect([self.panel])
        self.assertNotIn('record_index', single)
        self.assertEqual(batch['record_index'], 0)

    def test_viewer_projection_and_graph_free_metadata_are_not_inputs(self):
        viewer = self.data / 'index.json'
        viewer.write_text('[{"id":"mill","screens":2}]')
        records = self.collect([{'id': 'mill', 'status': 'partial'}, self.panel])
        self.assertEqual([row['id'] for row in records], ['mill'])
        self.assertEqual(viewer.read_text(), '[{"id":"mill","screens":2}]')

    def test_duplicate_panels_report_both_batch_positions(self):
        with self.assertRaisesRegex(ValueError, r'panels.json\[1\].*duplicate panel.*panels.json\[0\]'):
            self.collect([self.panel, self.panel])

    def test_empty_graph_and_optional_transitions(self):
        rows = self.collect({'id': 'partial', 'screens': []})
        self.assertEqual((rows[0]['screens'], rows[0]['transitions']), (0, 0))

    def test_viewer_requires_entry_point_and_edges_on_nonempty_graphs(self):
        graph = dict(id='single', screens=[dict(id='home')], initial_screen='home', transitions=[])
        self.assertEqual(self.collect(graph)[0]['transitions'], 0)
        for field in ('initial_screen', 'transitions'):
            incomplete = graph.copy()
            del incomplete[field]
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, field):
                self.collect(incomplete)

    def test_bad_screen_shape_and_identity(self):
        for invalid in [None, 42, [], {}, {'id': False}, {'id': 'home '}, {'id': 'home'}]:
            with self.subTest(screen=invalid), self.assertRaisesRegex(ValueError, r'screens\[1\]'):
                self.collect(dict(self.panel, screens=[{'id': 'home'}, invalid]))

    def test_missing_screen_collection_is_not_metadata(self):
        with self.assertRaisesRegex(ValueError, 'screens'):
            self.collect([self.panel, {'id': 'laser', 'initial_screen': 'main'}])

    def test_graph_references_are_local(self):
        with self.assertRaisesRegex(ValueError, r'initial_screen.*unknown screen'):
            self.collect([self.panel, dict(id='other', screens=[], initial_screen='home')])

    def test_bad_transition_and_dangling_endpoints(self):
        for edge, location in [(False, 'transition object'), ({}, 'from'),
                               ({'from': 'home', 'to': []}, 'to'),
                               ({'from': 'home', 'to': 'absent'}, 'unknown screen')]:
            with self.subTest(edge=edge), self.assertRaisesRegex(ValueError, location):
                self.collect(dict(self.panel, transitions=[edge]))

    def test_non_object_in_batch_cannot_disappear(self):
        with self.assertRaisesRegex(ValueError, r'panels.json\[1\]'):
            self.collect([self.panel, None])

    def test_nonstandard_numbers_report_source(self):
        for token in ('NaN', 'Infinity', '-Infinity'):
            self.source.write_text('{"id":"mill","screens":[],"year":' + token + '}')
            with self.subTest(token=token), self.assertRaisesRegex(ValueError, 'panels.json.*Invalid JSON number'):
                build_index(self.root, self.output)


class IndexPublication(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.destination = self.root / 'index.json'
        self.data = {'basis': None, 'records': [{'id': 'mill'}]}

    def test_complete_output_and_no_staging_name(self):
        self.assertIsNone(publish_index(self.destination, self.data))
        self.assertEqual(self.destination.read_text(), json.dumps(self.data, indent=2) + '\n')
        self.assertEqual(list(self.root.iterdir()), [self.destination])

    def test_cleanup_warning_after_success_preserves_destination(self):
        with patch.object(Path, 'unlink', side_effect=OSError('busy')):
            warning = publish_index(self.destination, self.data)
        self.assertEqual(warning['type'], 'warning')
        self.assertEqual(warning['operation'], 'cleanup')
        self.assertTrue(Path(warning['path']).samefile(self.destination))
        self.assertEqual(json.loads(self.destination.read_text()), self.data)

    def test_cleanup_failure_does_not_replace_original_failure(self):
        self.destination.write_bytes(b'keep')
        with patch.object(Path, 'unlink', side_effect=OSError('busy')):
            with self.assertRaises(FileExistsError) as error:
                publish_index(self.destination, self.data)
        self.assertIn('busy', error.exception.__notes__[0])
        self.assertEqual(self.destination.read_bytes(), b'keep')

    def test_preserve_existing_output(self):
        self.destination.write_bytes(b'keep')
        with self.assertRaises(FileExistsError):
            publish_index(self.destination, self.data)
        self.assertEqual(self.destination.read_bytes(), b'keep')
        self.assertEqual(list(self.root.iterdir()), [self.destination])

    def test_dangling_link_is_already_occupied(self):
        target = self.root / 'absent'
        self.destination.symlink_to(target)
        with self.assertRaises(FileExistsError):
            publish_index(self.destination, self.data)
        self.assertTrue(self.destination.is_symlink())
        self.assertFalse(target.exists())

    def test_interrupted_write_can_be_retried(self):
        def interrupt(data, staged, **kwargs):
            staged.write('{"records":[')
            raise KeyboardInterrupt

        with patch('index_panel_research.json.dump', side_effect=interrupt):
            with self.assertRaises(KeyboardInterrupt):
                publish_index(self.destination, self.data)
        self.assertEqual(list(self.root.iterdir()), [])
        publish_index(self.destination, self.data)
        self.assertEqual(json.loads(self.destination.read_text()), self.data)

    def test_sync_and_link_errors_leave_no_destination(self):
        for operation in ('fsync', 'link'):
            with self.subTest(operation=operation):
                with patch('index_panel_research.os.' + operation, side_effect=OSError('unavailable')):
                    with self.assertRaisesRegex(OSError, 'unavailable'):
                        publish_index(self.destination, self.data)
                self.assertEqual(list(self.root.iterdir()), [])


if __name__ == '__main__':
    unittest.main()
