#!/usr/bin/env python3
"""Exercise first-time Pi setup while the synthetic controller is disconnected."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess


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
    (interface / 'interface.yaml').write_text(
        'schema_version: "0.1"\nid: replay\ntitle: Replay\ndescription: Disconnected setup fixture\n')
    (interface / 'package.yaml').write_text(
        'schema_version: "0.1"\npackage_id: replay\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / 'home.yaml').write_text('''schema_version: "0.1"
id: machine-home
extensions: {"smoothie:requires-controller": true}
root: {kind: container, id: home, children: [{kind: text, id: machine, text: Machine}]}
''')
    destination = root / 'data/screens/src/shared/device-v1/responsive'
    shutil.copytree(args.screens, destination)
    out = root / 'frames'
    out.mkdir()
    env = os.environ.copy()
    for key in ('SC_MACHINE_SERIAL', 'SC_MACHINE_HTTP_ORIGIN', 'SC_MACHINE_GENERATION', 'SC_KEYBOARD_LAYOUT'):
        env.pop(key, None)
    env.update(SC_HOST_TARGET='pi', SC_HOST_EMULATED='1', SC_PI_TEST_SEMANTICS='1')
    command = [str(args.app.resolve()), '--sd', str(root), str(root / 'state'), str(out), '800', '480',
               '--theme', str(args.theme.resolve()), '--tap-id', 'retry_controller_connection',
               '--tap-id', 'open_controller_setup',
               '--tap-id', 'pi_setup_inputs',
               '--tap-id', 'shared_back', '--tap-id', 'pi_setup_exit', '--tap-id', 'open_controller_setup',
               '--tap-id', 'pi_setup_controller', '--tap-id', 'profile_back', '--tap-id', 'pi_setup_exit']
    result = subprocess.run(command, env=env, text=True, capture_output=True, timeout=120, check=False)
    if result.returncode:
        raise AssertionError(f'panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    if not frames or any(frame['failed_reads'] or frame['missing_assets'] for frame in frames):
        raise AssertionError(f'panel failed to render: {result.stdout} {result.stderr}')
    assert not (root / 'state/pi-keyboard-layout').exists()
    screens = [bytes.fromhex(frame['screen_id_hex']).decode('utf-8') for frame in frames]
    expected = ['system_connection_recovery', 'system_connection_recovery',
                'pi_recovery_setup', 'shared-input-capabilities', 'pi_recovery_setup', 'system_connection_recovery',
                'pi_recovery_setup', 'pi-controller-profile', 'pi_recovery_setup',
                'system_connection_recovery']
    assert screens == expected, f'Unexpected recovery navigation: {screens}'
    semantic = [json.loads(line.split(' ', 1)[1]) for line in result.stdout.splitlines()
                if line.startswith('SC_TEST_FRAME ')]
    assert semantic and all(not item['truncated'] for item in semantic), 'Missing or truncated test semantics'
    recovery = next(item for item in semantic if bytes.fromhex(item['screen']).decode() == 'system_connection_recovery')
    controls = [node for node in recovery['nodes'] if bytes.fromhex(node['id']).decode() == 'open_controller_setup']
    assert len(controls) == 1 and controls[0]['button'] and controls[0]['enabled'], 'Recovery setup control not identified'
    profile, = [item for item in semantic if bytes.fromhex(item['screen']).decode() == 'pi-controller-profile']
    scan, = [node for node in profile['nodes'] if bytes.fromhex(node['id']).decode() == 'profile_scan']
    assert scan['button'] and scan['enabled'], 'Serial scan unavailable in disconnected setup'
    fields = [node for node in profile['nodes'] if bytes.fromhex(node['id']).decode() == 'profile_endpoint']
    assert len(fields) == 1 and fields[0]['editable'] and fields[0]['enabled'], 'Controller endpoint field not identified'
    assert all(not node['text'] for item in semantic for node in item['nodes'] if node['editable']), 'Editable text leaked into test semantics'
    status = bytes.fromhex(frames[0]['recovery_status_hex']).decode('utf-8')
    assert status == 'Controller disconnected', f'Unexpected connection status: {status!r}'
    assert not frames[0]['recovery_error_hex'], 'Recovery unexpectedly started with an error'
    error = bytes.fromhex(frames[1]['recovery_error_hex']).decode('utf-8')
    assert error == 'Configure a controller connection first', f'Unexpected retry feedback: {error!r}'
    for index in (5, -1):
        restored_error = bytes.fromhex(frames[index]['recovery_error_hex']).decode('utf-8')
        assert restored_error == error, f'Recovery lost retry feedback after setup: {restored_error!r}'
    image = lambda index: (out / frames[index]['file']).read_bytes()
    assert image(0) != image(1), 'Retry did not change the rendered frame'
    assert image(6) != image(7) and image(7) != image(8), 'Controller setup inputs did not change the rendered frames'
    assert image(4) != image(5) and image(-2) != image(-1), 'Leaving setup did not repaint the recovery screen'

    # Scripted input must not persist a keyboard change on the shipped page.
    keys = root / 'keyboard-denied'
    keys.mkdir()
    denied_keys = subprocess.run([str(args.app.resolve()), '--sd', str(root), str(root / 'state'),
                                  str(keys), '800', '480', '--theme', str(args.theme.resolve()),
                                  '--tap-id', 'open_controller_setup', '--tap-id', 'pi_setup_inputs',
                                  '--tap-id', 'pi_keyboard_layout_fr', '--wait', 'keyboard-save'],
                                 env=env, text=True, capture_output=True, timeout=120, check=True)
    keyboard_frames = [json.loads(line) for line in denied_keys.stdout.splitlines() if line.startswith('{')]
    assert len(keyboard_frames) == 5 and keyboard_frames[-1]['appliance_denials'] == 1
    assert not (root / 'state/pi-keyboard-layout').exists()

    # Scripted input cannot authorize a scan, even with test metadata enabled.
    denied_out = root / 'denied-frames'
    denied_out.mkdir()
    denied = subprocess.run([str(args.app.resolve()), '--sd', str(root), str(root / 'state'),
                             str(denied_out), '800', '480', '--theme', str(args.theme.resolve()),
                             '--tap-id', 'open_controller_setup', '--tap-id', 'pi_setup_controller',
                             '--tap-id', 'profile_scan', '--wait', 'serial-scan'],
                            env=env, text=True, capture_output=True, timeout=120, check=True)
    attempts = [json.loads(line.split(' ', 1)[1]) for line in denied.stdout.splitlines()
                if line.startswith('SC_TEST_FRAME ')]
    assert len(attempts) == 5 and all(not item['truncated'] for item in attempts)
    for item in attempts[-3:]:
        assert bytes.fromhex(item['screen']).decode() == 'pi-controller-profile'
        assert not any(bytes.fromhex(node['id']).decode() == 'profile_scan_result' for node in item['nodes'])
    assert (denied_out / 'frame-02.png').read_bytes() != (denied_out / 'frame-03.png').read_bytes(), \
        'Scripted scan denial did not repaint the panel'

    # Test metadata must be opt-in even when the host is emulated.
    ordinary_out = root / 'ordinary-frames'
    ordinary_out.mkdir()
    ordinary_env = env.copy()
    ordinary_env.pop('SC_PI_TEST_SEMANTICS')
    ordinary = subprocess.run([str(args.app.resolve()), '--sd', str(root), str(root / 'state'),
                               str(ordinary_out), '800', '480', '--theme', str(args.theme.resolve())],
                              env=ordinary_env, text=True, capture_output=True, timeout=120, check=False)
    assert ordinary.returncode == 0 and 'SC_TEST_FRAME ' not in ordinary.stdout, ordinary.stderr
    non_emulated_out = root / 'non-emulated-frames'
    non_emulated_out.mkdir()
    non_emulated_env = env.copy()
    non_emulated_env.update(SC_HOST_TARGET='linux', SC_HOST_EMULATED='0')
    non_emulated = subprocess.run([str(args.app.resolve()), '--sd', str(root), str(root / 'state'),
                                   str(non_emulated_out), '800', '480', '--theme', str(args.theme.resolve())],
                                  env=non_emulated_env, text=True, capture_output=True, timeout=120, check=False)
    assert non_emulated.returncode == 0 and 'SC_TEST_FRAME ' not in non_emulated.stdout, non_emulated.stderr

    # A damaged setup screen must return to the original recovery screen and
    # tell the operator why setup could not open.
    broken = root / 'broken-setup'
    broken_interface = broken / 'data/screens/src/replay'
    broken_interface.parent.mkdir(parents=True)
    shutil.copytree(interface, broken_interface)
    broken_screens = broken / 'data/screens/src/shared/device-v1/responsive'
    broken_screens.parent.mkdir(parents=True)
    shutil.copytree(args.screens, broken_screens)
    (broken_screens / 'pi-recovery-setup.yaml').write_text('schema_version: "0.1"\nid: invalid\n')
    broken_out = broken / 'frames'
    broken_out.mkdir()
    result = subprocess.run([str(args.app.resolve()), '--sd', str(broken), str(broken / 'state'),
                             str(broken_out), '800', '480', '--theme', str(args.theme.resolve()),
                             '--tap-id', 'open_controller_setup'], env=env, text=True,
                            capture_output=True, timeout=120, check=False)
    if result.returncode:
        raise AssertionError(f'panel exited {result.returncode}: {result.stderr}\n{result.stdout}')
    broken_frames = [json.loads(line) for line in result.stdout.splitlines() if line.startswith('{')]
    assert len(broken_frames) == 2, f'Unexpected broken-setup frames: {broken_frames}'
    assert bytes.fromhex(broken_frames[-1]['screen_id_hex']).decode() == 'system_connection_recovery'
    setup_error = bytes.fromhex(broken_frames[-1]['setup_error_hex']).decode()
    assert setup_error == 'Device setup could not be opened.', f'Unexpected setup error: {setup_error!r}'
    assert (broken_out / broken_frames[0]['file']).read_bytes() != (broken_out / broken_frames[-1]['file']).read_bytes(), \
        'The setup error did not change the rendered recovery screen'
    print(json.dumps({'type': 'result', 'test': 'Disconnected Pi setup',
                      'scripted_keyboard_refused': True, 'screen_navigation_verified': True,
                      'scripted_serial_scan_refused': True,
                      'retry_feedback_verified': True, 'controller_navigation_frames_changed': True,
                      'retry_frame_changed': True, 'recovery_screen_repainted': True,
                      'broken_setup_error_verified': True, 'test_semantics_opt_in_verified': True}))


if __name__ == '__main__':
    main()
