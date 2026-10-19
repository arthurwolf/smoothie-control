"""Pure accounting for declared hypothetical state-use episodes and attention.

No graph topology, population prevalence, or observed visitation is inferred here.
The authoring layer owns compatibility and task boundaries; this layer rejects
invalid resolved ledgers and computes reproducible fixed-reference indices.
"""
import math
from collections import defaultdict


def number(value, label, maximum=None):
    if (not isinstance(value, (int, float)) or isinstance(value, bool)
            or not math.isfinite(value) or value < 0
            or (maximum is not None and value > maximum)):
        raise ValueError('Invalid nonnegative finite ' + label)
    return value


def unique_rows(rows, key, label):
    result = {}
    for row in rows:
        identity = row[key]
        if not isinstance(identity, str) or not identity or identity in result:
            raise ValueError('Missing/duplicate ' + label)
        result[identity] = row
    return result


def resolve_aliases(records):
    resolved = {}
    for key in records:
        chain = set()
        current = key
        while records[current].get('alias_of'):
            if current in chain:
                raise ValueError('Cyclic state alias')
            chain.add(current)
            current = records[current]['alias_of']
            if current not in records:
                raise ValueError('Unknown alias target')
        resolved[key] = current
    return resolved


def scope_raw(ledger):
    """Validate and evaluate each declared case before any normalization."""
    scope = ledger['scope']
    policy = ledger['policy']
    number(scope['horizon_length'], 'horizon length')
    if (scope['horizon_unit'] not in ('day', 'commissioning_episode', 'conditional_event')
            or scope['horizon_length'] < 1
            or policy['frequency_metric'] != 'state_use_episodes'
            or policy['episode_phase_policy'] != 'one_phase_per_episode'):
        raise ValueError('Unsupported horizon or episode policy')
    records = unique_rows(ledger['records'], 'record_key', 'record')
    aliases = resolve_aliases(records)
    episodes = unique_rows(ledger['episodes'], 'episode_id', 'episode')
    unique_rows(ledger['episodes'], 'owner_id', 'exclusive owner')
    participating = {key for episode in episodes.values() for branch in episode['alternatives']
                     for key in branch['active_state_keys']}
    participating_roots = {aliases[key] for key in participating if key in aliases}
    for key, record in records.items():
        if (aliases[key] == key and record['disposition'] == 'modelled'
                and key not in participating_roots and not record.get('explicit_nonuse_reason')):
            raise ValueError('Missing participation or explicit nonuse declaration: ' + key)
    cases = unique_rows(ledger['cases'], 'case_id', 'case')
    if policy['selected_case_id'] not in cases:
        raise ValueError('Unknown selected case')
    priors = ledger['parameter_priors']
    for key, prior in priors.items():
        low, base, high = [number(prior[x], 'prior ' + key) for x in ('low', 'base', 'high')]
        if not low <= base <= high:
            raise ValueError('Unordered parameter prior ' + key)
    raw_cases = []
    for case_id, case in cases.items():
        overrides = case['parameter_overrides']
        if not set(overrides) <= set(priors):
            raise ValueError('Unknown parameter override')
        parameters = {key: overrides.get(key, row['base']) for key, row in priors.items()}
        for key, value in parameters.items():
            number(value, 'parameter ' + key)
            if not priors[key]['low'] <= value <= priors[key]['high']:
                raise ValueError('Parameter outside declared prior ' + key)

        def scalar(value, label, maximum=None):
            if isinstance(value, dict):
                key = value.get('parameter_id')
                if key not in parameters:
                    raise ValueError('Unknown parameter reference')
                value = 1 - parameters[key] if value.get('complement', False) else parameters[key]
            return number(value, label, maximum)

        demand = {key: {'state_use_episodes': 0., 'attention_minutes': 0.}
                  for key, row in records.items() if aliases[key] == key and row['disposition'] == 'modelled'}
        budget = allocated = unresolved = other = 0.
        for episode in episodes.values():
            count = scalar(episode['event_count'], 'event count')
            minutes = scalar(episode['active_minutes_per_episode'], 'duration')
            fraction = scalar(episode['ui_attention_fraction'], 'UI fraction', 1)
            alternatives = unique_rows(episode['alternatives'], 'alternative_id', 'alternative')
            probability_sum = 0.
            for alternative in alternatives.values():
                probability = scalar(alternative['probability'], 'branch probability', 1)
                probability_sum += probability
                branch_minutes = scalar(alternative.get('active_minutes_per_episode', minutes), 'branch duration')
                branch_fraction = scalar(alternative.get('ui_attention_fraction', fraction), 'branch UI fraction', 1)
                branch_budget = count * probability * branch_minutes * branch_fraction
                number(branch_budget, 'derived UI budget')
                budget += branch_budget
                other += count * probability * branch_minutes * (1 - branch_fraction)
                active = alternative['active_state_keys']
                if len(active) != len(set(active)) or not set(active) <= set(records):
                    raise ValueError('Unknown/duplicate active state')
                roots = {aliases[key] for key in active}
                if not roots <= set(demand):
                    raise ValueError('Incompatible or excluded state participation')
                if active and count * probability > 0 and branch_minutes * branch_fraction == 0:
                    raise ValueError('Zero-attention transit cannot count active state use')
                shares = defaultdict(float)
                for allocation in alternative['attention_allocations']:
                    key = allocation['record_key']
                    if key not in records or aliases[key] not in roots:
                        raise ValueError('Attention allocated to inactive state')
                    shares[aliases[key]] += scalar(allocation['share'], 'attention share', 1)
                if any(shares[key] <= 0 for key in roots):
                    raise ValueError('Active state without positive attention allocation')
                residual = scalar(alternative['unresolved_ui_share'], 'unresolved UI share', 1)
                if not math.isclose(sum(shares.values()) + residual, 1, abs_tol=1e-10):
                    raise ValueError('Attention allocation does not conserve branch budget')
                # A stable order keeps aggregate audit totals reproducible
                # across Python hash seeds without changing per-state demand.
                for key in sorted(roots):
                    demand[key]['state_use_episodes'] += count * probability
                    demand[key]['attention_minutes'] += branch_budget * shares[key]
                    allocated += branch_budget * shares[key]
                unresolved += branch_budget * residual
            if not math.isclose(probability_sum, 1, abs_tol=1e-10):
                raise ValueError('Participation alternatives do not sum to one')
        if not math.isclose(allocated + unresolved, budget, rel_tol=1e-9, abs_tol=1e-8):
            raise ValueError('Scope attention is not conserved')
        for value in (budget, allocated, unresolved, other):
            number(value, 'derived scope total')
        for row in demand.values():
            for value in row.values():
                number(value, 'derived state demand')
        raw_cases.append({'case_id': case_id, 'demand': demand, 'audit': {
            'case_id': case_id, 'ui_budget_minutes': budget,
            'allocated_attention_minutes': allocated,
            'unresolved_attention_minutes': unresolved,
            'other_unclassified_active_minutes': other}})
    return {'ledger': ledger, 'records': records, 'aliases': aliases, 'cases': raw_cases}


