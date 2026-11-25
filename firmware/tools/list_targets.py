#!/usr/bin/env python3
"""Lists the compiled-pack targets of the supported ESP32-S3 boards (plan section 3.1, assumption A2).

A target is `round-<diameter>` or `rect-<width>x<height>`, the board profile's logical viewport, exactly as
`target_key(const Viewport&)` in native/core formats it. The boards are read from
firmware/components/sc_platform/board/profiles.cpp: every `CONFIG_SC_BOARD_*` branch of `selected_profile()`, with the
BoardProfile defaults (360 x 360, round) where a branch does not set them. The ESP32-C6 board is excluded (project rule
2026-11-07) and so is the unconfigured default.

Usage:
  list_targets.py                       print the target file text (stdout)
  list_targets.py --write               rewrite tools/screen-compiler/targets.txt
  list_targets.py --check               exit 1 when tools/screen-compiler/targets.txt is not up to date
  list_targets.py --jsonl               one {"type": "target", ...} line per target, then a summary line
  list_targets.py --for-config SYMBOL [--option CONFIG_X ...]
                                        print the target key of the board selected by CONFIG_SC_BOARD_<SYMBOL> (empty
                                        for an excluded or unknown board); the firmware build embeds packs for it.
                                        --option names an enabled nested board option (a variant of that branch)
"""
import argparse
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
PROFILES = ROOT / 'firmware/components/sc_platform/board/profiles.cpp'
TARGETS = ROOT / 'tools/screen-compiler/targets.txt'
EXCLUDED_BOARDS = {'waveshare-c6-touch-amoled-216'}


NESTED_OPTION = re.compile(r'^#if (CONFIG_\w+)\n(.*?)^#endif[^\n]*\n?', re.M | re.S)


def last_match(pattern, text):
    """The last match of `pattern` in `text` (a later assignment overrides an earlier one), or None."""
    found = None
    for found in re.finditer(pattern, text):
        pass
    return found


def branch_geometry(branch):
    """(board id, width, height, round) from a branch's assignments, BoardProfile defaults 360 x 360 round; None
    when the branch sets no id."""
    ident = last_match(r'p\.id\s*=\s*"([^"]+)"', branch)
    if not ident:
        return None
    width, height, round_panel = 360, 360, True
    both = last_match(r'p\.width\s*=\s*p\.height\s*=\s*(\d+)', branch)
    if both:
        width = height = int(both.group(1))
    match = last_match(r'p\.width\s*=\s*(\d+)\s*;', branch)
    if match:
        width = int(match.group(1))
    match = last_match(r'p\.height\s*=\s*(\d+)\s*;', branch)
    if match:
        height = int(match.group(1))
    match = last_match(r'p\.round_panel\s*=\s*(true|false)', branch)
    if match:
        round_panel = match.group(1) == 'true'
    return ident.group(1), width, height, round_panel


def branch_entries(text):
    """(CONFIG_SC_BOARD_* symbol, option, board id, width, height, round) for every board of selected_profile().

    A board branch may contain nested `#if CONFIG_<OPTION>` ... `#endif` blocks (the emulator's
    CONFIG_SC_EMULATED_SHORT_RECTANGLE): the base board (option None) is the branch without them, and each block
    adds a variant (option = its CONFIG symbol) whose assignments override the base ones.
    """
    body = text.split('BoardProfile selected_profile()', 1)[1].split('return p;', 1)[0]
    parts = re.split(r'^#(?:if|elif) (CONFIG_SC_BOARD_\w+)[^\n]*\n', body, flags=re.M)[1:]
    out = []
    for symbol, branch in zip(parts[0::2], parts[1::2]):
        options = list(NESTED_OPTION.finditer(branch))
        base = NESTED_OPTION.sub('', branch)
        base = re.split(r'^#(?:else|endif)\b', base, maxsplit=1, flags=re.M)[0]
        geometry = branch_geometry(base)
        if not geometry:
            continue
        out.append((symbol, None) + geometry)
        for option in options:
            out.append((symbol, option.group(1)) + branch_geometry(base + option.group(2)))
    return out


def boards(text):
    """(board id, width, height, round) for every base board of selected_profile() (option variants left out)."""
    return [entry[2:] for entry in branch_entries(text) if entry[1] is None]


def target_for_config(text, symbol, options=()):
    """Target key of the board whose branch is `#if/#elif CONFIG_SC_BOARD_<symbol>`, or '' when excluded/unknown.

    `options` are the enabled CONFIG symbols of the build; an enabled nested option selects that variant."""
    symbol = symbol if symbol.startswith('CONFIG_SC_BOARD_') else 'CONFIG_SC_BOARD_' + symbol
    enabled = {option if option.startswith('CONFIG_') else 'CONFIG_' + option for option in options}
    chosen = None
    for config, option, board, width, height, round_panel in branch_entries(text):
        if config != symbol or (option is not None and option not in enabled):
            continue
        chosen = (board, width, height, round_panel)
    if not chosen or chosen[0] in EXCLUDED_BOARDS:
        return ''
    return target_key(*chosen[1:])


def target_key(width, height, round_panel):
    return 'round-%d' % width if round_panel else 'rect-%dx%d' % (width, height)


def targets(text):
    """{target: [board ids]} in first-seen order, excluded boards left out."""
    found = {}
    for board, width, height, round_panel in boards(text):
        if board in EXCLUDED_BOARDS:
            continue
        found.setdefault(target_key(width, height, round_panel), []).append(board)
    return found


def render(found):
    lines = ['# Compiled-pack targets of the supported ESP32-S3 boards: one target key per line, then the boards using it.',
             '# Generated by firmware/tools/list_targets.py from firmware/components/sc_platform/board/profiles.cpp; do not edit.']
    lines += ['%s %s' % (key, ','.join(ids)) for key, ids in found.items()]
    return '\n'.join(lines) + '\n'


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--write', action='store_true')
    mode.add_argument('--check', action='store_true')
    mode.add_argument('--jsonl', action='store_true')
    mode.add_argument('--for-config', metavar='SYMBOL')
    parser.add_argument('--option', action='append', default=[], metavar='CONFIG_SYMBOL',
                        help='with --for-config: an enabled nested board option (e.g. CONFIG_SC_EMULATED_SHORT_RECTANGLE)')
    args = parser.parse_args(argv)
    if args.for_config:
        print(target_for_config(PROFILES.read_text(), args.for_config, args.option))
        return 0
    found = targets(PROFILES.read_text())
    text = render(found)
    if args.write:
        TARGETS.parent.mkdir(parents=True, exist_ok=True)
        TARGETS.write_text(text)
        print(json.dumps({'type': 'artifact', 'path': str(TARGETS), 'targets': len(found)}))
    elif args.check:
        current = TARGETS.read_text() if TARGETS.exists() else ''
        ok = current == text
        print(json.dumps({'type': 'result' if ok else 'error', 'path': str(TARGETS), 'up_to_date': ok}))
        return 0 if ok else 1
    elif args.jsonl:
        for key, ids in found.items():
            print(json.dumps({'type': 'target', 'target': key, 'boards': ids}))
        print(json.dumps({'type': 'summary', 'targets': len(found)}))
    else:
        sys.stdout.write(text)
    return 0


if __name__ == '__main__':
    sys.exit(main())
