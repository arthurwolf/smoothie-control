"""Verify that sharing a destination cannot hide an unrendered caller or argument."""
import io
from tempfile import TemporaryDirectory
import unittest
from hashlib import sha256
from pathlib import Path
from unittest.mock import patch

from PIL import Image

from check_frames import batch_indices, capture_inputs, check_render_input, expected_contexts, frames, identity
from matrix_jobs import batches, plan, requests, stage_assets, staged_batch
from display_cases import supported_display


class DisplayEligibility(unittest.TestCase):
    def test_workspace_requires_both_dimensions_and_a_rectangle(self):
        for width, height, shape, large in [
            (599, 600, 'rect', False), (800, 399, 'rect', False),
            (600, 400, 'rect', True), (800, 600, 'rect', True),
            (1024, 600, 'rect', True), (800, 800, 'round', False),
        ]:
            with self.subTest(width=width, height=height, shape=shape):
                self.assertEqual(supported_display('universal-large', width, height, shape), large)
                self.assertEqual(supported_display('universal-small', width, height, shape), not large)
                self.assertTrue(supported_display('printer', width, height, shape))


class SharedRoutes(unittest.TestCase):
    def setUp(self):
        self.shared = 'examples/shared-screens/motion.yaml'
        self.route = dict(source=self.shared, destination=self.shared,
                          directory='examples/shared-screens', parameters={'axis': 'x'})
        self.edges = [dict(resolved=self.shared, package=host, caller=host+'/home.yaml')
                      for host in ('printer', 'cnc')]

    def test_alias_does_not_replace_another_host(self):
        alias = dict(self.route, source='cnc/axis.yaml', directory='cnc')
        cases = expected_contexts([self.route, alias], self.edges)
        self.assertEqual(len(cases), 2)
        self.assertEqual(len(cases[identity(dict(alias, host='cnc'))]), 2)
        self.assertEqual(len(cases[identity(dict(self.route, host='printer'))]), 1)

    def test_stage_only_sources_and_display_assets(self):
        with TemporaryDirectory() as temp:
            root = Path(temp)
            output = root / 'staging'
            output.mkdir()
            for name in ('render.py', 'fixture.js', 'scene.css', 'light.yaml'):
                (output / name).write_bytes(b'fixture')
            assets = [self.shared, 'examples/shared-screens/icons/home.png',
                      'cnc/theme.yaml', 'cnc/package.yaml', 'cnc/icons/stop.png']
            for name in assets + ['cnc/notes.md', 'cnc/other.yaml', 'excluded/icons/home.png']:
                path = root / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(name.encode())
            jobs = dict(sources={self.shared: sha256(self.shared.encode()).hexdigest()},
                        cases=[dict(host='cnc')])
            self.assertEqual(stage_assets(jobs, root, output), len(assets))
            stored = output / 'assets'
            self.assertEqual({p.relative_to(stored).as_posix() for p in stored.rglob('*') if p.is_file()},
                             set(assets))
            self.assertEqual(jobs['capture_inputs'], capture_inputs(output))
            (root / self.shared).write_bytes(b'later revision')
            other = root / 'second'
            other.mkdir()
            with self.assertRaisesRegex(ValueError, 'changed before staging'):
                stage_assets(jobs, root, other)
            self.assertEqual((stored / self.shared).read_bytes(), self.shared.encode())

    def test_repeated_edge_and_distinct_arguments(self):
        y = dict(self.route, parameters={'axis': 'y'})
        cases = expected_contexts([self.route, y], self.edges + self.edges)
        self.assertEqual(len(cases), 4)
        self.assertTrue(all(len(v) == 1 for v in cases.values()))

    def test_unlinked_source_remains_in_scope(self):
        cases = expected_contexts([self.route], [])
        self.assertIn(identity(dict(self.route, host=self.route['directory'])), cases)

    def test_missing_target_is_not_an_exclusion(self):
        with self.assertRaisesRegex(ValueError, 'Unresolved route'):
            expected_contexts([self.route], [dict(self.edges[0], resolved='')])

    def test_batch_keeps_every_alias_host_and_display(self):
        scope = dict(destinations={self.shared: 'body', 'runtime.hpp#connection_screen': 'runtime'},
                     presets=['round', 'bar'])
        alias = dict(self.route, source='cnc/axis.yaml', directory='cnc')
        jobs = plan(scope, [alias, self.route], self.edges, 'engine')
        self.assertEqual(jobs['aliases'], [['cnc/axis.yaml', self.shared], [self.shared]])
        self.assertEqual(jobs['sources'], {self.shared: 'body'})
        jobs['tasks'] = [(1, 1), (0, 0), (1, 0), (0, 1)]
        self.assertEqual(list(batches(jobs, 3)), [[1, 3], [0, 2]])
        with self.assertRaisesRegex(ValueError, 'full set'):
            list(batches(jobs, 1))

    def test_batch_partition_uses_global_indices(self):
        jobs = dict(tasks=[(0, 0), (1, 0)], batches=[[1], [0]])
        self.assertEqual(batch_indices(jobs, 0), [1])
        for groups in ([[0]], [[0], [0]], [[0, 1], []], [[0, 1, 2]], [[-1, 0]]):
            with self.subTest(groups=groups), self.assertRaises(ValueError):
                batch_indices(dict(jobs, batches=groups), 0)
        with self.assertRaises(ValueError):
            batch_indices(jobs, -1)

    def test_batch_rejects_missing_or_foreign_returns(self):
        scope = dict(destinations={self.shared: 'body'}, presets=['bar'])
        jobs = plan(scope, [self.route], self.edges, 'engine')
        jobs['batches'] = [[0], [1]]
        for names in (['summary.json'], ['0.json', 'summary.json'], ['1.json'], ['1.json','0.json','summary.json']):
            with patch.object(Path, 'glob', return_value=list(map(Path, names))):
                with self.assertRaisesRegex(ValueError, 'membership'):
                    list(frames(Path('.'), jobs, 1))
        with patch.object(Path, 'glob', return_value=[Path('1.json'), Path('summary.json')]):
            with patch('check_frames.read', return_value={'error': 1}):
                with self.assertRaisesRegex(ValueError, 'successfully'):
                    list(frames(Path('.'), jobs, 1))

    def test_batch_checks_pixels_and_shape_at_nonzero_index(self):
        scope = dict(destinations={self.shared: 'body'}, presets=[['bar', '8', '2', 'rect']])
        jobs = plan(scope, [self.route], self.edges, 'engine')
        jobs['batches'] = [[0], [1]]
        image = io.BytesIO()
        Image.new('RGB', (8, 2)).save(image, 'PNG')
        data = image.getvalue()
        frame = dict(type='result', index=1, id=1, display=0, bundle='engine', source='body',
                     destination=self.shared, host='printer', parameters={'axis': 'x'},
                     count=1, sha256=sha256(data).hexdigest(), frame_hash='a'*64,
                     viewport=dict(width=8, height=2, shape='rect'))
        with patch.object(Path, 'glob', return_value=[Path('1.json'), Path('summary.json')]):
            for shape, payload, error in [('rect', data, None), ('round', data, 'viewport'),
                                          ('rect', data[:-1], 'Corrupt')]:
                frame['viewport']['shape'] = shape
                with patch('check_frames.read', side_effect=[{'result': 1}, frame]), patch.object(
                        Path, 'read_bytes', return_value=payload):
                    result = frames(Path('.'), jobs, 1)
                    if error:
                        with self.assertRaisesRegex(ValueError, error):
                            list(result)
                    else:
                        self.assertEqual(list(result), [((1, 0), frame)])

    def test_lost_authored_route_blocks_dispatch(self):
        scope = dict(destinations={self.shared: 'body', 'missing.yaml': 'missing'}, presets=['bar'])
        with self.assertRaisesRegex(ValueError, 'Source coverage'):
            plan(scope, [self.route], self.edges, 'engine')

    def test_returned_frame_must_match_the_dispatched_request(self):
        scope = dict(destinations={self.shared: 'body'}, presets=['bar'])
        jobs = plan(scope, [self.route], self.edges, 'engine')
        frame = dict(type='result', index=0, id=0, display=0, bundle='engine', source='body',
                     destination=self.shared, host='cnc', parameters={'axis': 'x'})
        check_render_input(jobs, 0, frame)
        for field, value in [('type', 'error'), ('index', 1), ('id', 1), ('display', 1),
                             ('bundle', 'old'), ('source', 'earlier'), ('destination', 'other.yaml'),
                             ('host', 'printer'), ('parameters', {'axis': 'y'})]:
            with self.subTest(field=field), self.assertRaises(ValueError):
                check_render_input(jobs, 0, dict(frame, **{field: value}))

    def test_capture_requires_matching_machine_theme_and_assets(self):
        root = Path('staged')
        files = {root / path: b'original' for path in [
            'fixture.js', 'scene.css', 'light.yaml', 'render.py', 'assets/printer/theme.yaml',
            'assets/printer/package.yaml', 'assets/printer/home.yaml', 'assets/printer/icons/fan.png']}
        with patch.object(Path, 'rglob', return_value=list(files)[4:]), patch.object(
            Path, 'is_file', return_value=True
        ), patch.object(Path, 'read_bytes', lambda path: files[path]):
            expected = capture_inputs(root)
            for path in files:
                files[path] = b'changed'
                self.assertEqual(capture_inputs(root) == expected, path.name == 'home.yaml', str(path))
                files[path] = b'original'
        scope = dict(destinations={self.shared: 'body'}, presets=['bar'])
        jobs = plan(scope, [self.route], self.edges, 'engine')
        jobs['capture_inputs'] = expected
        frame = dict(type='result', index=0, id=0, display=0, bundle='engine', source='body',
                     destination=self.shared, host='cnc', parameters={'axis': 'x'})
        for result in [frame, dict(frame, capture_inputs='other')]:
            with self.assertRaisesRegex(ValueError, 'capture inputs'):
                check_render_input(jobs, 0, result)
        check_render_input(jobs, 0, dict(frame, capture_inputs=expected))

    def test_live_edit_does_not_replace_or_invalidate_the_frozen_capture(self):
        frozen = sha256(b'planned').hexdigest()
        scope = dict(destinations={self.shared: frozen}, presets=[['bar', '640', '172', 'rect']])
        jobs = plan(scope, [self.route], self.edges, sha256(b'renderer').hexdigest())
        jobs['batches'] = [[0, 1]]
        renderer = Path('capture.js')
        assets, project = Path('assets'), Path('live')
        data = {renderer: b'renderer', assets/self.shared: b'planned', project/self.shared: b'edited'}
        with patch.object(Path, 'read_bytes', lambda path: data[path]), patch.object(Path, 'is_file', return_value=True):
            batch, drift = staged_batch(jobs, 0, assets, renderer, project)
            self.assertEqual([task['sha256'] for task in batch], [frozen, frozen])
            self.assertEqual(drift, {self.shared: dict(frozen=frozen, current=sha256(b'edited').hexdigest())})
            data[assets/self.shared] = b'edited'
            with self.assertRaisesRegex(ValueError, 'Screen changed'):
                staged_batch(jobs, 0, assets, renderer, project)

    def test_requests_keep_shared_paths_arguments_and_exact_inputs(self):
        digest = sha256(b'screen').hexdigest()
        scope = dict(destinations={self.shared: digest}, presets=[['bar', '640', '172', 'rect']])
        renderer = Path('capture.js')
        jobs = plan(scope, [self.route], self.edges, sha256(b'renderer').hexdigest())
        with patch.object(Path, 'read_bytes', side_effect=[b'renderer', b'screen']):
            rows = list(requests(jobs, [1, 0], Path('.'), renderer))
        self.assertEqual([r['host'] for r in rows], ['printer', 'cnc'])
        self.assertEqual(rows[0]['size'], [640, 172])
        self.assertEqual(rows[0]['path'], 'shared/motion.yaml')
        self.assertEqual(rows[0]['parameters'], {'axis': 'x'})
        with patch.object(Path, 'read_bytes', return_value=b'older'):
            with self.assertRaisesRegex(ValueError, 'Renderer changed'):
                list(requests(jobs, [0], Path('.'), renderer))
        with patch.object(Path, 'read_bytes', side_effect=[b'renderer', b'changed']):
            with self.assertRaisesRegex(ValueError, 'Screen changed'):
                list(requests(jobs, [0], Path('.'), renderer))
