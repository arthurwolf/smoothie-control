#!/usr/bin/env python3
"""Exercise a setting save, restart, and a refused destination in the Pi host."""
import argparse
import fcntl
import select
import time
import json
import os
from pathlib import Path
import subprocess

SCREEN = '''schema_version: "0.1"
id: settings-replay
root:
  kind: container
  id: root
  layout: {direction: column}
  children:
    - kind: text
      id: value
      text: unknown
      bindings: {text: 'concat("Brightness ", settings.display.brightness)'}
      layout: {height: 45}
    - kind: button
      id: change
      text: Change
      layout: {height: 60}
      events:
        activate:
          - {kind: set_setting, key: display.brightness, value: 30}
'''
SELECT_SCREEN = SCREEN.replace('key: display.brightness, value: 30', 'key: interface.select, value: "sd:target"')
LEGACY_HOSTNAME_SCREEN = SCREEN.replace('key: display.brightness, value: 30', 'key: network.hostname, value: "legacy-name"')
EDITOR_SCREEN = '''schema_version: "0.1"
id: editor-replay
root:
  kind: container
  id: root
  layout: {direction: column}
  children:
    - {kind: text_input, id: entry, value: "", layout: {height: 45}}
    - kind: button
      id: save
      text: Save
      enabled_when: '(screen.draft_entry ?? "") == "testpass12"'
      layout: {height: 60}
      events:
        activate:
          - {kind: set_setting, key: display.brightness, value: 30}
'''


def replace_after_load(command, env, root, out, change_pack=False, install_pack=False):
    # The uncompressed first frame cannot fit in this pipe. The host has
    # loaded the menu, but cannot dispatch the scripted tap until we drain it.
    pipe = out / 'frame-00.png'
    os.mkfifo(pipe)
    with os.fdopen(os.open(pipe, os.O_RDONLY | os.O_NONBLOCK), 'rb', buffering=0) as reader:
        assert fcntl.fcntl(reader, fcntl.F_SETPIPE_SZ, 4096) < 400 * 240 * 3
        with subprocess.Popen(command, env=env, text=True, stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE) as process:
            try:
                deadline = time.monotonic() + 90
                if not select.select([reader], [], [], 90)[0]:
                    raise TimeoutError("No panel frame before storage replacement")
                if install_pack:
                    (root / "incoming").rename(root / "data/screens/src/target")
                elif change_pack:
                    # Keep a valid, renderable pack at the same path. Selection
                    # must fail on the changed offer, not on a missing file.
                    metadata = root / "data/screens/src/target/interface.yaml"
                    original = metadata.read_text()
                    revised = original.replace("title: Target", "title: Other")
                    assert revised != original
                    metadata.write_text(revised)
                else:
                    (root / 'state').rename(root / 'original')
                    (root / 'replacement').rename(root / 'state')
                first = bytearray()
                while select.select([reader], [], [], max(0, deadline - time.monotonic()))[0]:
                    chunk = reader.read(65536)
                    if not chunk:
                        break
                    first.extend(chunk)
                else:
                    raise TimeoutError("Incomplete panel frame during storage replacement")
                stdout, stderr = process.communicate(timeout=90)
            finally:
                if process.poll() is None:
                    process.kill()
                    process.wait()
    assert len(first) > 400 * 240 * 3
    pipe.unlink()
    pipe.write_bytes(first)
    return subprocess.CompletedProcess(command, process.returncode, stdout, stderr)


