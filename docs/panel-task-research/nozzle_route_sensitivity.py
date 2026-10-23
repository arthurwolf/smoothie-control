"""Standalone analytical nozzle-route supplement; never changes complete scores."""
import hashlib
import json
import math
from pathlib import Path

CONFIGURATION = 'waterjet-wazer-v7:v7-conditional-attention'
WORLD = 'wazer_v7_conditional_attention_v1'
PROFILES = ('occasional', 'prototype', 'repeat-production')
CASES = ('reference', 'joint-low', 'joint-high', 'frequency-low', 'frequency-high',
         'duration-low', 'duration-high', 'fraction-low', 'fraction-high', 'flat-role',
         'phase-vertex:day-to-day', 'phase-vertex:debugging', 'phase-vertex:maintenance',
         'optional-off', 'optional-on')
RECORD = 'waterjet-wazer-v7/lift-nozzle'


def number(value, name):
    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value) or value < 0:
        raise ValueError(f'{name} must be finite and nonnegative')
    return value


def allocate(receipt, q):
    """Transfer a fixed share within inherited owner UI, without changing budgets."""
    q = number(q, 'q')
    if q > 1:
        raise ValueError('q must be in [0,1]')
    n = number(receipt['event_count'], 'event_count')
    a = number(receipt['active_budget_minutes'], 'active_budget_minutes')
    u = number(receipt['ui_budget_minutes'], 'ui_budget_minutes')
    if u > a or (n == 0 and a != 0):
        raise ValueError('inconsistent inherited owner budgets')
    allocation = q * .2 * u
    return dict(q=q, inherited_owner_events=n, inherited_owner_active_minutes=a,
        inherited_owner_ui_minutes=u, inherited_owner_other_active_minutes=a-u,
        hypothesized_prompt_episodes=q*n, allocated_ui_minutes=allocation,
        residual_owner_ui_minutes=u-allocation)


def generate_sensitivity(model, spec, source_hashes=None):
    """Pure transformation of parsed inputs. Reject missing/duplicate production cells."""
    binding = [b for b in spec['bindings'] if b.get('conditional_world_id') == WORLD
               and b.get('owner_id') == 'canonical:home' and b.get('part_id') == 'baseline']
    expected = dict(component_id='clearance_confirmation', ui_share=.2,
        participation='required', members=[dict(state_id='waterjet-wazer-v7:lift-nozzle', role='glance')])
    if len(binding) != 1 or binding[0].get('phases') != ['day-to-day'] or binding[0].get('components') != [expected]:
        raise ValueError('existing day-to-day clearance binding changed')
    selected = {}
    for audit in model['accounting_audit']:
        if audit.get('configuration_id') != CONFIGURATION or audit.get('phase') != 'debugging':
            continue
        key = (audit.get('profile_id'), audit.get('case_id'))
        if audit.get('conditional_world_id') != WORLD or key in selected:
            raise ValueError('foreign world or duplicate profile/case')
        owners = audit['owner_receipts']
        ids = [o['owner_id'] for o in owners]
        if len(ids) != len(set(ids)) or ids.count('canonical:home') != 1:
            raise ValueError('duplicate or missing owner')
        for owner in owners:
            allocate(owner, 0)
        selected[key] = next(o for o in owners if o['owner_id'] == 'canonical:home')
    if set(selected) != {(p,c) for p in PROFILES for c in CASES}:
        raise ValueError('expected exactly three profiles by fifteen cases')
    gaps = []
    for item in model['scopes']:
        scope = item['scope']
        if scope.get('configuration_id') != CONFIGURATION or scope.get('phase') not in ('debugging', 'steady-state'):
            continue
        for row in item['results']:
            if row.get('record_key') != RECORD:
                continue
            if row.get('status') != 'unresolved' or any(row.get(k) is not None for k in ('score', 'importance_score', 'state_use_episodes', 'attention_minutes')):
                raise ValueError('original nozzle gap must remain unresolved without complete metrics')
            gaps.append(dict(profile_id=scope['user_profile_id'], phase=scope['phase'], status='unresolved'))
    if len(gaps) != 6 or {(g['profile_id'],g['phase']) for g in gaps} != {(p,phase) for p in PROFILES for phase in ('debugging','steady-state')}:
        raise ValueError('expected six unique unresolved nozzle gaps')
    records = [dict(profile_id=p, case_id=c, owner_id='canonical:home', phase='debugging',
                    **allocate(selected[p,c], q)) for p in PROFILES for c in CASES for q in (0,1)]
    return dict(schema_version=1, supplement_id='nozzle_route_sensitivity_v1',
        basis='bounded analyst-authored conditional route sensitivity; not observed behavior',
        measured_behavior=False, complete_screen_estimate=False, normalized_score_produced=False,
        configuration_id=CONFIGURATION, conditional_world_id=WORLD, record_key=RECORD,
        source_hashes=dict(source_hashes or {}), source=dict(path='sources/wazer-user-manual-v7.pdf',
        url='https://wazer.com/wp-content/uploads/2022/08/WAZER-User-Manual-V7.0-Web.pdf',
        pdf_page=67, printed_page=61, prompt='Lift Nozzle Clear of Cut Bed Obstructions / Press OK To Home Machine'),
        assumptions=[
            'q is an authored fraction of inherited debugging home events hypothesized to revisit the file-selection clearance route.',
            'One prompt episode per selected event; equal UI burden per owner event; existing day-to-day 0.2 share transferred to debugging.',
            'q=0 and q=1 bound only this allocation family, not empirical frequency, all-screen attention or other owner routes.',
            'Manual PDF67/printed61 documents the file-selection prompt and homing function, not recovery-route equivalence or frequencies.',
            'Owner budgets stay fixed; residual UI remains unassigned by this supplement; all six original gaps remain unresolved.'],
        endpoint_records=records,
        reference_comparisons=[dict(profile_id=p, endpoints=[r for r in records if r['profile_id']==p and r['case_id']=='reference']) for p in PROFILES],
        preserved_unresolved_gaps=gaps)


def main():
    base = Path(__file__).resolve().parent
    names = ('hypothetical-results.json', 'hypothetical-panel-attention.json', 'sources/wazer-user-manual-v7.pdf',
             'nozzle_route_sensitivity.py', 'nozzle-route-sensitivity-method.md')
    hashes = {name: hashlib.sha256((base/name).read_bytes()).hexdigest() for name in names}
    output = generate_sensitivity(json.loads((base/names[0]).read_text()),
                                  json.loads((base/names[1]).read_text()), hashes)
    target = base/'nozzle-route-sensitivity.json'
    target.write_text(json.dumps(output, indent=2, allow_nan=False)+'\n')
    print(json.dumps(dict(type='result', path=str(target), endpoint_records=len(output['endpoint_records']),
                         reference_comparisons=len(output['reference_comparisons']), preserved_unresolved_gaps=6)))

if __name__ == '__main__':
    main()
