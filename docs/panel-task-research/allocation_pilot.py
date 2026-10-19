#!/usr/bin/env python3
"""Generate a partial, explicit task-to-state allocation with conservation checks."""
import argparse
from collections import Counter, defaultdict
import hashlib
import html
import json
import math
from pathlib import Path
import re
from canonical_owners import resolve_scenarios


def validate_allocation_entities(interface_id, configuration_id, sequence, catalog):
    """Validate every encounter, including zero-attention transit states.

    Missing annotations retain legacy candidate status, not verified screen status.
    Explicit external ownership is never inferred from controller form or labels.
    """
    records = {}
    for row in catalog['screens']:
        identity = (row['interface_id'], row['screen_id'])
        if identity in records:
            raise ValueError(f'Duplicate allocation catalog identity: {identity}')
        records[identity] = row
    for state_id in sequence:
        row = records.get((interface_id, state_id), {})
        context = f'{interface_id}/{configuration_id}/{state_id}'
        if row.get('entity_kind') == 'physical-reference':
            raise ValueError(f'Physical reference cannot be an allocation route state: {context}')
        if 'attention_surface' not in row:
            continue
        surface = row['attention_surface']
        if (not isinstance(surface, dict)
                or not isinstance(surface.get('owner_interface_id'), str)
                or not surface['owner_interface_id'].strip()):
            raise ValueError(f'Invalid explicit attention_surface ownership: {context}')
        if surface['owner_interface_id'] != interface_id:
            raise ValueError(f'Attention surface belongs to another interface '
                             f'({surface["owner_interface_id"]}): {context}')


