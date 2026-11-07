"""Read the explicit, analyst-authored state and compatible-world registries.

Documentary conditions remain separate from quantitative attention assumptions.
No observed visits, configuration prevalence or manufacturer endorsement implied.
"""
import json
from collections import Counter
from pathlib import Path

from hypothetical_panel_attention import apply_conditional_overlay, validate_conditional_registry

ROLE_WEIGHTS = {'glance': 1, 'read': 2, 'edit': 4}


def validate_registry(folder: Path, model: dict) -> None:
    catalog = json.loads((folder / 'catalog.json').read_text())
    tasks = {t['id'] for t in json.loads((folder / 'tasks.json').read_text())['tasks']}
    identities = {(s['interface_id'], s['screen_id']) for s in catalog['screens']}
    records = model['records']
    keys = [(r['interface_id'], r['screen_id']) for r in records]
    if len(set(keys)) != len(keys) or set(keys) != identities:
        raise ValueError('Retained identity registry differs from authoritative catalogue')
    canonical = {r['state_id']: r for r in records if r['entity_status'] != 'alias'}
    normalized_machines = set(json.loads((folder / 'supplemental-model.json').read_text())['normalized_machine_ids'])
    if any(c['machine_id'] not in normalized_machines for c in model['configurations']):
        raise ValueError('Configuration machine ID is outside owner normalized vocabulary')
    config_ids = [c['configuration_id'] for c in model['configurations']]
    if len(set(config_ids)) != len(config_ids):
        raise ValueError('Duplicate configuration identity')
    for r in records:
        if not set(r['task_ids']) <= tasks:
            raise ValueError('Unknown canonical task')
        if r['attention_owner_id'] not in {r['interface_id'], 'external-phone-computer'}:
            raise ValueError('Unknown attention owner')
        if r['entity_status'] == 'alias' and r['state_id'] not in canonical:
            raise ValueError('Alias must refer directly to a canonical retained state')
        if r['role'] is None:
            # A documented display surface does not establish an attention role.
            # These records stay outside every allocatable task/configuration.
            reason = r.get('hold_reason')
            if (r['entity_status'] != 'unresolved' or r['task_ids']
                    or r.get('source_task_ids') or r.get('compatible_configuration_ids')
                    or r.get('component_id') is not None
                    or r.get('attention_role_weight') is not None
                    or not isinstance(reason, str) or not reason.strip()):
                raise ValueError('Unallocated documentary state requires an explicit hold and no allocation metadata')
        elif r['role'] not in ROLE_WEIGHTS:
            raise ValueError('Unknown attention role')
        if r.get('participation') == 'explicit_nonuse' and (r['task_ids'] or r.get('source_task_ids') or not r.get('explicit_nonuse_reason')):
            raise ValueError('Explicit nonuse requires empty tasks and authored reason')
        if r['entity_status'] == 'assumed_state' and not (r['task_ids'] or r.get('source_task_ids')) and r.get('participation') != 'explicit_nonuse':
            raise ValueError('Active state needs explicit task linkage')
        if r['relationship'] == 'caller-dependent surface' and not r.get('caller_state_ids'):
            raise ValueError('Caller-dependent state has no named caller')
    for c in model['configurations']:
        if len(set(c['eligible_state_ids'])) != len(c['eligible_state_ids']):
            raise ValueError('Duplicate active state in configuration')
        for sid in c['eligible_state_ids']:
            if sid not in canonical:
                raise ValueError('Unknown eligible state')
            r = canonical[sid]
            if r['interface_id'] != c['interface_id'] or r['entity_status'] != 'assumed_state':
                raise ValueError('Physical reference, hold or foreign state cannot participate')
            if c['configuration_id'] not in r['compatible_configuration_ids']:
                raise ValueError('State is incompatible with configuration')
    if any(r.get('source_task_ids') for r in records) or any(c.get('conditional_world_id') for c in model['configurations']):
        validate_conditional_registry(folder, model)
    covered = {s for c in model['configurations'] for s in c['eligible_state_ids']}
    for r in records:
        if r['entity_status'] in {'assumed_state', 'alias'} and r['state_id'] not in covered:
            raise ValueError('Active candidate lacks compatible context')


def resolve_hypothetical_states(folder: Path) -> dict:
    registry = json.loads((folder / 'hypothetical-state-assumptions.json').read_text())
    worlds = json.loads((folder / 'hypothetical-configurations.json').read_text())
    model = {'records': registry['records'], 'configurations': worlds['configurations']}
    if (folder / 'hypothetical-panel-attention.json').exists():
        model = apply_conditional_overlay(folder, model)
    validate_registry(folder, model)
    counts = Counter(r['entity_status'] for r in model['records'])
    model['summary'] = {
        'retained_records': len(model['records']), 'dispositions': dict(counts),
        'configuration_count': len(model['configurations']),
        'role_weights': ROLE_WEIGHTS, 'flat_role_weights': dict.fromkeys(ROLE_WEIGHTS, 1),
        'basis': registry['basis'], 'measured_behavior': False,
        'allocation_rule': 'Normalize task components first; normalize representation views inside each component and branch.',
    }
    return model
