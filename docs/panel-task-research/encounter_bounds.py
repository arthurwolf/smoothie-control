#!/usr/bin/env python3
"""Bound shared route encounters without assuming independence or complete coverage."""
import argparse
from collections import defaultdict
import hashlib
import html
import json
import math
from pathlib import Path
import re


def envelope(contributions):
    """Within one parent action, use conservative overlap bounds, not necessarily attainable endpoints."""
    return [max((row[0] for row in contributions), default=0),
            sum(row[1] for row in contributions)]


def generate(folder):
    path = folder / 'screen-allocation-pilot.json'
    source = json.loads(path.read_text())
    groups = defaultdict(list)
    for item in source['models']:
        model = item['model']
        scenarios = defaultdict(list)
        for result in item['results']:
            scenarios[result['owner_action_instance_id']].append(result)
        for owner, alternatives in scenarios.items():
            groups[(model['interface_id'], model['machine_id'], model['phase'], owner)].append((model, alternatives))
    records = []
    for (interface, machine, phase, owner), workflows in sorted(groups.items()):
        denominators = {case['denominator'] for _, alternatives in workflows for case in alternatives}
        assert len(denominators) == 1
        parent_budgets = {tuple(case['parent_panel_minutes']) for _, alternatives in workflows for case in alternatives}
        assert len(parent_budgets) == 1, 'Inconsistent parent attention ownership'
        states = sorted({row['screen_id'] for _, alternatives in workflows for case in alternatives for row in case['states']})
        state_records = []
        for state in states:
            contributions = []
            for model, alternatives in workflows:
                visits, minutes = [], []
                for case in alternatives:
                    match = next((row for row in case['states'] if row['screen_id'] == state), None)
                    visits.append(match['encounters'] if match else [0, 0])
                    minutes.append(match['partial_panel_minutes'] if match else [0, 0])
                contributions.append({'model_id': model['id'],
                                      'configuration_count': len(alternatives),
                                      'encounter_envelope': [min(v[0] for v in visits), max(v[1] for v in visits)],
                                      'attention_envelope_minutes': [min(v[0] for v in minutes), max(v[1] for v in minutes)]})
            encounter_range = envelope([row['encounter_envelope'] for row in contributions])
            attention_range = [sum(row['attention_envelope_minutes'][i] for row in contributions) for i in (0, 1)]
            assert all(math.isfinite(v) and v >= 0 for v in encounter_range + attention_range)
            assert encounter_range[0] <= encounter_range[1] and attention_range[0] <= attention_range[1]
            parent_high = workflows[0][1][0]['parent_panel_minutes'][1]
            assert attention_range[1] <= parent_high + 1e-8
            state_records.append({'screen_id': state,
                                  'partial_shared_encounter_bounds': encounter_range,
                                  'partial_attention_bounds_minutes': attention_range,
                                  'contributors': contributions, 'screen_score': None})
        records.append({'interface_id': interface, 'machine_id': machine, 'phase': phase,
                        'owner_action_instance_id': owner, 'denominator': next(iter(denominators)),
                        'models': [model['id'] for model, _ in workflows],
                        'states': state_records})
    return {'method': {
        'scope': 'Partial contributions within one existing parent action and exact interface only; never a complete screen total.',
        'encounters': 'For each model choose one alternative configuration. Min/max across alternatives (absent state = zero). Shared expected encounters lower bound = max of model lower bounds; upper bound = sum of model upper bounds. No independence or disjoint-visit assumption.',
        'attention': 'Sum model attention envelopes under the already-declared disjoint subtask attention assumptions. This is not a measured partition.',
        'limitations': ['Bounds preserve repeated entries within each source route; overlap across route segments is unknown.',
                       'Per-state configuration extrema need not be jointly attainable; do not sum per-state maxima as a feasible task schedule.',
                       'Different parent actions may also share encounters; these groups must not be added into interface-wide visit totals.',
                       'Unmodelled tasks, route choice probabilities, configuration prevalence and empirical timing remain unresolved.',
                       'No full importance scores or empirical confidence intervals are generated.']},
        'input_sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
        'summary': {'parent_action_scenarios': len(records),
                    'state_owner_records': sum(len(row['states']) for row in records),
                    'multiple_model_parent_scenarios': sum(len(row['models']) > 1 for row in records),
                    'complete_screen_scores': 0}, 'groups': records}


def render(result):
    s = result['summary']
    return ('<!-- encounter-bounds:start --><section class="findings"><h2>Shared screen visits remain a range</h2><p>'
            + html.escape(f"{s['parent_action_scenarios']} parent-action/profile groups retain {s['state_owner_records']} state contributions; {s['multiple_model_parent_scenarios']} groups combine multiple partial route models.")
            + '</p><p>For one screen within one parent action, the largest route contribution is a conservative lower bound and their sum is an upper bound. These bounds need not be attainable jointly. Alternative configurations are enveloped, never added. Attention uses the declared disjoint subtask partitions. These are partial analytical bounds, not measured visits or complete importance scores.</p><p>Do not sum state maxima, configuration alternatives or different parent-action groups: their extrema and visits may overlap. Unmodelled work remains unresolved.</p><p><a href="panel-task-research/encounter-bounds.json" download>Inspect shared-encounter bounds, contributing routes and limitations</a></p></section><!-- encounter-bounds:end -->')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    # Check overlap, disjoint upper bound, absent configurations and empty input.
    assert envelope([[2, 8], [2, 8]]) == [2, 16]
    assert envelope([[0, 3], [1, 5]]) == [1, 8]
    assert envelope([]) == [0, 0]
    folder = Path(__file__).resolve().parent
    result = generate(folder)
    target = folder / 'encounter-bounds.json'
    document = folder.parent / 'panel-task-research.html'
    text = document.read_text()
    rendered = render(result)
    if args.verify_only:
        assert json.loads(target.read_text()) == result, 'Shared encounter bounds are stale'
        assert rendered in text, 'Shared encounter presentation is stale'
    else:
        target.write_text(json.dumps(result, indent=2, ensure_ascii=False) + '\n')
        if '<!-- encounter-bounds:start -->' in text:
            text, count = re.subn(r'<!-- encounter-bounds:start -->.*?<!-- encounter-bounds:end -->', lambda match: rendered, text, flags=re.S)
            assert count == 1
        else:
            assert text.count('<main id="research-app">') == 1
            text = text.replace('<main id="research-app">', rendered + '<main id="research-app">')
        document.write_text(text)
    print(json.dumps({'type': 'result', 'status': 'pass', **result['summary']}))


if __name__ == '__main__':
    main()
