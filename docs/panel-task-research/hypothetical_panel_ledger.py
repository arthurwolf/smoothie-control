"""Conserved hypothetical attention within one exclusive owner and phase.

Each owner part keeps its own count, active minutes and UI minutes. Count-proportion
intervals express an explicit maximal-nesting assumption, not observed overlap.
"""
from __future__ import annotations

from collections import defaultdict
import math

from hypothetical_scoring import number

ROLE_WEIGHTS = {'glance': 1, 'read': 2, 'edit': 4}
TOLERANCE = 1e-9


def _close(actual, expected, label):
    if not math.isclose(actual, expected, rel_tol=TOLERANCE, abs_tol=TOLERANCE):
        raise ValueError(f'{label} does not conserve: {actual} != {expected}')


def _parts_index(owner_id, parts):
    result = {}
    for part in parts:
        part_id = part['part_id']
        if part_id in result:
            raise ValueError('Duplicate owner part: ' + part_id)
        count = number(part['event_count'], 'part event count')
        active = number(part['active_budget_minutes'], 'part active budget')
        ui = number(part['ui_budget_minutes'], 'part UI budget')
        if ui > active + TOLERANCE or (not count and (active or ui)):
            raise ValueError('Owner part budget/count mismatch: ' + part_id)
        result[part_id] = dict(part_id=part_id, owner_id=owner_id,
                               event_count=count, active_budget_minutes=active,
                               ui_budget_minutes=ui)
    return result


def _components(binding, parts, aliases, record_keys):
    if binding is None:
        return {}
    if binding['part_id'] not in parts:
        raise ValueError('Binding names missing owner part: ' + binding['part_id'])
    selected = {}
    share_total = 0.0
    for raw in binding['components']:
        cid = raw['component_id']
        if cid in selected:
            raise ValueError('Duplicate component: ' + cid)
        share = number(raw['ui_share'], 'component UI share', 1)
        share_total += share
        participation = raw['participation']
        if participation not in ('required', 'optional'):
            raise ValueError('Invalid participation: ' + cid)
        if participation == 'optional' and not raw.get('optional_cohort_id'):
            raise ValueError('Optional component needs a cohort: ' + cid)
        members = {}
        for member in raw['members']:
            sid = member['state_id']
            if member['role'] not in ROLE_WEIGHTS:
                raise ValueError('Unknown member role: ' + sid)
            root = aliases.get(sid, sid)
            if root not in record_keys:
                raise ValueError('Unknown or excluded state member: ' + sid)
            members[root] = max(members.get(root, 0), ROLE_WEIGHTS[member['role']])
        if not members or not share:
            raise ValueError('Empty/zero-share component cannot establish participation: ' + cid)
        selected[cid] = dict(component_id=cid, ui_share=share,
                             participation=participation,
                             optional_cohort_id=raw.get('optional_cohort_id'),
                             members=members)
    if share_total > 1 + TOLERANCE:
        raise ValueError('Component reservations exceed owner-part UI')
    return selected


