#!/usr/bin/env bash
# Exercise the packaged player with a simulated ALSA output in a disposable guest.
set -euo pipefail
cleanup() {
    local status=$?
    if [ "$status" -ne 0 ]; then
        printf '{"type":"result","suite":"pi-packaged-audio","status":"failed"}\n'
    fi
}
trap cleanup EXIT
grep -Fqw 'smoothie_control.emulated=1' /proc/cmdline
test "$(id -un)" = smoothie
work=$(mktemp -d /data/home/audio-qualified-XXXXXXXX)
printf 'pi-packaged-audio phase: packaged application and simulated ALSA output\n'
/usr/bin/python3 - "$work" <<'PYTHON'
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import sys

root = Path(sys.argv[1])
interface = root / 'sd/data/screens/src/audio'
interface.mkdir(parents=True)
(interface / 'interface.yaml').write_text('schema_version: "0.1"\nid: audio\ntitle: Audio\ndescription: Emulated audio fixture\n')
(interface / 'package.yaml').write_text('schema_version: "0.1"\npackage_id: audio\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
(interface / 'home.yaml').write_text('''schema_version: "0.1"
id: audio-fixture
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
''')
(interface / 'beep.wav').write_bytes(b'RIFF' + struct.pack('<I', 40) + b'WAVEfmt ' +
    struct.pack('<IHHIIHH', 16, 1, 1, 44100, 88200, 2, 16) + b'data' + struct.pack('<Ihh', 4, -1000, 1000))
state = root / 'state'
state.mkdir()
(state / 'config.yaml').write_text('sound.enabled: true\n')
env = os.environ.copy()
env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1')
env.pop('SC_HOST_TEST_AUDIO_PLAYER', None)
for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION'):
    env.pop(key, None)
for case, control, volume in (('tone', 'tone', 100), ('asset', 'asset', 100),
                              ('half-volume', 'asset', 50), ('zero-volume', 'asset', 0)):
    print(f'pi-packaged-audio phase: {case} at {volume}% starting player', flush=True)
    (state / 'config.yaml').write_text(f'sound.enabled: true\nsound.volume_percent: {volume}\n')
    frames = root / ('frames-' + case)
    frames.mkdir()
    capture = root / (case + '.pcm')
    config = root / (case + '.conf')
    config.write_text('pcm.null { type null }\npcm.!default { type file slave.pcm "null" file "' +
                      str(capture) + '" format "raw" }\n')
    env['ALSA_CONFIG_PATH'] = str(config)
    command = ['/usr/bin/smoothie-control', '--sd', str(root / 'sd'), str(state), str(frames), '400', '240',
               '--theme', '/usr/share/smoothie-control/themes/material-dark.yaml',
               '--tap-id', control, '--wait', 'audio']
    result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=180, check=False)
    if result.returncode:
        raise AssertionError(f'{case} replay exited {result.returncode}: {result.stderr}\n{result.stdout}')
    states = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    assert states and states[-1]['pending_count'] == states[0]['pending_count']
    print(f'pi-packaged-audio phase: {case} reading simulated output', flush=True)
    pcm = capture.read_bytes()
    print(f'pi-packaged-audio phase: {case} checking {len(pcm)} bytes, first samples {pcm[:8].hex()}', flush=True)
    # aplay can pad a short write to the end of its hardware period.
    # Calibrate with known input on this guest, then verify every sample.
    rate = 22050 if case == 'tone' else 44100
    if case == 'tone':
        frames = rate * 70 // 1000
        samples = [int(int(math.sin(math.tau * 600 * i / rate) * 16000 *
                           min(1.0, i / 100, (frames - i) / 100)) * 0.5) for i in range(frames)]
        expected = struct.pack(f'<{frames}h', *samples)
    else:
        expected = struct.pack('<hh', -5 * volume, 5 * volume)
    reference = root / (case + '-reference.pcm')
    config.write_text('pcm.null { type null }\npcm.!default { type file slave.pcm "null" file "' +
                      str(reference) + '" format "raw" }\n')
    subprocess.run(['/usr/bin/aplay', '-q', '-N', '-t', 'raw', '-f', 'S16_LE', '-r',
                    str(rate), '-c', '1', '-D', 'default'], input=expected, env=env, check=True, timeout=30)
    padded = reference.read_bytes()
    assert padded.startswith(expected) and not any(padded[len(expected):]), case
    assert pcm == padded, (case, len(pcm), len(padded), pcm[:12], padded[:12])
print('{"type":"result","suite":"pi-packaged-audio","status":"passed"}', flush=True)
PYTHON
