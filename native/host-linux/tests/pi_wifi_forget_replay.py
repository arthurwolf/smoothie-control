#!/usr/bin/env python3
"""Exercise the packaged Wi-Fi control with a disposable simulated connection."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

HOME = '''schema_version: "0.1"
id: forget-test-home
root:
  kind: container
  id: root
  children:
    - kind: button
      id: open_wifi
      text: Wi-Fi
      layout: {height: 60}
      events:
        activate:
          - {kind: navigate, target: shared/device-v1/responsive/wifi.yaml, mode: push}
'''


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--app', type=Path, required=True)
    parser.add_argument('--theme', type=Path, required=True)
    parser.add_argument('--screens', type=Path, required=True)
    parser.add_argument('--workspace', type=Path, required=True)
    args = parser.parse_args()
    root = args.workspace
    interface = root / 'data/screens/src/replay'
    interface.mkdir(parents=True)
    (interface / 'interface.yaml').write_text('schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Simulated Wi-Fi\n')
    (interface / 'package.yaml').write_text('schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / 'home.yaml').write_text(HOME)
    screens = root / 'data/screens/src/shared/device-v1/responsive'
    shutil.copytree(args.screens, screens)
    wifi = screens / 'wifi.yaml'
    manifest = root / 'screen-sources.sha256'
    manifest.write_text(hashlib.sha256(wifi.read_bytes()).hexdigest() + '  data/screens/src/shared/device-v1/responsive/wifi.yaml\n')
    state = root / 'state'
    state.mkdir()
    (state / 'config.yaml').write_text('wifi.enabled: true\nwifi.ssid: "Workshop Secure"\nwifi.password: "smoothie-test"\n')
    (state / 'simulated-wifi').write_text('Workshop Secure')
    frames = root / 'frames'
    frames.mkdir()
    env = os.environ.copy()
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1', SC_PI_TEST_SEMANTICS='1',
               SC_PI_TEST_SOURCE_MANIFEST=str(manifest))
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION'):
        env.pop(key, None)
    # Scripted input is not a physical activation, even for an authentic screen.
    # The positive interaction is exercised through the emulator's input device.
    for name, digest in (('trusted', hashlib.sha256(wifi.read_bytes()).hexdigest()),
                         ('modified', '0' * 64)):
        manifest.write_text(digest + '  data/screens/src/shared/device-v1/responsive/wifi.yaml\n')
        output = root / (name + '-frames')
        output.mkdir()
        result = subprocess.run([str(args.app.resolve()), '--sd', str(root), str(state), str(output),
                                 '1400', '1000', '--theme', str(args.theme.resolve()), '--tap-id', 'open_wifi',
                                 '--tap-id', 'wifi_forget_saved'],
                                env=env, text=True, capture_output=True, timeout=180, check=False)
        assert result.returncode == 0, result.stderr
        semantic = [json.loads(line.split(' ', 1)[1]) for line in result.stdout.splitlines()
                    if line.startswith('SC_TEST_FRAME ')]
        assert any(any(bytes.fromhex(node['id']).decode('utf-8') == 'wifi_forget_saved' and node['enabled']
                       for node in frame['nodes']) for frame in semantic), 'Screen control was not reached'
        assert (state / 'simulated-wifi').read_text() == 'Workshop Secure', 'Scripted input removed a connection'
        assert 'smoothie-test' in (state / 'config.yaml').read_text(), 'Scripted input cleared credentials'
    print(json.dumps({'type': 'result', 'suite': 'pi-wifi-forget-replay', 'status': 'passed'}))


if __name__ == '__main__':
    main()
