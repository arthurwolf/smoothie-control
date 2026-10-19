#!/usr/bin/env python3
"""Capture virtual panel-button gestures; requires an exclusive, released USB lease.

Run only with machine commands disabled. Captures prove software raster output,
not electrical switches, optical quality or correct navigation by themselves.
The operator must inspect the images and restore Home before returning custody.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
import time

from debug_client import Client, capture_bmp


CASES = (
    ('boot-tap', 'boot', 100),
    ('pwr-tap', 'pwr', 100),
    ('boot-activate', 'boot', 700),
    ('pwr-back', 'pwr', 1700),
    ('button-chord', 'both', 100),
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', required=True)
    parser.add_argument('--out', required=True, type=Path,
                        help='new child directory under an existing marked scratch folder')
    parser.add_argument('--receipt', required=True, help='operator-supplied installed build receipt')
    parser.add_argument('--app-sha256', required=True, help='operator-supplied installed application digest')
    parser.add_argument('--timeout', type=float, default=5)
    parser.add_argument('--machine-disabled-confirmed', action='store_true', required=True,
                        help='operator has verified machine commands are disabled on this image')
    args = parser.parse_args()
    if not re.fullmatch(r'[0-9a-f]{32}', args.receipt):
        parser.error('receipt must be 32 lowercase hexadecimal characters')
    if not re.fullmatch(r'[0-9a-f]{64}', args.app_sha256):
        parser.error('application digest must be 64 lowercase hexadecimal characters')
    if not 0 < args.timeout <= 120:
        parser.error('timeout must be within (0,120] seconds')
    output = args.out.absolute()
    if not (output.parent / '.scratch-reaper').is_file():
        parser.error('output parent must already exist and contain .scratch-reaper')
    # Refuse reuse, including symlinks, so a failed attempt cannot erase evidence.
    output.mkdir(exist_ok=False)
    (output / '.scratch-reaper').touch()
    client = None
    failure = None
    completed = 0
    cleanup_errors = []
    with (output / 'results.jsonl').open('x', encoding='utf-8') as log:
        def record(kind, **fields):
            entry = {'type': kind, **fields}
            log.write(json.dumps(entry) + '\n')
            log.flush()
            print(json.dumps(entry), flush=True)

        def screenshot(case):
            raster = capture_bmp(client)
            path = output / f'{case}.bmp'
            with path.open('xb') as image:
                image.write(raster)
            record('artifact', case=case, path=str(path), bytes=len(raster),
                   sha256=hashlib.sha256(raster).hexdigest())

        def runtime_info(phase):
            reply = client.request('info')
            record('result', operation='info', phase=phase, response=reply)
            fields = dict(token.split('=', 1) for token in reply.split() if '=' in token)
            if fields.get('maintenance') != '0':
                raise RuntimeError('normal application mode is required for navigation captures')
            uptime = fields.get('uptime_us', '')
            if not uptime.isdecimal():
                raise RuntimeError('runtime info has no valid uptime')
            return int(uptime)

        record('provenance', installed_receipt_supplied=args.receipt,
               installed_app_sha256_supplied=args.app_sha256,
               installation_independently_verified=False,
               machine_disabled_operator_confirmed=True,
               visual_acceptance='pending', physical_switch_acceptance='unverified')
        try:
            client = Client(args.port, args.timeout)
            hello = client.request('hello')
            record('result', operation='hello', response=hello)
            if not hello.startswith('1 '):
                raise RuntimeError('unsupported protocol version')
            initial_uptime = runtime_info('before gestures')
            client.request('trace 0')
            client.request('enable 0')
            screenshot('baseline')
            for case, button, hold_ms in CASES:
                client.press_button(button, hold_ms)
                time.sleep(0.3)
                screenshot(case)
                completed += 1
                record('progress', completed=completed, total=len(CASES) + 1,
                       case=case, button=button, hold_ms=hold_ms,
                       semantic_acceptance='pending image review')
            # Disable while BOOT is still down: cancellation must not commit a
            # later navigation event. Capture twice to reveal delayed changes.
            client.request('enable 1')
            client.request('input button-down boot')
            time.sleep(0.1)
            client.request('enable 0')
            time.sleep(0.3)
            screenshot('cancelled-boot')
            time.sleep(0.8)
            screenshot('cancelled-boot-settled')
            completed += 1
            if runtime_info('after gestures') < initial_uptime:
                raise RuntimeError('application uptime regressed during capture batch')
        except BaseException as error:
            failure = f'{type(error).__name__}: {error}'
            record('error', message=failure)
        finally:
            if client is not None:
                for command in ('trace 0', 'enable 0'):
                    try:
                        response = client.request(command)
                        record('result', operation='cleanup', command=command, response=response)
                    except Exception as error:
                        cleanup_errors.append(f'{command}: {type(error).__name__}: {error}')
                try:
                    client.close()
                except Exception as error:
                    cleanup_errors.append(f'close: {type(error).__name__}: {error}')
            record('summary', completed=completed, total=len(CASES) + 1,
                   transport_capture_complete=failure is None and not cleanup_errors,
                   failure=failure, cleanup_errors=cleanup_errors,
                   home_restoration='required before custody release',
                   visual_acceptance='pending', physical_switch_acceptance='unverified')
    return 1 if failure or cleanup_errors else 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except Exception as error:
        print(json.dumps({'type': 'error', 'message': f'{type(error).__name__}: {error}'}), file=sys.stderr)
        sys.exit(1)