def generate_model(model_path):
    folder = Path(__file__).resolve().parent
    root = folder.parents[1]
    model = json.loads(model_path.read_text())
    status = model.get('allocation_status', 'active')
    if status not in ('active', 'held-source-route'):
        raise ValueError('Unknown allocation status: ' + str(status))
    if status == 'held-source-route' and not str(model.get('hold_reason', '')).strip():
        raise ValueError('Held allocation requires a source-specific reason')
    ledger = model.get('owner_ledger', 'composite')
    assert ledger in ['composite', 'canonical-exclusive'], 'Unknown allocation owner ledger'
    usage_path = folder / 'usage-model.json'
    usage = json.loads(usage_path.read_text())
    mapping_path = folder / 'mapping.json'
    eligibility = {(row['interface_id'], row['screen_id']): row['machine_ids']
                   for row in json.loads(mapping_path.read_text()).get('screen_eligibility', [])}
    catalog_path = folder / 'catalog.json'
    catalog = json.loads(catalog_path.read_text())
    input_paths = [model_path, usage_path, mapping_path, catalog_path]
    if ledger == 'canonical-exclusive':
        supplemental_path = folder / 'supplemental-model.json'
        supplemental = json.loads(supplemental_path.read_text())
        usage = {**usage, 'scenarios': resolve_scenarios(
            model, usage, supplemental, json.loads(mapping_path.read_text()))}
        input_paths.append(supplemental_path)
    applicable_machines = {row['graph_id']: row['scenario_machine_ids'] for row in usage['corpus_reconciliation']}
    assert model['machine_id'] in applicable_machines[model['interface_id']], 'Allocation machine is outside reconciled interface applicability'
    graph_path = root / model['source_file']
    graph = json.loads(graph_path.read_text())
    assert graph['id'] == model['interface_id'], 'Allocation graph identity mismatch'
    sources = {source['id']: source for source in graph['sources']}
    edges = {edge['id']: edge for edge in graph['transitions']}
    state_ids = {state['id'] for state in graph['screens']}
    state_titles = {state['id']: state['title'] for state in graph['screens']}
    probability = model['route_execution_probability']
    subtask_share = model['subtask_panel_budget_share']
    assert 0 <= probability <= 1 and 0 <= subtask_share <= 1
    configurations = []
    results = []
    for configuration in model['configurations']:
        current = configuration['start_state']
        assert current in state_ids
        sequence = [current]
        evidence = []
        for edge_id in configuration['edge_ids']:
            edge = edges[edge_id]
            assert edge['from'] == current, (configuration['id'], edge_id)
            current = edge['to']
            assert current in state_ids
            sequence.append(current)
            assert edge.get('evidence'), edge_id
            assert all(citation['source'] in sources for citation in edge['evidence']), edge_id
            evidence.append({key: edge[key] for key in ['id', 'from', 'to', 'conditions', 'evidence']})
        validate_allocation_entities(model['interface_id'], configuration['id'], sequence, catalog)
        encounters = Counter(sequence)
        assert all(model['machine_id'] in eligibility.get((model['interface_id'], state), [model['machine_id']])
                   for state in encounters), 'State is outside machine/module applicability'
        shares = configuration['time_shares_by_state']
        assert set(encounters) == set(shares)
        assert all(0 <= share <= 1 for share in shares.values())
        assert math.isclose(sum(shares.values()), 1)
        configurations.append({**configuration, 'state_sequence': sequence, 'encounters_per_route': dict(encounters), 'edge_evidence': evidence})
        for scenario in usage['scenarios']:
            if scenario['machine_id'] != model['machine_id']:
                continue
            matches = [row for row in scenario['timelines'][model['phase']] if row['task_id'] == model['usage_task_id']]
            assert len(matches) == 1
            action = matches[0]
            frequency = action['occurrences_per_commissioning_episode'] if model['phase'] == 'setup' else action['occurrences_per_30_days']
            total = [frequency[i] * action['active_minutes_per_occurrence'][i] * action['panel_fraction_range'][i] for i in (0, 1)]
            allocated = [value * probability * subtask_share for value in total]
            values = []
            for state, share in shares.items():
                values.append({
                    'screen_id': state,
                    'screen_title': state_titles[state],
                    'encounters': [value * probability * encounters[state] for value in frequency],
                    'partial_panel_minutes': [value * share for value in allocated],
                    'screen_score': None,
                    'completeness': 'partial isolated task route; other tasks and encounter sharing unresolved',
                })
            normalizers = {key: max(math.log1p(value[key][1]) for value in values) for key in ['encounters', 'partial_panel_minutes']}
            for value in values:
                components = [math.log1p(sum(value[key]) / 2) / normalizers[key] if normalizers[key] else 0 for key in normalizers]
                value['partial_task_demand_index'] = round(100 * (0.65 * components[0] + 0.35 * components[1]), 2)
                sensitivity = []
                for endpoint in ['low', 'midpoint', 'high']:
                    components = []
                    for key in normalizers:
                        raw = value[key][0] if endpoint == 'low' else value[key][1] if endpoint == 'high' else sum(value[key]) / 2
                        components.append(math.log1p(raw) / normalizers[key] if normalizers[key] else 0)
                    for encounter_weight in [0.3, 0.65, 0.9]:
                        sensitivity.append({'endpoint': endpoint, 'encounter_weight': encounter_weight,
                                            'index': round(100 * (encounter_weight * components[0] + (1 - encounter_weight) * components[1]), 2)})
                value['partial_index_sensitivity'] = sensitivity
                value['partial_index_sensitivity_range'] = [min(case['index'] for case in sensitivity), max(case['index'] for case in sensitivity)]
                value['sensitivity_interpretation'] = 'Nine finite analytical cases, not confidence limits or measured uncertainty; probabilities and state shares remain fixed assumptions.'
            for i in (0, 1):
                assert math.isclose(sum(value['partial_panel_minutes'][i] for value in values), allocated[i])
                assert math.isclose(allocated[i] + (total[i] - allocated[i]), total[i])
            results.append({'denominator': 'commissioning episode' if model['phase'] == 'setup' else '30 calendar days', 'scenario_id': scenario['id'], 'configuration_id': configuration['id'], 'owner_action_instance_id': action['action_instance_id'], 'parent_panel_minutes': total, 'allocated_panel_minutes': allocated, 'unresolved_panel_minutes': [total[i] - allocated[i] for i in (0, 1)], 'normalizers_log1p_high': normalizers, 'states': values})
    assert results, ('No matching usage scenarios', model['id'], model['machine_id'])
    used_sources = {citation['source'] for configuration in configurations for edge in configuration['edge_evidence'] for citation in edge['evidence']}
    if status == 'held-source-route':
        # Keep authored configurations in model; exclude them from evidence-based
        # coverage and leave the complete owner budget unresolved, never nonuse.
        configurations = []
        for result in results:
            result.update(allocation_status=status, hold_reason=model['hold_reason'],
                          states=[], allocated_panel_minutes=[0, 0],
                          unresolved_panel_minutes=list(result['parent_panel_minutes']),
                          normalizers_log1p_high={})
    return {'model': model, 'source_documents': [sources[key] for key in sorted(used_sources)], 'input_sha256': {str(path.relative_to(root)): hashlib.sha256(path.read_bytes()).hexdigest() for path in input_paths + [graph_path]}, 'configurations': configurations, 'results': results}


