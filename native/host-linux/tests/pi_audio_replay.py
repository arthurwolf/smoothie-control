#!/usr/bin/env python3
"""Exercise Pi audio effects with an isolated PCM capture player."""
import argparse
import json
import os
from pathlib import Path
import struct
import subprocess


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--player', type=Path, required=True)
    parser.add_argument('--theme', type=Path, required=True)
    parser.add_argument('--workspace', type=Path, required=True)
    args = parser.parse_args()
    root = args.workspace
    interface = root / 'data/screens/src/replay'
    interface.mkdir(parents=True)
    (interface / 'interface.yaml').write_text('schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Audio fixture\n')
    (interface / 'package.yaml').write_text('schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / 'home.yaml').write_text('''schema_version: "0.1"
id: audio-replay
root:
  kind: container
  id: root
  layout: {direction: column}
  children:
    - kind: button
      id: tone
      text: Tone
      layout: {height: 60}
      events:
        activate:
          - {kind: play_sound, tone: {frequency_hz: 600, duration_ms: 70}}
    - kind: button
      id: asset
      text: Asset
      layout: {height: 60}
      events:
        activate:
          - {kind: play_sound, asset: beep.wav}
    - kind: button
      id: maximum
      text: Maximum
      layout: {height: 60}
      events:
        activate:
          - {kind: play_sound, asset: maximum.wav}
''')
    (interface / 'beep.wav').write_bytes(b'RIFF' + struct.pack('<I', 40) + b'WAVEfmt ' +
        struct.pack('<IHHIIHH', 16, 1, 1, 44100, 88200, 2, 16) + b'data' + struct.pack('<Ihh', 4, -1000, 1000))
    samples = struct.pack('<hh', -1000, 1000) * (48000 * 10)
    (interface / 'maximum.wav').write_bytes(b'RIFF' + struct.pack('<I', 36 + len(samples)) + b'WAVEfmt ' +
        struct.pack('<IHHIIHH', 16, 1, 2, 48000, 192000, 4, 16) + b'data' + struct.pack('<I', len(samples)) + samples)
    state = root / 'state'
    state.mkdir()
    (state / 'config.yaml').write_text('sound.enabled: true\n')
    output = root / 'frames'
    output.mkdir()
    capture = root / 'captured.pcm'
    env = os.environ.copy()
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION'):
        env.pop(key, None)
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1', SC_HOST_TEST_AUDIO_PLAYER=str(args.player.resolve()),
               SC_AUDIO_TEST_CAPTURE=str(capture.resolve()))
    command = [str(args.app.resolve()), '--sd', str(root), str(state), str(output), '400', '240',
               '--theme', str(args.theme.resolve()), '--tap-id', 'tone', '--wait', 'audio',
               '--tap-id', 'asset', '--wait', 'audio', '--tap-id', 'maximum', '--wait', 'audio']
    result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    assert frames and frames[-1]['pending_count'] == frames[0]['pending_count'], frames
    pcm = capture.read_bytes()
    assert len(pcm) == 3086 + 4 + len(samples) and any(pcm[:3086]), len(pcm)
    assert struct.unpack('<hh', pcm[3086:3090]) == (-500, 500)
    assert struct.unpack('<hh', pcm[-4:]) == (-500, 500)
    (state / 'config.yaml').write_text('sound.enabled: true\nsound.volume_percent: 50\n')
    quieter_output = root / 'frames-quieter'
    quieter_output.mkdir()
    quieter_capture = root / 'quieter.pcm'
    env['SC_AUDIO_TEST_CAPTURE'] = str(quieter_capture.resolve())
    quieter = [str(args.app.resolve()), '--sd', str(root), str(state), str(quieter_output), '400', '240',
               '--theme', str(args.theme.resolve()), '--tap-id', 'asset', '--wait', 'audio']
    result = subprocess.run(quieter, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'quieter panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    assert struct.unpack('<hh', quieter_capture.read_bytes()) == (-250, 250)
    (state / 'config.yaml').write_text('sound.enabled: true\nsound.volume_percent: 0\n')
    silent_output = root / 'frames-silent'
    silent_output.mkdir()
    silent_capture = root / 'silent.pcm'
    env['SC_AUDIO_TEST_CAPTURE'] = str(silent_capture.resolve())
    silent = [str(args.app.resolve()), '--sd', str(root), str(state), str(silent_output), '400', '240',
              '--theme', str(args.theme.resolve()), '--tap-id', 'asset', '--wait', 'audio']
    result = subprocess.run(silent, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'silent panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    assert struct.unpack('<hh', silent_capture.read_bytes()) == (0, 0)
    (state / 'config.yaml').write_text('sound.enabled: false\n')
    muted_output = root / 'frames-muted'
    muted_output.mkdir()
    muted_capture = root / 'muted.pcm'
    env['SC_AUDIO_TEST_CAPTURE'] = str(muted_capture.resolve())
    muted = [str(args.app.resolve()), '--sd', str(root), str(state), str(muted_output), '400', '240',
             '--theme', str(args.theme.resolve()), '--tap-id', 'tone', '--wait', 'audio']
    result = subprocess.run(muted, env=env, text=True, capture_output=True, timeout=90, check=False)
    if result.returncode:
        raise AssertionError(f'muted panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    assert frames and frames[-1]['pending_count'] == frames[0]['pending_count'] and not muted_capture.exists()
    (state / 'config.yaml').write_text('sound.enabled: true\n')
    for case in ('missing-player', 'malformed-wav', 'oversized-wav'):
        case_output = root / ('frames-' + case)
        case_output.mkdir()
        case_capture = root / (case + '.pcm')
        env['SC_AUDIO_TEST_CAPTURE'] = str(case_capture.resolve())
        if case == 'missing-player':
            env['SC_HOST_TEST_AUDIO_PLAYER'] = str((root / 'missing-player').resolve())
            control = 'tone'
        else:
            env['SC_HOST_TEST_AUDIO_PLAYER'] = str(args.player.resolve())
            if case == 'malformed-wav':
                (interface / 'beep.wav').write_bytes(b'RIFF broken')
            else:
                with (interface / 'beep.wav').open('wb') as sound:
                    sound.truncate((2 << 20) + 1)
            control = 'asset'
        command = [str(args.app.resolve()), '--sd', str(root), str(state), str(case_output), '400', '240',
                   '--theme', str(args.theme.resolve()), '--tap-id', control, '--wait', 'audio']
        result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=90, check=False)
        if result.returncode:
            raise AssertionError(f'{case} panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
        frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
        assert frames and frames[-1]['pending_count'] == frames[0]['pending_count'] and not case_capture.exists(), case
    print(json.dumps({'type': 'result', 'test': 'Pi audio effects', 'tone': True, 'wav': True,
                      'maximum_wav': True, 'half_volume': True, 'zero_volume': True, 'mute': True, 'missing_player': True,
                      'malformed_wav': True, 'oversized_wav': True}))


if __name__ == '__main__':
    main()
