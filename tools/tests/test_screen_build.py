"""Unit tests for tools/screen_build.py. Run from the repository root: python3 -m unittest discover -s tools/tests -t ."""
import io
import json
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

from tools import screen_build as sb

ROOT = Path(__file__).resolve().parents[2]
FIXTURE = ROOT / 'contracts/fixtures/screen-selection-v0.1.json'


def screen(children, **root):
    body = json.dumps({'kind': 'container', 'id': 'r', **root, 'children': children})
    return 'schema_version: "0.1"\nid: "s"\ntitle: "S"\nroot: ' + body + '\n'


def fragment(nodes):
    return 'nodes: ' + json.dumps(nodes) + '\n'


def node(identifier, text='x'):
    return {'kind': 'text', 'id': identifier, 'text': text}


def built_root(result, path):
    return sb.load_restricted(result.files[path])['root']


class SelectionConformance(unittest.TestCase):
    def test_every_shared_fixture_case(self):
        fixture = json.loads(FIXTURE.read_text())
        self.assertGreaterEqual(len(fixture['cases']), 20)
        for case in fixture['cases']:
            candidates = case['candidates'] if case.get('set') is None else fixture['candidate_sets'][case['set']]
            chosen = sb.select(candidates, case['viewport'])
            expect = case['expect']
            if isinstance(expect, dict):
                self.assertIsNone(chosen, case['name'])
                self.assertEqual(expect, {'error': 'missing_file'}, case['name'])
            else:
                self.assertEqual(chosen, expect, case['name'])


class FileNames(unittest.TestCase):
    def test_valid_names(self):
        self.assertEqual(sb.parse_name('wifi.rect-480x320.yaml')['size'], (480, 320))
        self.assertEqual(sb.parse_name('shared/a/wifi.round-320.yaml')['logical'], 'shared/a/wifi.yaml')
        self.assertIsNone(sb.parse_name('wifi.yaml')['shape'])
        self.assertEqual(sb.parse_name('a.b.yaml')['stem'], 'a.b')

    def test_invalid_names(self):
        for name in ['a.rect-0x5.yaml', 'a.rect-05x5.yaml', 'a.rect-5.yaml', 'a.round-3x3.yaml', 'a.round-0.yaml', 'a.rect-.yaml']:
            with self.assertRaises(sb.BuildError, msg=name) as caught:
                sb.parse_name(name)
            self.assertEqual(caught.exception.code, 'invalid_file_name', name)


class RestrictedYaml(unittest.TestCase):
    def test_words_stay_strings_and_numbers_are_decimal(self):
        value = sb.load_restricted('a: yes\nb: off\nc: 2026-10-20\nd: 0x1F\ne: 1.5\nf: -3\ng: true\nh: null\ni: "x"\nj: 1e3\n')
        self.assertEqual(value, {'a': 'yes', 'b': 'off', 'c': '2026-10-20', 'd': '0x1F', 'e': 1.5, 'f': -3, 'g': True, 'h': None, 'i': 'x', 'j': 1000.0})

    def test_rejected_constructs(self):
        for text in ['a: &x 1\nb: *x\n', 'a: !!str 1\n', 'a: 1\na: 2\n', 'base: {x: 1}\nb:\n  <<: {x: 2}\n', 'a: 1\n---\nb: 2\n']:
            with self.assertRaises(sb.BuildError, msg=text) as caught:
                sb.load_restricted(text)
            self.assertEqual(caught.exception.code, 'invalid_yaml', text)

    def test_emitter_round_trip_block_and_compact(self):
        value = {'schema_version': '0.1', 'id': 'x', 'root': {'kind': 'container', 'layout': {'grow': 1, 'gap': 4.5}, 'children': [
            {'kind': 'text', 'text': 'yes: "quoted" # not a comment', 'flag': True, 'none': None, 'empty': {}, 'list': []},
            {'kind': 'text', 'text': 'Unicode é — ✓', 'odd key': 1}]}}
        for compact in (False, True):
            data = sb.dump_yaml(value, compact)
            self.assertEqual(sb.load_restricted(data), value)
            self.assertEqual(data, sb.dump_yaml(value, compact))
        self.assertLess(len(sb.dump_yaml(value, True)), len(sb.dump_yaml(value, False)))