def run(app, theme, root, tap, selection=False, screen=None, steps=None, damaged_target=False,
        replace_storage=False, expected_screen=None, change_pack=False, *, semantic_frames=None):
    interface = root / 'data/screens/src/replay'
    interface.mkdir(parents=True, exist_ok=True)
    (interface / 'interface.yaml').write_text(
        'schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Settings fixture\n')
    (interface / 'package.yaml').write_text(
        'schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / 'home.yaml').write_text(screen or (SELECT_SCREEN if selection else SCREEN))
    if selection:
        target = root / 'data/screens/src/target'
        target.mkdir(parents=True, exist_ok=True)
        (target / 'interface.yaml').write_text(
            'schema_version: "0.1"\nid: target\ntitle: Target\ndescription: Selection fixture\n')
        (target / 'package.yaml').write_text(
            'schema_version: "0.1"\npackage_id: target\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
        (target / 'home.yaml').write_text(
            'schema_version: "0.1"\nid: target\nroot: {kind: text, id: target, text: Target}\n')
        if damaged_target:
            if damaged_target in ("missing-icon", "invalid-icon"):
                (target / 'home.yaml').write_text(
                    'schema_version: "0.1"\nid: target\nroot: {kind: icon, id: example, asset: icon.png}\n')
                if damaged_target == "invalid-icon":
                    (target / "icon.png").write_bytes(b"not an image")
            elif damaged_target in ("startup-setting", "startup-plugin"):
                action = ("kind: set_setting, key: display.brightness, value: 5"
                          if damaged_target == "startup-setting" else
                          "kind: run_plugin, plugin_id: hello, entry: main, payload: {}")
                with (target / 'home.yaml').open('a') as entry:
                    entry.write("on_enter: [{" + action + "}]\n")
            elif damaged_target == "unavailable":
                with (target / 'home.yaml').open('a') as entry:
                    entry.write("requires: 'false'\n")
            elif damaged_target == "theme":
                with (target / 'home.yaml').open('a') as entry:
                    entry.write("theme: absent.yaml\n")
            else:
                (target / 'home.yaml').write_text('schema_version: "0.1"\nid: damaged\n')
    out = root / ('tap-output' if tap else 'boot-output')
    out.mkdir()
    env = os.environ.copy()
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION'):
        env.pop(key, None)
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1')
    if semantic_frames is not None:
        env['SC_PI_TEST_SEMANTICS'] = '1'
    command = [str(app), '--sd', str(root), str(root / 'state'), str(out), '400', '240',
               '--theme', str(theme)]
    if tap:
        command += ['--tap-id', 'change']
    if steps:
        command += steps
    if replace_storage or change_pack:
        result = replace_after_load(command, env, root, out, change_pack)
    else:
        result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    if not frames or any(frame['failed_reads'] or frame['missing_assets'] for frame in frames):
        raise AssertionError(f'panel failed to render: {result.stdout} {result.stderr}')
    if semantic_frames is not None:
        reports = [json.loads(line.partition(' ')[2]) for line in result.stdout.splitlines()
                   if line.startswith('SC_TEST_FRAME ')]
        if len(reports) != len(frames) or any(row['truncated'] for row in reports):
            raise AssertionError('Incomplete semantic frames in settings replay')
        semantic_frames.extend(reports)
    if expected_screen is not None:
        actual = bytes.fromhex(frames[-1]['screen_id_hex']).decode()
        assert actual == expected_screen, (root, expected_screen, actual)
    return [(out / frame['file']).read_bytes() for frame in frames]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--theme', type=Path, required=True)
    parser.add_argument('--workspace', type=Path, required=True)
    args = parser.parse_args()
    app, theme = args.app.resolve(), args.theme.resolve()
    for mode in ('replace', 'push'):
        navigation = args.workspace / ('keyboard-' + mode)
        child = navigation / 'data/screens/src/replay/child.yaml'
        child.parent.mkdir(parents=True)
        child.write_text(SCREEN.replace('settings-replay', 'decoy').replace('text: Change', 'text: Back'))
        home = SCREEN.replace('kind: set_setting, key: display.brightness, value: 30',
                              f'kind: navigate, target: child.yaml, mode: {mode}')
        views = run(app, theme, navigation, True, screen=home, steps=['--key', 'Escape'],
                    expected_screen='settings-replay')
        assert len(views) == 3 and views[1] != views[0]
        record = navigation / 'state/config.yaml'
        assert not record.exists() or 'display.brightness: 30' not in record.read_text()
    good = args.workspace / 'good'
    frames = run(app, theme, good, True)
    assert 'display.brightness: 30' in (good / 'state/config.yaml').read_text()
    reference = args.workspace / 'reference'
    (reference / 'state').mkdir(parents=True)
    (reference / 'state/config.yaml').write_text('display.brightness: 30\n')
    restarted = run(app, theme, good, False)[0]
    assert restarted == run(app, theme, reference, False)[0] and restarted != frames[0]
    bad = args.workspace / 'blocked'
    (bad / 'state/config.yaml').mkdir(parents=True)
    failed = run(app, theme, bad, True)
    assert (bad / 'state/config.yaml').is_dir()
    assert failed[0] != failed[-1], 'The blocked-save screen did not change'
    corrupt = args.workspace / 'corrupt'
    (corrupt / 'state').mkdir(parents=True)
    record = corrupt / 'state/config.yaml'
    invalid_document = 'display.brightness: 50\nsound.enabled: invalid\n'
    record.write_text(invalid_document)
    assert run(app, theme, corrupt, False)[0] == frames[0], 'A partial invalid record changed the applied setting'
    run(app, theme, corrupt, True)
    assert record.read_text() == invalid_document
    fifo = args.workspace / 'fifo'
    (fifo / 'state').mkdir(parents=True)
    os.mkfifo(fifo / 'state/config.yaml')
    run(app, theme, fifo, True)
    assert (fifo / 'state/config.yaml').is_fifo()
    unsolicited = args.workspace / 'unsolicited'
    (unsolicited / 'state').mkdir(parents=True)
    choice = unsolicited / 'state/interface'
    choice.write_text('v2:sd:replay\n')
    entry = SCREEN.replace('root:', 'on_enter:\n  - {kind: set_setting, key: interface.select, value: "sd:target"}\nroot:', 1)
    # Exercise runtime navigation. The separate boot trial already rejects
    # an interface that asks to switch itself from its entry screen.
    child = unsolicited / "data/screens/src/replay/child.yaml"
    child.parent.mkdir(parents=True)
    child.write_text(entry.replace("settings-replay", "unsolicited-selection"))
    navigation = SCREEN.replace("kind: set_setting, key: display.brightness, value: 30",
                                "kind: navigate, target: child.yaml, mode: push")
    run(app, theme, unsolicited, True, selection=True, screen=navigation, expected_screen="unsolicited-selection")
    assert choice.read_text() == 'v2:sd:replay\n', 'Entry action replaced the selected interface'
    selected = args.workspace / 'selected'
    before = run(app, theme, selected, True, selection=True, expected_screen='target')[0]
    assert (selected / 'state/interface').read_text() == 'v2:sd:target\n'
    assert run(app, theme, selected, False, selection=True, expected_screen='target')[0] != before
    for selection in (False, True):
        root = args.workspace / ('replace-interface' if selection else 'replace-settings')
        for folder in ('state', 'replacement'):
            directory = root / folder
            directory.mkdir(parents=True)
            (directory / 'interface').write_text('v2:sd:replay\n')
            (directory / 'config.yaml').write_text('display.brightness: 50\n')
        run(app, theme, root, True, selection=selection, replace_storage=True)
        for folder in ('original', 'state'):
            assert (root / folder / 'interface').read_text() == 'v2:sd:replay\n'
            assert (root / folder / 'config.yaml').read_text() == 'display.brightness: 50\n'
    replaced_pack = args.workspace / "pack-changed-after-display"
    (replaced_pack / "state").mkdir(parents=True)
    choice = replaced_pack / "state/interface"
    choice.write_text("v2:sd:replay\n")
    run(app, theme, replaced_pack, True, selection=True, change_pack=True, expected_screen="settings-replay")
    assert choice.read_text() == "v2:sd:replay\n"
    assert "title: Other" in (replaced_pack / "data/screens/src/target/interface.yaml").read_text()
    selection_blocked = args.workspace / 'selection-blocked'
    (selection_blocked / 'state/interface').mkdir(parents=True)
    run(app, theme, selection_blocked, True, selection=True)
    assert (selection_blocked / 'state/interface').is_dir()
    for name, contents in (("future", "v3:sd:printer\n"), ("empty", ""), ("partial", "pi:choose-inter")):
        invalid = args.workspace / ("selection-" + name)
        (invalid / "state").mkdir(parents=True)
        record = invalid / "state/interface"
        record.write_text(contents)
        run(app, theme, invalid, True, selection=True)
        assert record.read_text() == contents, "Unexpected interface record replacement"
    for defect in ("invalid", "theme", "unavailable", "missing-icon", "invalid-icon",
                   "startup-setting", "startup-plugin"):
        damaged = args.workspace / ("damaged-target-" + defect)
        (damaged / 'state').mkdir(parents=True)
        (damaged / 'state/interface').write_text('v2:sd:replay\n')
        if defect.startswith("startup-"):
            (damaged / 'state/config.yaml').write_text('display.brightness: 50\n')
        original = run(app, theme, damaged, True, selection=True,
                       damaged_target=defect, expected_screen='settings-replay')[0]
        assert (damaged / 'state/interface').read_text() == 'v2:sd:replay\n'
        assert run(app, theme, damaged, False, selection=True,
                   damaged_target=defect, expected_screen='settings-replay')[0] == original
        if defect.startswith("startup-"):
            assert (damaged / 'state/config.yaml').read_text() == 'display.brightness: 50\n'
        # A previously selected pack can also become unreadable between boots.
        fallback = args.workspace / ('damaged-at-boot-' + defect)
        (fallback / 'state').mkdir(parents=True)
        if defect.startswith("startup-"):
            (fallback / 'state/config.yaml').write_text('display.brightness: 50\n')
        record = fallback / 'state/interface'
        record.write_text('v2:sd:target\n')
        assert run(app, theme, fallback, False, selection=True,
                   damaged_target=defect, expected_screen='settings-replay')[0] == original
        assert record.read_text() == 'v2:sd:target\n'
        if defect.startswith("startup-"):
            assert (fallback / 'state/config.yaml').read_text() == 'display.brightness: 50\n'
    factory = args.workspace / "factory"
    (factory / "state").mkdir(parents=True)
    (factory / "state/interface").write_text("pi:choose-interface\n")
    shared = factory / "data/screens/src/shared/device-v1/responsive"
    shared.mkdir(parents=True)
    (shared / "pi-first-boot.yaml").write_text(SELECT_SCREEN)
    choices = run(app, theme, factory, True, selection=True, screen=SCREEN)
    assert (factory / "state/interface").read_text() == "v2:sd:target\n"
    assert choices[0] != choices[-1]
    assert run(app, theme, factory, False, selection=True, screen=SCREEN)[0] == choices[-1]
    editor = args.workspace / 'keyboard-editor'
    run(app, theme, editor, False, screen=EDITOR_SCREEN,
        steps=['--tap-id', 'entry', '--text', 'testpass12', '--key', 'Enter', '--tap-id', 'save'])
    assert 'display.brightness: 30' in (editor / 'state/config.yaml').read_text()
    legacy = args.workspace / 'legacy-hostname'
    (legacy / 'state').mkdir(parents=True)
    legacy_record = legacy / 'state/config.yaml'
    legacy_record.write_text('network.hostname: old-name\n')
    legacy_frames = run(app, theme, legacy, True, screen=LEGACY_HOSTNAME_SCREEN)
    assert legacy_record.read_text() == 'network.hostname: old-name\n'
    assert legacy_frames[0] != legacy_frames[-1], 'The legacy hostname rejection produced no visible feedback'
    print(json.dumps({'type': 'result', 'test': 'Pi settings persistence',
                      'restart_verified': True, 'blocked_destination_preserved': True,
                      'corrupt_and_fifo_preserved': True, 'blocked_screen_changed': True,
                      'interface_entry_write_denied': True, 'interface_selection_restart': True, 'blocked_interface_preserved': True,
                      'rejected_interface_defects': 5, 'startup_fallback_defects': 5,
                      'touch_opened_keyboard_editor': True,
                      'legacy_hostname_preserved_and_rejected': True,
                      'feedback_text_unverified': True}))


if __name__ == '__main__':
    main()
