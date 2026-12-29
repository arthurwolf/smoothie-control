#!/usr/bin/env python3
"""Exercise the authored Pi volume field through the Linux panel editor."""
import argparse
import json
import os
from pathlib import Path
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--theme', type=Path, required=True)
    parser.add_argument('--screen', type=Path, required=True)
    parser.add_argument('--workspace', type=Path, required=True)
    args = parser.parse_args()
    root = args.workspace
    interface = root / 'data/screens/src/replay'
    interface.mkdir(parents=True)
    (interface / 'interface.yaml').write_text('schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Volume fixture\n')
    (interface / 'package.yaml').write_text('schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / 'home.yaml').write_bytes(args.screen.read_bytes())
    state = root / 'state'
    state.mkdir()
    env = os.environ.copy()
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION'):
        env.pop(key, None)
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1')

    def run(name, steps):
        output = root / name
        output.mkdir()
        command = [str(args.app.resolve()), '--sd', str(root), str(state), str(output), '800', '1200',
                   '--theme', str(args.theme.resolve()), *steps]
        result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=90, check=False)
        if result.returncode:
            raise AssertionError(f'{name} panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
        frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
        assert frames and all(not frame['failed_reads'] for frame in frames), result.stdout
        return [(output / frame['file']).read_bytes() for frame in frames]

    before = run('edit', ['--tap-id', 'pi_sound_volume', '--key', 'Backspace', '--key', 'Backspace',
                          '--key', 'Backspace', '--text', '35', '--key', 'Enter'])[0]
    assert 'sound.volume_percent: 35' in (state / 'config.yaml').read_text()
    restored = run('restart', [])[0]
    assert restored != before, 'The restarted screen did not change after saving volume'
    print(json.dumps({'type': 'result', 'test': 'Pi authored volume editor', 'saved': 35,
                      'restart_frame_changed': True, 'displayed_value_unverified': True}))


if __name__ == '__main__':
    main()