class Includes(unittest.TestCase):
    def test_include_replaces_entry_in_place(self):
        result = sb.build({
            'a.yaml': screen([node('first'), {'include': 'parts/mid'}, node('last')]),
            'parts/mid.yaml': fragment([node('m1'), node('m2')]),
        })
        ids = [child['id'] for child in built_root(result, 'a.yaml')['children']]
        self.assertEqual(ids, ['first', 'm1', 'm2', 'last'])
        self.assertEqual(sorted(result.files), ['a.yaml'])  # fragments are not shipped

    def test_per_size_fragment_override(self):
        tree = {
            'a.rect-320x200.yaml': screen([{'include': 'parts/head'}]),
            'a.rect-800x480.yaml': screen([{'include': 'parts/head'}]),
            'a.rect-1100x420.yaml': screen([{'include': 'parts/head'}]),
            'a.round-240.yaml': screen([{'include': 'parts/head'}]),
            'a.yaml': screen([{'include': 'parts/head'}]),
            'parts/head.yaml': fragment([node('h', 'bare')]),
            'parts/head.rect-320x200.yaml': fragment([node('h', 'tiny')]),
            'parts/head.rect-800x480.yaml': fragment([node('h', 'standard')]),
            'parts/head.round-240.yaml': fragment([node('h', 'round')]),
        }
        result = sb.build(tree)
        text = lambda path: built_root(result, path)['children'][0]['text']
        self.assertEqual(text('a.rect-320x200.yaml'), 'tiny')
        self.assertEqual(text('a.rect-800x480.yaml'), 'standard')
        # 1100x420 cannot fit the 800x480 fragment (height), so the largest fitting one is the 320x200 file.
        self.assertEqual(text('a.rect-1100x420.yaml'), 'tiny')
        self.assertEqual(text('a.round-240.yaml'), 'round')
        self.assertEqual(text('a.yaml'), 'bare')

    def test_manifest_sections(self):
        tree = {'a.rect-800x480.yaml': screen([]), 'a.round-320.yaml': screen([]), 'a.rect-320x200.yaml': screen([]),
                'a.yaml': screen([]), 'sub/b.yaml': screen([])}
        result = sb.build(tree)
        self.assertEqual([entry['logical'] for entry in result.screens], ['a.yaml', 'sub/b.yaml'])
        self.assertEqual([entry['path'] for entry in result.screens[0]['files']],
                         ['a.rect-320x200.yaml', 'a.rect-800x480.yaml', 'a.round-320.yaml', 'a.yaml'])
        self.assertEqual(result.screens[0]['files'][0], {'path': 'a.rect-320x200.yaml', 'shape': 'rect', 'size': [320, 200]})
        self.assertEqual(result.screens[0]['files'][-1], {'path': 'a.yaml', 'fallback': True})
        for entry in result.inventory:
            data = result.files[entry['path']]
            self.assertEqual(entry['byte_length'], len(data))
            self.assertEqual(entry['media_type'], 'application/yaml')
        # The built manifest entries drive the shared selection rule.
        self.assertEqual(sb.select(result.screens[0]['files'], {'shape': 'rect', 'width': 1024, 'height': 600}), 'a.rect-800x480.yaml')

    def test_nested_includes_and_path_rewrite(self):
        tree = {
            'a.yaml': screen([{'include': 'parts/x/outer'}]),
            'parts/x/outer.yaml': fragment([
                {'kind': 'button', 'id': 'b', 'asset': './icon.png', 'events': {'activate': [{'kind': 'navigate', 'target': '../y.yaml'}]}, 'text': './not-a-path'},
                {'include': 'parts/x/inner'}]),
            'parts/x/inner.yaml': fragment([{'kind': 'icon', 'id': 'i', 'asset': '../z/pic.png'}, {'kind': 'icon', 'id': 'j', 'asset': 'icons/k.png'}]),
        }
        children = built_root(sb.build(tree), 'a.yaml')['children']
        self.assertEqual(children[0]['asset'], 'parts/x/icon.png')
        self.assertEqual(children[0]['events']['activate'][0]['target'], 'parts/y.yaml')
        self.assertEqual(children[0]['text'], './not-a-path')
        self.assertEqual(children[1]['asset'], 'parts/z/pic.png')
        self.assertEqual(children[2]['asset'], 'icons/k.png')

    def test_depth_limit_four_levels(self):
        def chain(levels):
            tree = {'a.yaml': screen([{'include': 'parts/p1'}])}
            for level in range(1, levels + 1):
                nodes = [node('n%d' % level)] + ([{'include': 'parts/p%d' % (level + 1)}] if level < levels else [])
                tree['parts/p%d.yaml' % level] = fragment(nodes)
            return tree
        self.assertEqual(len(built_root(sb.build(chain(4)), 'a.yaml')['children']), 4)
        with self.assertRaises(sb.BuildError) as caught:
            sb.build(chain(5))
        self.assertEqual(caught.exception.code, 'include_depth')

    def test_every_error_code(self):
        def code(tree):
            with self.assertRaises(sb.BuildError) as caught:
                sb.build(tree)
            return caught.exception.code
        inc = lambda value: {'a.yaml': screen([value])}
        self.assertEqual(code({**inc({'include': 'parts/a'}), 'parts/a.yaml': fragment([{'include': 'parts/b'}]),
                               'parts/b.yaml': fragment([{'include': 'parts/a'}])}), 'include_cycle')
        self.assertEqual(code({**inc({'include': 'parts/self'}), 'parts/self.yaml': fragment([{'include': 'parts/self'}])}), 'include_cycle')
        self.assertEqual(code(inc({'include': 'parts/nope'})), 'fragment_missing')
        self.assertEqual(code({**inc({'include': 'parts/only'}), 'parts/only.round-240.yaml': fragment([node('x')])}), 'fallback_fragment_missing')
        self.assertEqual(code({'a.rect-800x480.yaml': screen([{'include': 'parts/only'}]), 'parts/only.round-240.yaml': fragment([node('x')])}), 'fragment_missing')
        for bad in ['../outside', '/abs', 'parts/../x', 'parts//x', 'parts/x.yaml', 'a\\b']:
            self.assertEqual(code(inc({'include': bad})), 'path_escape', bad)
        self.assertEqual(code(inc({'include': 'parts/x', 'extra': 1})), 'unknown_include_field')
        self.assertEqual(code(inc({'include': 5})), 'invalid_include')
        self.assertEqual(code(inc({'include': ''})), 'invalid_include')
        self.assertEqual(code({**inc({'include': 'parts/d'}), 'parts/d.yaml': fragment([node('r')])}), 'duplicate_id')
        self.assertEqual(code({'a.yaml': screen([node('dup'), node('dup')])}), 'duplicate_id')
        self.assertEqual(code({**inc({'include': 'parts/e'}), 'parts/e.yaml': fragment([{'kind': 'icon', 'id': 'e', 'asset': '../../x.png'}])}), 'path_escape')
        self.assertEqual(code({**inc({'include': 'parts/e'}), 'parts/e.yaml': 'nodes: 5\n'}), 'invalid_document')
        self.assertEqual(code({**inc({'include': 'parts/e'}), 'parts/e.yaml': 'nodes: []\nextra: 1\n'}), 'invalid_document')
        self.assertEqual(code({'a.yaml': 'schema_version: "0.1"\n'}), 'invalid_document')
        self.assertEqual(code({'a.yaml': screen([]) + 'variants: []\n'}), 'retired_field')
        self.assertEqual(code({'a.rect-0x5.yaml': screen([])}), 'invalid_file_name')
        self.assertEqual(code({'a.yaml': 'a: &x 1\n'}), 'invalid_yaml')
        self.assertEqual(code({**inc({'include': 'parts/p'}), 'parts/p.yaml': 'nodes: [\n'}), 'invalid_yaml')

    def test_ids_unique_per_output_file_not_across_files(self):
        tree = {'a.rect-320x200.yaml': screen([{'include': 'parts/h'}]), 'a.yaml': screen([{'include': 'parts/h'}]),
                'parts/h.yaml': fragment([node('same')]), 'parts/h.rect-320x200.yaml': fragment([node('same')])}
        self.assertEqual(len(sb.build(tree).files), 2)

    def test_build_is_deterministic(self):
        tree = {'a.yaml': screen([{'include': 'parts/m'}]), 'parts/m.yaml': fragment([node('m')])}
        self.assertEqual(sb.build(tree).files, sb.build(dict(reversed(list(tree.items())))).files)

    def test_header_and_compact_callback(self):
        tree = {'a.yaml': screen([node('m')]), 'b.yaml': screen([node('m')])}
        result = sb.build(tree, compact=lambda logical: logical == 'a.yaml', header='# Generated')
        self.assertTrue(result.files['a.yaml'].startswith(b'# Generated\n'))
        self.assertLess(len(result.files['a.yaml']), len(result.files['b.yaml']))
        self.assertEqual(sb.load_restricted(result.files['a.yaml']), sb.load_restricted(result.files['b.yaml']))


