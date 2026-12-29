#!/usr/bin/env python3
"""Exercise the Linux app's Pi keyboard setting using isolated synthetic content."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess

SCREEN = '''schema_version: "0.1"
id: keyboard-replay
title: Keyboard replay
root:
  kind: container
  id: root
  layout: {direction: column}
  children:
    - kind: text
      id: layout
      text: unknown
      bindings: {text: 'concat(live.pi_keyboard.layout ?? "unknown", " · ", live.pi_keyboard.type ?? "unknown")'}
      layout: {height: 45}
    - kind: button
      id: french
      text: French
      layout: {height: 60}
      events:
        activate:
          - {kind: set_setting, key: pi_keyboard.layout, value: fr}
'''


def run(app, theme, folder, tap=False, authored_screen=None, icons=None):
    interface = folder / 'data/screens/src/replay'
    interface.mkdir(parents=True, exist_ok=True)
    (interface / 'interface.yaml').write_text(
        'schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Synthetic keyboard fixture\n')
    (interface / 'package.yaml').write_text(
        'schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / 'home.yaml').write_text(authored_screen.read_text() if authored_screen else SCREEN)
    if icons:
        destination = folder / 'data/screens/src/shared/device-v1/responsive/icons'
        shutil.copytree(icons, destination, dirs_exist_ok=True)
    out = folder / ('tap-output' if tap else 'boot-output')
    out.mkdir()
    env = os.environ.copy()
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION', 'SC_KEYBOARD_LAYOUT'):
        env.pop(key, None)
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1')
    size = ['800', '480'] if authored_screen else ['400', '240']
    args = [str(app), '--sd', str(folder), str(folder / 'state'), str(out), *size, '--theme', str(theme)]
    if tap:
        args += ['--tap-id', 'pi_keyboard_layout_fr' if authored_screen else 'french', '--wait', 'keyboard-save']
    result = subprocess.run(args, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'panel exited {result.returncode}: {result.stderr}')
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    if not frames or any(frame['failed_reads'] or frame['missing_assets'] for frame in frames):
        raise AssertionError(f'panel failed to render: {result.stdout} {result.stderr}')
    if tap:
        assert frames[-1]['appliance_denials'] == 1
    return (out / frames[0]['file']).read_bytes()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--theme', type=Path, required=True)
    parser.add_argument('--workspace', type=Path, required=True)
    parser.add_argument('--screen', type=Path)
    parser.add_argument('--icons', type=Path)
    args = parser.parse_args()
    root = args.workspace
    fresh = root / 'fresh'
    before = run(args.app.resolve(), args.theme.resolve(), fresh, tap=True)
    record = fresh / 'state/pi-keyboard-layout'
    assert not record.exists()
    # Persisted layout loading is independent of the scripted-input denial.
    record.parent.mkdir(exist_ok=True)
    record.write_bytes(b'fr\n')
    restarted = run(args.app.resolve(), args.theme.resolve(), fresh)
    reference = root / 'reference'
    (reference / 'state').mkdir(parents=True)
    (reference / 'state/pi-keyboard-layout').write_bytes(b'fr\n')
    expected = run(args.app.resolve(), args.theme.resolve(), reference)
    assert restarted == expected and restarted != before
    bad = root / 'invalid'
    (bad / 'state').mkdir(parents=True)
    (bad / 'state/pi-keyboard-layout').write_bytes(b'invalid\n')
    invalid_start = run(args.app.resolve(), args.theme.resolve(), bad, tap=True)
    assert invalid_start != before
    assert (bad / 'state/pi-keyboard-layout').read_bytes() == b'invalid\n'
    if bool(args.screen) != bool(args.icons):
        parser.error('--screen and --icons must be provided together')
    if args.screen:
        authored = root / 'authored'
        run(args.app.resolve(), args.theme.resolve(), authored, tap=True,
            authored_screen=args.screen, icons=args.icons)
        assert not (authored / 'state/pi-keyboard-layout').exists()
    print(json.dumps({'type': 'result', 'test': 'Pi keyboard layout app replay', 'scripted_write_denied': True,
                      'restart_verified': True, 'invalid_record_preserved': True,
                      'copied_screen_denied': bool(args.screen)}))


if __name__ == '__main__':
    main()