def generate(registry_name='screen-allocation-registry.json', owner_ledger='composite'):
    folder = Path(__file__).resolve().parent
    registry_path = folder / registry_name
    registry = json.loads(registry_path.read_text())
    paths = [folder / name for name in registry['models']]
    assert len(set(paths)) == len(paths)
    assert all(path.resolve().parent == folder for path in paths)
    models = [generate_model(path) for path in paths]
    assert all(item['model'].get('owner_ledger', 'composite') == owner_ledger for item in models), 'Do not mix allocation ledgers'
    assert len({item['model']['id'] for item in models}) == len(models)
    owners = defaultdict(list)
    for item in models:
        model = item['model']
        owner = (model['interface_id'], model['machine_id'], model['phase'], model['usage_task_id'])
        owners[owner].append(model)
    budgets = []
    for owner, members in owners.items():
        fraction = sum(model['route_execution_probability'] * model['subtask_panel_budget_share']
                       for model in members if model.get('allocation_status', 'active') == 'active')
        assert fraction <= 1 + 1e-12, ('Parent action overallocated', owner, fraction)
        if len(members) > 1:
            assert all(model.get('subtask_partition_assumption') for model in members), ('Declare disjoint attention ownership', owner)
        budgets.append({'owner_ledger': owner_ledger, 'interface_id': owner[0], 'machine_id': owner[1], 'phase': owner[2],
                        'usage_task_id': owner[3], 'model_ids': [model['id'] for model in members],
                        'allocated_parent_fraction': fraction, 'unresolved_parent_fraction': max(0, 1 - fraction),
                        'encounter_aggregation': 'unresolved; task-route encounters may overlap and must not be summed'})
    return {'owner_ledger': owner_ledger, 'aggregation': 'Isolated partial workflows; do not add configuration alternatives or indices across models. Complete screen scores remain unresolved.', 'registry_sha256': hashlib.sha256(registry_path.read_bytes()).hexdigest(), 'parent_action_budgets': budgets, 'models': models}


