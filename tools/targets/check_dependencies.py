#!/usr/bin/env python3
"""Fails when platform-independent code depends on a platform.

native/core, native/machine, native/plugins and contracts/native know nothing about platforms: no platform header
includes and no platform macros (plan docs/plan/2026-11-21-targets-manifest-and-raspberry-pi.md, section 7). Known
violations are listed with a reason and an expiry in tools/targets/dependency-allowlist.json; an expired entry fails.

Usage: check_dependencies.py [--root PATH]   JSONL on stdout; exit 1 on any violation or expired entry.
"""
import argparse
import datetime
import json
from pathlib import Path
import re
import sys

ROOTS = ['native/core', 'native/machine', 'native/plugins', 'contracts/native']
SUFFIXES = {'.cpp', '.hpp', '.h', '.c', '.inc', '.cc'}
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"](esp_[^>"]*|esp32[^>"]*|freertos/[^>"]*|lvgl[^>"]*|driver/[^>"]*|'
                     r'sdkconfig\.h|termios\.h|linux/[^>"]*|sys/ioctl\.h|drm[^>"]*|xf86drm[^>"]*|libevdev[^>"]*|'
                     r'SDL[^>"]*|emscripten[^>"]*|android/[^>"]*|windows\.h)[>"]')
MACRO = re.compile(r'\b(ESP_PLATFORM|CONFIG_SC_\w+|CONFIG_IDF_\w+|__linux__|__EMSCRIPTEN__|__APPLE__|_WIN32|'
                   r'__ANDROID__|__XTENSA__|__riscv)\b')
ALLOWLIST = 'tools/targets/dependency-allowlist.json'


def scan(root):
    """(relative file, line number, text) of every platform dependency in the guarded folders."""
    found = []
    for folder in ROOTS:
        base = root / folder
        if not base.exists():
            continue
        for path in sorted(base.rglob('*')):
            if path.suffix not in SUFFIXES or not path.is_file() or 'qualification' in path.parts:
                continue
            for number, line in enumerate(path.read_text(errors='replace').splitlines(), 1):
                code = line.split('//', 1)[0]
                if INCLUDE.match(code) or MACRO.search(code):
                    found.append((str(path.relative_to(root)), number, line.strip()))
    return found


def allowed(entry, file, text):
    return entry['file'] == file and any(token in text for token in entry['contains'])


def check(root, today):
    entries = json.loads((root / ALLOWLIST).read_text())['entries'] if (root / ALLOWLIST).exists() else []
    problems = []
    expired = {i for i, e in enumerate(entries) if datetime.date.fromisoformat(e['expires']) < today}
    for i in sorted(expired):
        problems.append({'type': 'error', 'kind': 'expired', 'file': entries[i]['file'], 'expires': entries[i]['expires'],
                         'reason': entries[i]['reason']})
    used = set()
    for file, number, text in scan(root):
        match = next((i for i, e in enumerate(entries) if i not in expired and allowed(e, file, text)), None)
        if match is None:
            problems.append({'type': 'error', 'kind': 'dependency', 'file': file, 'line': number, 'text': text})
        else:
            used.add(match)
    for i, entry in enumerate(entries):
        if i not in used and i not in expired:
            problems.append({'type': 'warning', 'kind': 'unused_allowlist_entry', 'file': entry['file']})
    return problems


def main(argv=None, today=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    args = parser.parse_args(argv)
    problems = check(args.root, today or datetime.date.today())
    for problem in problems:
        print(json.dumps(problem))
    errors = [p for p in problems if p['type'] == 'error']
    print(json.dumps({'type': 'summary', 'errors': len(errors), 'warnings': len(problems) - len(errors)}))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