class CommandLine(unittest.TestCase):
    def test_jsonl_output_and_files(self):
        with tempfile.TemporaryDirectory() as directory:
            source, out = Path(directory, 'src'), Path(directory, 'out')
            (source / 'parts').mkdir(parents=True)
            (source / 'a.yaml').write_text(screen([{'include': 'parts/m'}]))
            (source / 'parts/m.yaml').write_text(fragment([node('m')]))
            output = subprocess.run([sys.executable, '-I', str(ROOT / 'tools/screen_build.py'), '--source', str(source), '--out', str(out),
                                     '--sections', str(Path(directory, 'sections.json'))], capture_output=True, text=True, check=True).stdout
            records = [json.loads(line) for line in output.splitlines()]
            self.assertEqual([record['type'] for record in records], ['artifact', 'summary'])
            self.assertEqual(records[0]['path'], 'a.yaml')
            self.assertTrue((out / 'a.yaml').is_file())
            self.assertFalse((out / 'parts').exists())
            self.assertEqual(json.loads(Path(directory, 'sections.json').read_text())['screens'][0]['logical'], 'a.yaml')

    def test_error_record_and_exit_code(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory, 'src')
            source.mkdir()
            (source / 'a.yaml').write_text(screen([{'include': 'parts/missing'}]))
            completed = subprocess.run([sys.executable, '-I', str(ROOT / 'tools/screen_build.py'), '--source', str(source), '--out', str(Path(directory, 'out'))],
                                       capture_output=True, text=True)
            self.assertEqual(completed.returncode, 1)
            record = json.loads(completed.stdout.splitlines()[0])
            self.assertEqual((record['type'], record['code']), ('error', 'fragment_missing'))


if __name__ == '__main__':
    unittest.main()