def render(data):
    sections = []
    for item in data['models']:
        model = item['model']
        rows = []
        for result in item['results']:
            for state in result['states']:
                cells = [result['scenario_id'], result['configuration_id'].replace('-', ' '), state['screen_title'], result['denominator']]
                cells += ['–'.join(f'{number:.3g}' for number in state[key]) for key in ['encounters', 'partial_panel_minutes']]
                cells.append(str(state['partial_task_demand_index']))
                cells.append('–'.join(f'{number:.2f}' for number in state['partial_index_sensitivity_range']))
                rows.append('<tr>' + ''.join('<td>' + html.escape(cell) + '</td>' for cell in cells) + '</tr>')
        citation_rows = []
        for configuration in item['configurations']:
            for edge in configuration['edge_evidence']:
                citations = '; '.join(citation['source'] + ': ' + citation.get('locator', 'locator unknown') for citation in edge['evidence'])
                cells = [configuration['id'], edge['id'], edge['from'] + ' → ' + edge['to'], edge['conditions'] or 'No extra condition recorded; applicability still requires review', citations]
                citation_rows.append('<tr>' + ''.join('<td>' + html.escape(cell) + '</td>' for cell in cells) + '</tr>')
        source_links = []
        for source in item['source_documents']:
            label = source['id'] + ': ' + source['title'] + ' — ' + source.get('version', 'version unspecified')
            url = source.get('url') or ''
            link = '<a href="' + html.escape(url, quote=True) + '">' + html.escape(label) + '</a>' if url.startswith(('https://', 'http://')) else html.escape(label)
            source_links.append('<li>' + link + '</li>')
        citations_html = '<details><summary>Recorded route conditions and source citations</summary><ul>' + ''.join(source_links) + '</ul><div style="overflow-x:auto"><table><thead><tr><th>Configuration</th><th>Edge</th><th>Transition</th><th>Recorded condition</th><th>Primary locator</th></tr></thead><tbody>' + ''.join(citation_rows) + '</tbody></table></div><p>Source claims are inherited from the recorded corpus, not a fresh hardware or manual requalification. Quoted snippets are retained in the downloadable allocation data.</p></details>'
        budget_share = model['route_execution_probability'] * model['subtask_panel_budget_share']
        description = f"Assumed route probability {model['route_execution_probability']:.0%}; assumed subtask attention share {model['subtask_panel_budget_share']:.0%}. This model allocates {budget_share:.0%} of parent panel attention. The parent-action table below combines declared disjoint subtasks and shows the remaining unresolved fraction."
        if model.get('allocation_status') == 'held-source-route':
            description = ('Held pending source-route evidence. No state encounters, minutes or importance are emitted; '
                           'the parent budget remains unresolved. Authored probabilities and shares are preserved, '
                           'not applied. Reason: ' + model['hold_reason'])
        requirements = ''.join('<li>' + html.escape(configuration['requirement']) + '</li>' for configuration in model['configurations'])
        limits = ''.join('<li>' + html.escape(limit) + '</li>' for limit in model['limits'])
        sections.append('<details><summary>' + html.escape(model['title']) + '</summary><p>' + html.escape(model['scope']) + '</p><p>' + html.escape(description) + '</p><p>' + html.escape(model['assumption_status']) + '</p><h3>Alternative configuration requirements</h3><ul>' + requirements + '</ul><div style="overflow-x:auto"><table><thead><tr><th>Scenario</th><th>Configuration</th><th>State</th><th>Denominator</th><th>Encounters</th><th>Partial panel minutes</th><th>Partial task demand index</th><th>Nine-case sensitivity range</th></tr></thead><tbody>' + ''.join(rows) + '</tbody></table></div><h3>Limits</h3><ul>' + limits + '</ul>' + citations_html + '</details>')
    unique_states = {(item['model']['interface_id'], state) for item in data['models'] for configuration in item['configurations'] for state in configuration['state_sequence']}
    records = json.loads((Path(__file__).resolve().parent / 'catalog.json').read_text())['screens']
    references = sum(row.get('entity_kind') == 'physical-reference' for row in records)
    candidates = len(records) - references
    coverage_text = f'Corpus coverage: these models touch {len(unique_states):,} unique operational candidates out of {candidates:,}; another {candidates-len(unique_states):,} candidates have no individual task allocation in this ledger. The {len(records):,} retained records also include {references:,} static references, which are not applicable to screen attention. Candidate identity is not individual entity certification. Configuration/profile rows repeat states. Complete scores remain unresolved for every operational candidate.'
    budget_rows = []
    for budget in data['parent_action_budgets']:
        cells = [budget['interface_id'], budget['phase'], budget['usage_task_id'],
                 str(len(budget['model_ids'])), f"{budget['allocated_parent_fraction']:.1%}",
                 f"{budget['unresolved_parent_fraction']:.1%}"]
        budget_rows.append('<tr>' + ''.join('<td>' + html.escape(cell) + '</td>' for cell in cells) + '</tr>')
    sections.append('<details><summary>Parent-action attention reservations and unresolved remainder</summary><p>Separate interfaces, phases and user scenarios are alternatives, not population totals. Reservations rely on declared disjoint subtask attention; overlapping navigation encounters are not summed. Tasks absent from this table remain entirely unresolved.</p><div style="overflow-x:auto"><table><thead><tr><th>Interface</th><th>Phase</th><th>Action</th><th>Models</th><th>Reserved attention</th><th>Unresolved attention</th></tr></thead><tbody>' + ''.join(budget_rows) + '</tbody></table></div></details>')
    return '<section class="findings"><h2>Explicit partial task-to-screen allocations</h2><p>These isolated analytical workflows follow cited source-graph transitions. Every route has one action owner. Re-entering a state counts another encounter; attention fractions sum to one within each route, and unresolved parent attention remains visible. Configuration alternatives and partial indices must never be added together.</p><p>Each index compares only states in its task route using fixed high-end normalizers and a 65% encounter / 35% attention weighting. Sensitivity varies low/midpoint/high budget endpoints and encounter weights 0.30/0.65/0.90: finite analytical cases, not confidence limits. Route probability and state attention shares stay fixed. It is not a complete screen importance score. Other tasks and encounters shared across workflows remain unresolved.</p>' + ''.join(sections) + '<p>' + html.escape(coverage_text) + ' <a href="panel-task-research/allocation-coverage.json" download>Inspect every state’s allocation gaps</a>.</p><p><a href="panel-task-research/screen-allocation-pilot.json" download>Inspect route citations, assumptions and conserved attention budgets</a></p></section>'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    arguments = parser.parse_args()
    folder = Path(__file__).resolve().parent
    output = folder / 'screen-allocation-pilot.json'
    document = folder.parent / 'panel-task-research.html'
    data = generate()
    rendered = '<!-- allocation-pilot:start -->' + render(data) + '<!-- allocation-pilot:end -->'
    text = document.read_text()
    if arguments.verify_only:
        assert json.loads(output.read_text()) == data, 'Allocation pilot is stale'
        assert rendered in text, 'Allocation presentation is stale'
    else:
        output.write_text(json.dumps(data, indent=2, ensure_ascii=False) + '\n')
        if '<!-- allocation-pilot:start -->' in text:
            text, count = re.subn(r'<!-- allocation-pilot:start -->.*?<!-- allocation-pilot:end -->', lambda match: rendered, text, flags=re.S)
            assert count == 1
        else:
            assert text.count('<main id="research-app">') == 1
            text = text.replace('<main id="research-app">', rendered + '<main id="research-app">')
        document.write_text(text)
    print(json.dumps({'type': 'result', 'status': 'pass', 'workflows': len(data['models']), 'configuration_scenarios': sum(len(item['results']) for item in data['models']), 'partial_state_records': sum(len(result['states']) for item in data['models'] for result in item['results']), 'complete_screen_scores': 0}))


if __name__ == '__main__':
    main()
