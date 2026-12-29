#!/usr/bin/env python3
"""Exercise the Pi host's visible response to an unavailable plugin."""
import argparse
import json
import os
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--theme', type=Path, required=True)
    parser.add_argument('--workspace', type=Path, required=True)
    args = parser.parse_args()
    root = args.workspace
    interface = root / 'data/screens/src/replay'
    interface.mkdir(parents=True)
    (interface / 'interface.yaml').write_text(
        'schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Plugin fixture\n')
    (interface / 'package.yaml').write_text(
        'schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / 'home.yaml').write_text('''schema_version: "0.1"
id: plugin-replay
root:
  kind: container
  id: root
  layout: {direction: column}
  children:
    - kind: button
      id: start
      text: Start plugin
      layout: {height: 60}
      events:
        activate:
          - {kind: play_sound, tone: {frequency_hz: 600, duration_ms: 70}}
          - {kind: run_plugin, plugin_id: hello, entry: main, payload: {}}
''')
    output = root / 'frames'
    output.mkdir()
    env = os.environ.copy()
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION'):
        env.pop(key, None)
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1')
    command = [str(args.app.resolve()), '--sd', str(root), str(root / 'state'), str(output), '400', '240',
               '--theme', str(args.theme.resolve()), '--tap-id', 'start', '--key', 'Enter', '--tap-id', 'start']
    result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    assert len(frames) == 4 and not any(frame['failed_reads'] or frame['missing_assets'] for frame in frames), result.stdout
    assert all(frame['pending_count'] == frames[0]['pending_count'] for frame in frames), \
        f"Unavailable sound or plugin requests remained pending: {frames}"
    images = [(output / frame['file']).read_bytes() for frame in frames]
    assert images[0] != images[1], 'The first plugin request produced no visible feedback'
    assert images[1] != images[2], 'The plugin feedback could not be dismissed'
    assert images[2] != images[3], 'A repeated plugin request produced no visible feedback'
    print(json.dumps({'type': 'result', 'test': 'Pi unavailable plugin feedback', 'repeated_request': True}))


if __name__ == '__main__':
    main()
