#!/usr/bin/env python3
"""Decode bounded debug_client log exports; never opens the serial device."""
import argparse
import json
from pathlib import Path


def digest(text):
    value = 14695981039346656037
    for byte in text.encode('utf-8'):
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return value


def rectangle(value):
    if not isinstance(value, int) or not 0 <= value < 1 << 64:
        raise ValueError('Packed title rectangle is outside uint64')
    words = [(value >> shift) & 0xffff for shift in (0, 16, 32, 48)]
    return dict(zip(('x1', 'y1', 'x2', 'y2'),
                    (word - 65536 if word >= 32768 else word for word in words)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace', type=Path)
    parser.add_argument('--expected-title', action='append', default=[])
    args = parser.parse_args()
    expected = {digest(text): text for text in args.expected_title}
    pending = None
    count = 0
    with args.trace.open() as stream:
        for index, line in enumerate(stream, 1):
            if len(line) > 4096:
                raise ValueError(f'Trace line {index} exceeds bound')
            record = json.loads(line)
            if record.get('type') == 'warning':
                pending = None
                print(json.dumps(record))
                continue
            if record.get('type') != 'event':
                continue
            if record.get('event') == 'title_digest':
                pending = record
                continue
            if record.get('event') != 'title_geometry':
                continue
            if pending is None or record['sequence'] != pending['sequence'] + 1:
                print(json.dumps(dict(type='warning', message='Unpaired title geometry',
                                      sequence=record['sequence'])))
                pending = None
                continue
            bounds = rectangle(record['duration_us'])
            clip = rectangle(record['value'])
            result = dict(type='title', sequence=pending['sequence'], at_us=pending['at_us'],
                          utf8_bytes=pending['duration_us'], digest=pending['value'],
                          expected_title=expected.get(pending['value']), bounds=bounds, clip=clip,
                          left_clipped=clip['x1'] > bounds['x1'],
                          top_clipped=clip['y1'] > bounds['y1'])
            print(json.dumps(result))
            count += 1
            pending = None
    print(json.dumps(dict(type='summary', titles=count,
                         message='No title records: diagnostic image/trace may be absent' if not count else 'Decoded title records; dirty clipping alone is not a rendering failure')))


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(json.dumps(dict(type='error', message=str(error))))
        raise SystemExit(1)