def evaluate_scopes(ledgers):
    """Freeze one reference across each named comparator's profiles and cases."""
    scope_ids = [x['scope']['scope_id'] for x in ledgers]
    if len(set(scope_ids)) != len(scope_ids):
        raise ValueError('Duplicate scope identity')
    raw = [scope_raw(ledger) for ledger in ledgers]
    groups = defaultdict(list)
    for item in raw:
        groups[item['ledger']['scope']['comparator_id']].append(item)
    outputs = {}
    for comparator, items in groups.items():
        units = {(x['ledger']['scope']['horizon_unit'], x['ledger']['scope']['horizon_length'],
                  x['ledger']['policy']['frequency_reference'], x['ledger']['policy']['attention_reference_minutes']) for x in items}
        if len(units) != 1:
            raise ValueError('Comparator mixes incompatible horizons or units')
        _, _, u0, t0 = next(iter(units))
        number(u0, 'episode reference'); number(t0, 'attention reference')
        if not u0 or not t0:
            raise ValueError('Reference scales must be positive')
        all_demands = [d for item in items for case in item['cases'] for d in case['demand'].values()]
        # log(1+x/reference) without overflowing the intermediate quotient.
        def log_ratio(value, reference):
            if not value:
                return 0.
            exponent = math.log(value) - math.log(reference)
            return max(exponent, 0) + math.log1p(math.exp(-abs(exponent)))

        lu = max((log_ratio(d['state_use_episodes'], u0) for d in all_demands), default=0)
        lt = max((log_ratio(d['attention_minutes'], t0) for d in all_demands), default=0)
        for item in items:
            policy = item['ledger']['policy']
            weights = policy['tested_frequency_weights']
            for weight in weights:
                number(weight, 'frequency weight', 1)
            selected_weight = number(policy['frequency_weight'], 'selected weight', 1)
            if selected_weight not in weights:
                raise ValueError('Selected weight absent from tested weights')
            scores, ranks, quartile = defaultdict(list), defaultdict(list), defaultdict(int)
            selected = {}
            evaluated = []
            for case in item['cases']:
                for weight in weights:
                    values = {key: 100 * (weight * (log_ratio(d['state_use_episodes'], u0) / lu if lu else 0)
                              + (1 - weight) * (log_ratio(d['attention_minutes'], t0) / lt if lt else 0))
                              for key, d in case['demand'].items()}
                    order = sorted(values, key=lambda key: (-values[key], key))
                    prior_score, rank = None, 0
                    for index, key in enumerate(order):
                        value = values[key]
                        if prior_score is None or not math.isclose(value, prior_score, abs_tol=1e-9):
                            rank = index + 1
                        prior_score = value
                        scores[key].append(value); ranks[key].append(rank)
                        quartile[key] += rank <= max(1, math.ceil(len(order) / 4))
                        if case['case_id'] == policy['selected_case_id'] and weight == selected_weight:
                            selected[key] = value
                    evaluated.append({'case_id': case['case_id'], 'frequency_weight': weight, 'scores': values})
            base = next(case for case in item['cases'] if case['case_id'] == policy['selected_case_id'])
            results = []
            for key, record in item['records'].items():
                if item['aliases'][key] != key:
                    results.append({'record_key': key, 'status': 'alias', 'alias_of': item['aliases'][key],
                                    'score': None, 'state_use_episodes': None, 'attention_minutes': None})
                    continue
                if key not in base['demand']:
                    results.append({'record_key': key, 'status': record['disposition'], 'score': None,
                                    'state_use_episodes': None, 'attention_minutes': None,
                                    'reason': record.get('hold_reason')})
                    continue
                demand = base['demand'][key]
                results.append({'record_key': key, 'status': 'estimated' if max(scores[key]) > 0 else 'explicit_zero',
                                **demand, 'score': selected[key],
                                'tested_score_range': [min(scores[key]), max(scores[key])],
                                'tested_rank_range': [min(ranks[key]), max(ranks[key])],
                                'top_quartile_named_cases': quartile[key],
                                'weighted_case_count': len(evaluated)})
            outputs[item['ledger']['scope']['scope_id']] = {
                'scope': item['ledger']['scope'], 'frequency_log_denominator': lu,
                'attention_log_denominator': lt, 'case_count': len(item['cases']),
                'weighted_evaluation_count': len(evaluated), 'results': results,
                'case_audits': [case['audit'] for case in item['cases']],
                'case_results': [{'case_id': case['case_id'], 'demand': case['demand']} for case in item['cases']]}
    return [outputs[key] for key in scope_ids]


def evaluate_scope(ledger):
    return evaluate_scopes([ledger])[0]
