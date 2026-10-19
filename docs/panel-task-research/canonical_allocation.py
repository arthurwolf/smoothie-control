#!/usr/bin/env python3
"""Publish alternative canonical-task allocations, never composite totals."""
import argparse
import json
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True
import allocation_pilot


def generate():
    data = allocation_pilot.generate('canonical-allocation-registry.json', 'canonical-exclusive')
    data['aggregation'] = ('Alternative canonical-task ledger. Never add to composite timeline budgets: '
                           'absence of a canonical ID does not establish semantic independence. '
                           'Configuration alternatives and partial indices must not be summed; complete scores remain unresolved.')
    return data


def render(data):
    body = allocation_pilot.render(data)
    assert body.count('<h2>Explicit partial task-to-screen allocations</h2>') == 1, 'Shared renderer heading changed; preserve separate-ledger warning'
    body = body.replace('Explicit partial task-to-screen allocations', 'Separate canonical-task estimates')
    body = body.replace('panel-task-research/screen-allocation-pilot.json', 'panel-task-research/canonical-allocation.json')
    body = body.replace('panel-task-research/allocation-coverage.json', 'panel-task-research/canonical-allocation.json')
    body = body.replace('Inspect every state’s allocation gaps', 'Inspect this separate canonical ledger')
    warning = ('<p><strong>Alternative analytical ledger: never add these estimates to composite timeline totals.</strong> '
               'These canonical task IDs are absent from the composite mappings, but their activities may overlap composite actions. '
               'The following coverage counts refer only to this ledger; no combined importance or demand total is inferred.</p>')
    body = body.replace('<h2>Separate canonical-task estimates</h2>', '<h2>Separate canonical-task estimates</h2>' + warning)
    assert 'panel-task-research/screen-allocation-pilot.json' not in body
    assert 'panel-task-research/allocation-coverage.json' not in body
    assert warning in body, 'Canonical estimates must retain their non-additive warning'
    return body


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    output = folder / 'canonical-allocation.json'
    document = folder.parent / 'panel-task-research.html'
    data = generate()
    section = '<!-- canonical-allocation:start -->' + render(data) + '<!-- canonical-allocation:end -->'
    text = document.read_text()
    if args.verify_only:
        assert json.loads(output.read_text()) == data, 'Canonical allocations are stale'
        assert section in text, 'Canonical allocation presentation is stale'
    else:
        output.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n')
        if '<!-- canonical-allocation:start -->' in text:
            text, count = re.subn(r'<!-- canonical-allocation:start -->.*?<!-- canonical-allocation:end -->',
                                  lambda match: section, text, flags=re.S)
            assert count == 1
        else:
            assert text.count('<main id="research-app">') == 1
            text = text.replace('<main id="research-app">', section + '<main id="research-app">')
        document.write_text(text)
    print(json.dumps({'type': 'result', 'owner_ledger': 'canonical-exclusive', 'models': len(data['models']),
                      'route_profile_cases': sum(len(item['results']) for item in data['models']),
                      'unique_states': len({(item['model']['interface_id'], state)
                                           for item in data['models'] for config in item['configurations']
                                           for state in config['state_sequence']}),
                      'additive_with_composite': False, 'complete_screen_scores': 0}))


if __name__ == '__main__':
    main()
