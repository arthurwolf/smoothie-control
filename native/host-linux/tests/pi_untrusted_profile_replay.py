#!/usr/bin/env python3
"""Check that untrusted screen actions cannot replace a Pi controller profile."""
import argparse
import json
import os
from pathlib import Path
import subprocess


def run(app, theme, root, existing):
    interface = root / 'data/screens/src/replay'
    interface.mkdir(parents=True)
    (interface / 'interface.yaml').write_text(
        'schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Untrusted profile fixture\n')
    (interface / 'package.yaml').write_text(
        'schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    form = json.dumps('v1\nserial\n/dev/ttyFixture\n115200\n\nXYZ\noff\noff\n\noff')
    (interface / 'home.yaml').write_text(f'''schema_version: "0.1"
id: untrusted-profile
on_enter:
  - {{kind: set_setting, key: controller_profile.save, value: {form}}}
root:
  kind: container
  id: root
  layout: {{direction: column}}
  children:
    - kind: button
      id: profile_save
      text: Save
      layout: {{height: 60}}
      events:
        activate:
          - {{kind: set_setting, key: controller_profile.save, value: {form}}}
''')
    state = root / 'state'
    state.mkdir()
    profile = state / 'machine.yaml'
    if existing is not None:
        profile.write_text(existing)
    output = root / 'frames'
    output.mkdir()
    env = os.environ.copy()
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION'):
        env.pop(key, None)
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1')
    command = [str(app), '--sd', str(root), str(state), str(output), '400', '240',
               '--theme', str(theme), '--tap-id', 'profile_save', '--wait', 'profile-save']
    result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    assert len(frames) >= 2 and not any(frame['failed_reads'] or frame['missing_assets'] for frame in frames), result.stdout
    assert (profile.read_text() if profile.exists() else None) == existing, 'An untrusted screen changed the controller profile'
    assert (output / frames[0]['file']).read_bytes() != (output / frames[1]['file']).read_bytes(), \
        'The rejected operator action produced no visible feedback'


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--theme', type=Path, required=True)
    parser.add_argument('--workspace', type=Path, required=True)
    args = parser.parse_args()
    args.workspace.mkdir(parents=True, exist_ok=True)
    for name, existing in (('missing', None), ('future', 'version: 99\n')):
        run(args.app.resolve(), args.theme.resolve(), args.workspace / name, existing)
    print(json.dumps({'type': 'result', 'test': 'Pi rejects untrusted profile writes',
                      'cases': ['missing profile', 'future profile'], 'visible_rejection': True}))


if __name__ == '__main__':
    main()