def compile_owner(owner_id, parts, binding_by_part, record_keys,
                  optional_probabilities=None, case_id='reference', flat=False,
                  aliases=None):
    """Return a scope_raw episode and per-part receipts for one owner.

    ``record_keys`` maps canonical state IDs to result record keys. Aliases map
    alternate state IDs directly to canonical IDs. Repeated images therefore
    do not multiply member weight or state-use episodes.
    """
    aliases = aliases or {}
    optional_probabilities = optional_probabilities or {}
    indexed = _parts_index(owner_id, parts)
    if set(binding_by_part) - set(indexed):
        raise ValueError('A binding references a missing owner part')
    selected = {}
    for pid, binding in binding_by_part.items():
        if binding['owner_id'] != owner_id or binding['part_id'] != pid:
            raise ValueError('Binding owner/part mismatch')
        selected[pid] = _components(binding, indexed, aliases, record_keys)
    count = max((p['event_count'] for p in indexed.values()), default=0)
    active_total = math.fsum(p['active_budget_minutes'] for p in indexed.values())
    ui_total = math.fsum(p['ui_budget_minutes'] for p in indexed.values())
    _close(active_total, ui_total + math.fsum(
        p['active_budget_minutes'] - p['ui_budget_minutes'] for p in indexed.values()),
        'Owner active partition')
    if not count:
        episode = dict(episode_id=owner_id, owner_id=owner_id, event_count=0,
                       active_minutes_per_episode=0, ui_attention_fraction=0,
                       alternatives=[dict(alternative_id='empty', probability=1,
                                          active_state_keys=[], attention_allocations=[],
                                          unresolved_ui_share=1)])
        receipt = dict(owner_id=owner_id, event_count=0, active_budget_minutes=0,
                       ui_budget_minutes=0, allocated_attention_minutes=0,
                       unresolved_attention_minutes=0, other_active_minutes=0,
                       parts=[{**p, 'allocated_attention_minutes': 0,
                               'unresolved_attention_minutes': 0} for p in indexed.values()])
        return episode, receipt

    ratios = {pid: p['event_count'] / count for pid, p in indexed.items()}
    probabilities = {}
    for comps in selected.values():
        for c in comps.values():
            if c['participation'] != 'optional':
                continue
            cohort = c['optional_cohort_id']
            if cohort not in optional_probabilities:
                raise ValueError('Unknown optional cohort: ' + cohort)
            probability = number(optional_probabilities[cohort], 'optional probability', 1)
            probabilities[cohort] = probability
    points = {0.0, 1.0, *ratios.values()}
    for pid, comps in selected.items():
        ratio = ratios[pid]
        for c in comps.values():
            if c['participation'] == 'optional':
                points.add(ratio * probabilities[c['optional_cohort_id']])
    ordered = sorted(points)
    branches = []
    expected_allocated = 0.0
    for branch_no, (low, high) in enumerate(zip(ordered, ordered[1:])):
        if high - low <= 1e-15:
            continue
        q = (low + high) / 2
        branch_active = branch_ui = 0.0
        state_ui = defaultdict(float)
        for pid, part in indexed.items():
            if not part['event_count'] or q >= ratios[pid]:
                continue
            active = part['active_budget_minutes'] / part['event_count']
            ui = part['ui_budget_minutes'] / part['event_count']
            branch_active += active
            branch_ui += ui
            local_q = q / ratios[pid]
            for component in selected.get(pid, {}).values():
                if (component['participation'] == 'optional'
                        and local_q >= probabilities[component['optional_cohort_id']]):
                    continue
                reserved = ui * component['ui_share']
                weights = {sid: 1 if flat else weight
                           for sid, weight in component['members'].items()}
                denominator = sum(weights.values())
                for sid, weight in weights.items():
                    state_ui[sid] += reserved * weight / denominator
        allocated = math.fsum(state_ui.values())
        if allocated > branch_ui + TOLERANCE:
            raise ValueError('Branch allocation exceeds its UI budget')
        expected_allocated += count * (high-low) * allocated
        if branch_ui:
            allocations = [dict(record_key=record_keys[sid], share=value/branch_ui)
                           for sid, value in sorted(state_ui.items()) if value > 0]
            residual = max(0.0, (branch_ui - allocated) / branch_ui)
            active_keys = [item['record_key'] for item in allocations]
            _close(math.fsum(item['share'] for item in allocations) + residual,
                   1, 'Branch UI shares')
        else:
            allocations, active_keys, residual = [], [], 1.0
        branches.append(dict(alternative_id=f'quantile:{branch_no}',
                             probability=high-low,
                             active_minutes_per_episode=branch_active,
                             ui_attention_fraction=branch_ui/branch_active if branch_active else 0,
                             active_state_keys=active_keys,
                             attention_allocations=allocations,
                             unresolved_ui_share=residual))
    _close(math.fsum(x['probability'] for x in branches), 1, 'Branch probabilities')
    _close(math.fsum(count * x['probability'] * x['active_minutes_per_episode'] for x in branches),
           active_total, 'Owner active budget')
    _close(math.fsum(count * x['probability'] * x['active_minutes_per_episode']
                     * x['ui_attention_fraction'] for x in branches), ui_total, 'Owner UI budget')
    part_receipts = []
    for pid, part in indexed.items():
        allocated_fraction = 0.0
        for component in selected.get(pid, {}).values():
            if component['participation'] == 'required':
                probability = 1.0
            else:
                probability = probabilities[component['optional_cohort_id']]
            allocated_fraction += component['ui_share'] * probability
        allocated = part['ui_budget_minutes'] * allocated_fraction
        part_receipts.append({**part,
                              'allocated_attention_minutes': allocated,
                              'unresolved_attention_minutes': part['ui_budget_minutes']-allocated})
    _close(expected_allocated,
           math.fsum(p['allocated_attention_minutes'] for p in part_receipts),
           'Part allocation receipts')
    # Sum/product roundoff can exceed a fully allocated budget by a few ulps;
    # conservation has been checked above, so only clip this validated boundary.
    if expected_allocated > ui_total:
        _close(expected_allocated, ui_total, 'Fully allocated UI budget')
        expected_allocated = ui_total
    receipt = dict(owner_id=owner_id, event_count=count,
                   active_budget_minutes=active_total, ui_budget_minutes=ui_total,
                   allocated_attention_minutes=expected_allocated,
                   unresolved_attention_minutes=ui_total-expected_allocated,
                   other_active_minutes=active_total-ui_total,
                   parts=part_receipts)
    episode = dict(episode_id=owner_id, owner_id=owner_id, event_count=count,
                   active_minutes_per_episode=active_total/count,
                   ui_attention_fraction=ui_total/active_total if active_total else 0,
                   alternatives=branches)
    return episode, receipt
