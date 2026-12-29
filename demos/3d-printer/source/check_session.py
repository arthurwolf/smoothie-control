"""Check every saved print layout without writing screen files."""
import json
from pathlib import Path
import yaml


def controls(node):
    if isinstance(node, dict):
        if 'events' in node:
            yield node
        for child in node.values():
            yield from controls(child)
    elif isinstance(node, list):
        for child in node:
            yield from controls(child)


def main():
    demo = Path(__file__).resolve().parents[1]
    errors = []
    checked = 0
    states = {'printing': 'running', 'paused': 'paused', 'print-confirm': 'idle'}
    states['stop-confirm'] = 'running'
    counts = dict.fromkeys(states, 0)
    for name in states:
        for control in controls(yaml.safe_load((demo / (name + ".yaml")).read_bytes())):
            state = states[name]
            actions = control.get('events', {}).get('activate', [])
            if not any(a.get('key') in ('demo_print', 'progress') for a in actions):
                continue
            checked += 1
            counts[name] += 1
            guard = control.get('enabled_when', '')
            expected = f'(session.demo_print ?? "idle") == "{state}"'
            if name == 'stop-confirm':
                expected += ' || (session.demo_print ?? "idle") == "paused"'
            if any(a.get('key') == 'progress' and a.get('value') == 50 for a in actions):
                expected += ' && (session.progress ?? 0) < 50'
            if guard != expected:
                errors.append([name, control.get('text')])
    print(json.dumps(dict(type='result', checked=checked, counts=counts, missing_guards=errors)))
    if errors or not all(counts.values()):
        raise SystemExit(1)
if __name__ == '__main__':
    main()
