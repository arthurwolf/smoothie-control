"""Run the screen-authoring suite in one isolated job on the approved runner."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'firmware/tools'))
from content_tree import read_snapshot

SUITES = (
    'tools/test_inventory_coverage.py',
    'tools/test_authoring_checks.py',
    'tools/test_architecture.py',
    'tools/test_inventory_command.py',
    'tools/test_inventory_counts.py',
    'tools/test_inventory_evidence.py',
    'tools/test_screen_inventory.py',
    'tools/test_pi_action_inventory.py',
    'tools/test_panel_index.py',
    'firmware/tests/tooling/test_audit_sd_links.py',
    'firmware/tests/tooling/test_shared_screen_authoring.py',
    'firmware/tests/tooling/test_embedded_shared_screens.py',
)
# These are the native files inspected as text by pi_action_inventory.py.
# Unrelated renderer edits during the scan must not invalidate route evidence.
PI_INPUTS = (
    'contracts/native/include/smoothie_control/contracts.hpp',
    'contracts/native/include/smoothie_control/input_availability.hpp',
    'firmware/components/sc_platform/storage/favorite_editor.cpp',
    'firmware/components/sc_platform/storage/gesture_editor.cpp',
    'firmware/components/sc_platform/system/settings_store.cpp',
    'native/core/src/bindings.cpp',
    'native/core/src/utility_routes.hpp',
    'native/host-linux/plugins/guest_channel.hpp',
    'native/host-linux/plugins/guest_runner.cpp',
    'native/host-linux/plugins/panel_plugin.cpp',
    'native/host-linux/src/frame_dump.cpp',
    'native/host-linux/src/machine_session.cpp',
    'native/host-linux/src/machine_worker.cpp',
    'native/host-linux/src/operator_control_policy.hpp',
    'native/host-linux/src/pi_favorites.cpp',
    'native/host-linux/src/pi_gestures.cpp',
    'native/host-linux/src/pi_orientation.hpp',
    'native/host-linux/src/sd_host.cpp',
    'native/machine/src/machine_service.cpp',
    'native/machine/src/probe_channel.cpp',
)

INPUTS = (
    *SUITES, 'tools/inventory_coverage.py',
    *PI_INPUTS,
    'tools/authoring_checks.py', 'tools/inventory_counts.py', 'tools/inventory_evidence.py',
    'tools/screen_inventory.py', 'tools/screen_packages.py', 'tools/pi_action_inventory.py',
    'tools/index_panel_research.py', 'firmware/tools/content_tree.py',
    'firmware/tools/audit_sd_links.py', 'firmware/tools/embed_demo.py',
    'examples/interface-sets', 'examples/shared-screens', 'demos/3d-printer', 'demos/plugin-hello',
    'assets/icons/tabler/png', 'contracts/components/registry.json', 'contracts/types/machine_catalog.json',
    'docs/research/panel-research/data', 'docs/research/panel-research/comparative-synthesis.md',
)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def snapshot(root, sources, *, destination=None):
    hashes = {}
    for source in sources:
        target = root / source
        if target.is_symlink():
            raise ValueError(f'Linked input: {source}')
        paths = sorted(target.rglob('*')) if target.is_dir() else [target]
        for path in paths:
            relative = path.relative_to(root)
            if '__pycache__' in relative.parts or path.suffix == '.pyc':
                continue
            if path.is_symlink():
                raise ValueError(f'Linked input: {relative}')
            if path.is_file():
                if destination is None:
                    hashes[relative.as_posix()] = digest(path)
                    continue
                if path.resolve(strict=True) != path:
                    raise ValueError(f'Linked input: {relative}')
                data = read_snapshot(path, path.lstat())
                copy = destination / relative
                copy.parent.mkdir(parents=True, exist_ok=True)
                with copy.open('xb') as stream:
                    stream.write(data)
                hashes[relative.as_posix()] = hashlib.sha256(data).hexdigest()
            elif not path.is_dir():
                raise ValueError(f'Missing or irregular input: {relative}')
    return hashes


def changes(before, after):
    return sorted(key for key in before.keys() | after.keys() if before.get(key) != after.get(key))


def new_run(parent):
    parent = parent.resolve(strict=True)
    if parent.is_relative_to(ROOT) or not (parent / '.scratch-reaper').is_file():
        raise ValueError('SC_VALIDATION_SCRATCH must be marked and outside the project')
    run = Path(tempfile.mkdtemp(prefix='authoring-', dir=parent))
    (run / '.scratch-reaper').touch()
    return run


def emit(kind, **fields):
    print(json.dumps(dict(type=kind, **fields)), flush=True)


def suite_result(text):
    """An empty or skipped suite must not turn a zero exit into a complete result."""
    count = re.search(r'^Ran ([0-9]+) tests? in ', text, re.M)
    if not count or not int(count[1]):
        return dict(tests=0, outcome='failed', reason='No test count')
    if not text.rstrip().endswith('\nOK'):
        return dict(tests=int(count[1]), outcome='failed', reason='Suite did not finish with an unconditional OK')
    return dict(tests=int(count[1]))


def save_result(run, result):
    with (run / 'commands.jsonl').open('a', encoding='utf-8') as stream:
        stream.write(json.dumps(result) + '\n')
    emit('result', **result)


def execute(run, name, args, *, root=ROOT):
    output = run / (name + '.jsonl')
    errors = run / (name + '.stderr')
    env = dict(os.environ, SC_VALIDATION_SCRATCH=str(run), TMPDIR=str(run), PYTHONDONTWRITEBYTECODE='1')
    with output.open('xb') as stdout, errors.open('xb') as stderr:
        code = subprocess.run([sys.executable, '-B', *args], cwd=root, env=env,
                              stdout=stdout, stderr=stderr).returncode
    result = dict(name=name, args=args, expected=0, exit_code=code,
                  outcome='passed' if code == 0 else 'failed',
                  stdout=output.name, stdout_sha256=digest(output),
                  stderr=errors.name, stderr_sha256=digest(errors))
    if args[0] in SUITES:
        result.update(suite_result(errors.read_text(encoding='utf-8', errors='replace')))
    save_result(run, result)
    return result


def batch(run, *, execute):
    records = []
    for script in SUITES:
        records.append(execute(run, Path(script).stem, [script, '-v']))
    records.append(execute(run, 'links', ['firmware/tools/audit_sd_links.py']))
    records.append(execute(run, 'panels', ['tools/index_panel_research.py', '--output', str(run / 'panels.json')]))
    query = ['tools/screen_inventory.py', '--components', '--details', '--locate', 'axis_jog_steps']
    components = execute(run, 'components', query)
    pi = execute(run, 'pi', ['tools/pi_action_inventory.py'])
    records.extend([components, pi])
    if components['outcome'] == 'passed':
        records.append(execute(run, 'coverage', ['tools/inventory_coverage.py', str(run / components['stdout'])]))
    else:
        blocked = dict(name='coverage', outcome='blocked', reason='Missing component inventory')
        records.append(blocked)
        save_result(run, blocked)
    if components['outcome'] == pi['outcome'] == 'passed':
        records.append(execute(run, 'replay', ['tools/inventory_evidence.py',
                                               '--components', str(run / components['stdout']),
                                               '--pi', str(run / pi['stdout'])]))
    else:
        blocked = dict(name='replay', outcome='blocked', reason='Missing successful inventory')
        records.append(blocked)
        save_result(run, blocked)
    return records


def main():
    from functools import partial
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--freeze', action='store_true', help='Test a hash-checked copy of the declared inputs')
    args = parser.parse_args()
    try:
        if not os.environ.get('SC_VALIDATION_SCRATCH'):
            raise ValueError('Missing SC_VALIDATION_SCRATCH')
        run = new_run(Path(os.environ['SC_VALIDATION_SCRATCH']))
        emit('artifact', path=str(run))
        source = run / 'source' if args.freeze else ROOT
        before = snapshot(ROOT, INPUTS, destination=source if args.freeze else None)
        (run / 'inputs.json').write_text(json.dumps(before, sort_keys=True))
        results = batch(run, execute=partial(execute, root=source))
        drift = changes(before, snapshot(source, INPUTS))
        errors = [record['name'] for record in results if record['outcome'] != 'passed']
        summary = dict(changed=drift, unsuccessful=errors, commands=len(results), frozen=args.freeze,
                       tests_run=sum(r.get('tests', 0) for r in results),
                       outcome='failed' if errors else 'stale' if drift else 'passed',
                       input_sha256=digest(run / 'inputs.json'))
        (run / 'results.json').write_text(json.dumps(dict(summary=summary, results=results), indent=2))
        emit('summary', **summary)
        return int(bool(errors or drift))
    except (ValueError, OSError) as exc:
        emit('error', error=str(exc))
        return 1


if __name__ == '__main__':
    sys.exit(main())
