"""Shared SD members stay physical singletons while packages pin their bytes."""
import hashlib
import importlib.util
import os
import tempfile
import unittest
from unittest.mock import patch
from pathlib import Path
import yaml

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('build_sd_content', ROOT / 'firmware/tools/build_sd_content.py')
stager = importlib.util.module_from_spec(spec)
spec.loader.exec_module(stager)
SCRATCH = Path(os.environ.get('SC_VALIDATION_SCRATCH', '/media/arthur/tmp/smoothie-shared-screen-tests'))


class SharedScreenStaging(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if 'SC_VALIDATION_SCRATCH' not in os.environ:
            if not Path('/media/arthur/tmp').is_mount():
                raise RuntimeError('Scratch disk is not mounted; set SC_VALIDATION_SCRATCH to a marked scratch directory')
            SCRATCH.mkdir(exist_ok=True)
            (SCRATCH / '.scratch-reaper').touch()
        if not SCRATCH.is_dir() or not (SCRATCH / '.scratch-reaper').is_file():
            raise RuntimeError('SC_VALIDATION_SCRATCH must name an existing marked scratch directory')

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir=SCRATCH)
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.common = self.root / 'source-shared'
        self.common.mkdir()
        self.relative = 'device-v1/responsive/wifi.yaml'
        member = self.common / self.relative
        member.parent.mkdir(parents=True)
        member.write_bytes(b'schema_version: "0.1"\n')

    def package(self, name, path=None, digest=None):
        source = self.root / name
        source.mkdir()
        data = (self.common / self.relative).read_bytes()
        manifest = {'package_id': name, 'files': [{'path': path or 'shared/' + self.relative,
                    'byte_length': len(data), 'sha256': digest or hashlib.sha256(data).hexdigest()}]}
        (source / 'package.yaml').write_text(yaml.safe_dump(manifest))
        return source

    def stage(self, source):
        return stager.stage_package(source, self.root / 'sd/interfaces' / source.name,
                                    shared_source=self.common, shared_target=self.root / 'sd/shared')

    def test_two_interfaces_share_one_physical_member(self):
        for name in ('printer', 'cnc'):
            self.stage(self.package(name))
            self.assertFalse((self.root / 'sd/interfaces' / name / 'shared').exists())
        self.assertEqual(len(list((self.root / 'sd/shared').rglob('*.yaml'))), 1)
        self.assertEqual((self.root / 'sd/shared' / self.relative).read_bytes(),
                         (self.common / self.relative).read_bytes())

    def test_case_colliding_manifest_members_are_rejected_before_writes(self):
        source = self.package('case-local')
        (source / 'A.yaml').write_bytes(b'x')
        (source / 'a.yaml').write_bytes(b'x')
        manifest = yaml.safe_load((source / 'package.yaml').read_text())
        manifest['files'] = [{'path': name, 'byte_length': 1, 'sha256': hashlib.sha256(b'x').hexdigest()}
                             for name in ('A.yaml', 'a.yaml')]
        (source / 'package.yaml').write_text(yaml.safe_dump(manifest))
        with self.assertRaisesRegex(ValueError, '[Cc]as[eE]|[Cc]ollision'):
            self.stage(source)
        self.assertFalse((self.root / 'sd/interfaces/case-local').exists())

    def test_shared_case_alias_cannot_create_a_second_physical_library(self):
        self.stage(self.package('printer'))
        upper = self.common / 'Device-v1/responsive/wifi.yaml'
        upper.parent.mkdir(parents=True)
        upper.write_bytes((self.common / self.relative).read_bytes())
        source = self.package('case-shared', path='shared/Device-v1/responsive/wifi.yaml')
        with self.assertRaisesRegex(ValueError, '[Cc]as[eE]|[Cc]ollision'):
            self.stage(source)
        self.assertFalse((self.root / 'sd/interfaces/case-shared').exists())

    def test_manifest_publishes_the_validated_snapshot_after_dependencies(self):
        source = self.package('snapshot')
        original = (source / 'package.yaml').read_bytes()
        read_bytes = Path.read_bytes
        dependency = self.common / self.relative
        def mutate_manifest(path):
            data = read_bytes(path)
            if path == dependency:
                (source / 'package.yaml').write_bytes(b'package_id: changed-after-validation\n')
            return data
        with patch.object(Path, 'read_bytes', mutate_manifest):
            self.stage(source)
        self.assertEqual((self.root / 'sd/interfaces/snapshot/package.yaml').read_bytes(), original)

    def test_failed_dependency_write_does_not_publish_a_manifest(self):
        source = self.package('write-failure')
        write_bytes = Path.write_bytes
        def fail_shared(path, data):
            if path == self.root / 'sd/shared' / self.relative:
                raise OSError('simulated dependency write failure')
            return write_bytes(path, data)
        with patch.object(Path, 'write_bytes', fail_shared):
            with self.assertRaisesRegex(OSError, 'simulated'):
                self.stage(source)
        self.assertFalse((self.root / 'sd/interfaces/write-failure/package.yaml').exists())

    def test_inventory_file_directory_collisions_reject_before_publication(self):
        source = self.package('prefix-collision')
        manifest_path = source / 'package.yaml'
        manifest = yaml.safe_load(manifest_path.read_bytes())
        member = manifest['files'][0]
        for paths in ([member['path'], member['path'] + '/child.yaml'],
                      [member['path'] + '/child.yaml', member['path']]):
            with self.subTest(paths=paths):
                manifest['files'] = [{**member, 'path': path} for path in paths]
                manifest_path.write_text(yaml.safe_dump(manifest))
                with self.assertRaisesRegex(ValueError, '[Cc]ollision'):
                    self.stage(source)
                self.assertFalse((self.root / 'sd/interfaces/prefix-collision').exists())

    def test_logical_path_text_matches_runtime_limits(self):
        for path in ('/'.join(['é' * 100] * 6), 'bad\ud800.yaml'):
            with self.subTest(path=repr(path)):
                with self.assertRaisesRegex(ValueError, 'Invalid content path'):
                    stager.safe_member(self.common, path)

    def test_linked_manifest_is_rejected_before_package_publication(self):
        source = self.package('linked-manifest')
        manifest = source / 'package.yaml'
        outside = self.root / 'outside-manifest.yaml'
        outside.write_bytes(manifest.read_bytes())
        manifest.unlink()
        manifest.symlink_to(outside)
        with self.assertRaisesRegex(ValueError, 'Symlink'):
            self.stage(source)
        self.assertFalse((self.root / 'sd/interfaces/linked-manifest').exists())

    def test_changed_shared_bytes_fail_before_package_is_written(self):
        source = self.package('laser', digest='0' * 64)
        with self.assertRaisesRegex(ValueError, 'match'):
            self.stage(source)
        self.assertFalse((self.root / 'sd/interfaces/laser').exists())

    def test_traversal_never_reads_outside_shared_root(self):
        with self.assertRaisesRegex(ValueError, 'path'):
            self.stage(self.package('lathe', path='shared/../outside.yaml'))

    def test_missing_shared_member_does_not_create_package(self):
        source = self.package('plotter')
        (self.common / self.relative).unlink()
        with self.assertRaises((ValueError, FileNotFoundError)):
            self.stage(source)
        self.assertFalse((self.root / 'sd/interfaces/plotter').exists())


if __name__ == '__main__':
    unittest.main()
