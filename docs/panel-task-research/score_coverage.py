#!/usr/bin/env python3
"""Summarize hypothetical score coverage without substituting across scopes."""
import argparse
import copy
from collections import Counter, defaultdict
import hashlib
import json
import math
from numbers import Real
from pathlib import Path

STATUSES = ('estimated', 'explicit_zero', 'unresolved', 'alias', 'not_applicable')
SCORED_STATUSES = frozenset(('estimated', 'explicit_zero'))
METADATA_FIELDS = ('entity_status', 'source_entity_kind', 'source_review_status', 'type_id', 'relationship')


def record_key(record):
    """Return the stable identity used by result rows."""
    try:
        return f"{record['interface_id']}/{record['screen_id']}"
    except KeyError as error:
        raise ValueError(f"record metadata missing {error.args[0]!r}") from error


def generate(data):
    """Aggregate every retained identity while keeping every scope disposition separate."""
    if not isinstance(data, dict):
        raise ValueError('input must be a JSON object')
    metadata = data.get('records')
    scopes = data.get('scopes')
    if metadata is not None and not isinstance(metadata, list):
        raise ValueError('records metadata must be an array when available')
    if not isinstance(scopes, list):
        raise ValueError('input must include scopes array')

    records = {}
    for record in metadata or []:
        key = record_key(record)
        if key in records:
            raise ValueError(f'duplicate record metadata identity: {key}')
        records[key] = record

    status_by_key = defaultdict(Counter)
    status_by_key_configuration = defaultdict(lambda: defaultdict(Counter))
    result_key_universe = set()
    status_totals = Counter()
    result_row_count = 0
    authored_by_key = defaultdict(list)
    authored_configurations = set()
    for scope_index, scoped in enumerate(scopes):
        if not isinstance(scoped, dict) or not isinstance(scoped.get('scope'), dict):
            raise ValueError(f'scope {scope_index} is missing scope metadata')
        scope_metadata = scoped['scope']
        configuration_id = scope_metadata.get('configuration_id')
        if not isinstance(configuration_id, str) or not configuration_id:
            raise ValueError(f'scope {scope_index} is missing configuration_id')
        rows = scoped.get('results')
        if not isinstance(rows, list):
            raise ValueError(f'scope {scope_index} is missing results array')
        seen_in_scope = set()
        for row_index, row in enumerate(rows):
            key = row.get('record_key') if isinstance(row, dict) else None
            status = row.get('status') if isinstance(row, dict) else None
            if not isinstance(key, str) or not key:
                raise ValueError(f'scope {scope_index} result {row_index} is missing record_key')
            if key in seen_in_scope:
                raise ValueError(f'duplicate record_key {key!r} in scope {scope_index}')
            seen_in_scope.add(key)
            if status not in STATUSES:
                raise ValueError(f'unknown status {status!r} for {key!r} in scope {scope_index}')
            if 'score' not in row:
                raise ValueError(f'missing score field for {key!r} in scope {scope_index}')
            score = row['score']
            if status == 'estimated':
                try:
                    finite_score = isinstance(score, Real) and not isinstance(score, bool) and math.isfinite(score)
                except (OverflowError, TypeError, ValueError):
                    finite_score = False
                if not finite_score:
                    raise ValueError(f'estimated score must be finite numeric for {key!r} in scope {scope_index}')
            elif status == 'explicit_zero':
                if not isinstance(score, Real) or isinstance(score, bool) or score != 0:
                    raise ValueError(f'explicit_zero score must equal zero for {key!r} in scope {scope_index}')
            elif score is not None:
                raise ValueError(f'{status} must have null score for {key!r} in scope {scope_index}')
            interface_id, separator, screen_id = key.partition('/')
            if (('interface_id' in row and row['interface_id'] != interface_id) or
                    ('screen_id' in row and (not separator or row['screen_id'] != screen_id))):
                raise ValueError(f'identity fields disagree with record_key {key!r} in scope {scope_index}')
            partial_fields = ('allocated_state_use_episodes', 'allocated_attention_minutes')
            if any(field in row for field in partial_fields):
                if status != 'unresolved' or row.get('owner_coverage_complete') is not False:
                    raise ValueError('authored partial contribution requires unresolved owner coverage')
                if any(field not in row for field in partial_fields):
                    raise ValueError('authored partial quantity pair must be explicit')
                unknown_pair = all(row[field] is None for field in partial_fields)
                for field in (() if unknown_pair else partial_fields):
                    value = row.get(field)
                    try:
                        valid = (isinstance(value, Real) and not isinstance(value, bool)
                                 and math.isfinite(value) and value >= 0)
                    except (OverflowError, TypeError, ValueError):
                        valid = False
                    if not valid:
                        raise ValueError(f'authored partial {field} must be finite nonnegative numeric')
                owners = row.get('unresolved_owner_ids')
                if not isinstance(owners, list) or not owners or any(
                        not isinstance(owner, str) or not owner.strip() for owner in owners):
                    raise ValueError('authored partial contribution requires unresolved owners')
                authored_by_key[key].append({
                    'scope': copy.deepcopy(scope_metadata),
                    'scalar_case_id': 'reference',
                    'allocated_state_use_episodes': row['allocated_state_use_episodes'],
                    'allocated_attention_minutes': row['allocated_attention_minutes'],
                    'owner_coverage_complete': False,
                    'unresolved_owner_ids': list(owners),
                    'complete_screen_score': None,
                    'metric_warning': 'Task-attributed state-use episodes, not physical arrivals or distinct jobs. Missing owners remain unknown; alternatives and phases must not be summed.',
                })
                authored_configurations.add(configuration_id)
            result_key_universe.add(key)
            status_by_key[key][status] += 1
            status_by_key_configuration[key][configuration_id][status] += 1
            status_totals[status] += 1
            result_row_count += 1

    if metadata is not None and result_key_universe != set(records):
        missing_results = sorted(set(records) - result_key_universe)
        unknown_results = sorted(result_key_universe - set(records))
        raise ValueError('record universe mismatch: '
                         f'{len(missing_results)} metadata identities without results; '
                         f'{len(unknown_results)} result identities without metadata')

    record_results = []
    unresolved_keys = []
    wholly_unscored_keys = []
    partly_scored_keys = []
    unresolved_by_configuration = Counter()
    identity_universe = set(records) if metadata is not None else result_key_universe
    for key in sorted(identity_universe):
        metadata_row = records.get(key, {})
        inferred_interface, separator, inferred_screen = key.partition('/')
        counts = status_by_key[key]
        scored_count = sum(counts[status] for status in SCORED_STATUSES)
        unresolved_count = counts['unresolved']
        configuration_rows = {}
        for configuration_id, configuration_counts in sorted(status_by_key_configuration[key].items()):
            unresolved = configuration_counts['unresolved']
            if unresolved:
                configuration_rows[configuration_id] = unresolved
                unresolved_by_configuration[configuration_id] += unresolved
        if unresolved_count and scored_count:
            coverage = 'unresolved_but_scored_in_other_scope'
            partly_scored_keys.append(key)
        elif unresolved_count:
            coverage = 'unresolved_no_numeric_or_explicit_zero_anywhere'
            wholly_unscored_keys.append(key)
        elif scored_count:
            coverage = 'scored_without_unresolved_scopes'
        else:
            coverage = 'no_numeric_or_explicit_zero'
        if unresolved_count:
            unresolved_keys.append(key)
        item = {
            'record_key': key,
            'interface_id': metadata_row.get('interface_id', inferred_interface),
            'screen_id': metadata_row.get('screen_id', inferred_screen if separator else None),
            'coverage': coverage,
            'status_counts': {status: counts[status] for status in STATUSES},
            'has_numeric_or_explicit_zero': bool(scored_count),
            'unresolved_by_configuration': configuration_rows,
        }
        item.update({field: metadata_row[field] for field in METADATA_FIELDS if field in metadata_row})
        if authored_by_key[key]:
            item['authored_task_contributions'] = authored_by_key[key]
        record_results.append(item)

    wholly_rows = sum(status_by_key[key]['unresolved'] for key in wholly_unscored_keys)
    partly_rows = sum(status_by_key[key]['unresolved'] for key in partly_scored_keys)
    configuration_total = len(data.get('configurations', []))
    return {
        'schema_version': 1,
        'authored_contribution_summary': {
            'identities': sum(bool(rows) for rows in authored_by_key.values()),
            'scope_rows': sum(len(rows) for rows in authored_by_key.values()),
            'numeric_scope_rows': sum(row['allocated_attention_minutes'] is not None
                for rows in authored_by_key.values() for row in rows),
            'unknown_scope_rows': sum(row['allocated_attention_minutes'] is None
                for rows in authored_by_key.values() for row in rows),
            'complete_scores_inferred': 0,
            'wholly_unscored_identities_with_authored_contributions': sum(
                bool(authored_by_key[key]) for key in wholly_unscored_keys),
        },
        'authored_configuration_contexts': [copy.deepcopy(configuration)
            for configuration in data.get('configurations', [])
            if configuration.get('configuration_id') in authored_configurations],
        'method': 'Scope-local status aggregation. Estimates and explicit zeros in one scope never substitute for unresolved rows in another. Alias and not_applicable remain separate dispositions.',
        'summary': {
            'record_key_count': len(identity_universe),
            'scope_count': len(scopes),
            'configuration_count': configuration_total,
            'result_row_count': result_row_count,
            'status_counts': {status: status_totals[status] for status in STATUSES},
            'unresolved_rows': status_totals['unresolved'],
            'unresolved_keys': len(unresolved_keys),
            'wholly_unscored_unresolved_keys': len(wholly_unscored_keys),
            'wholly_unscored_unresolved_rows': wholly_rows,
            'partly_scored_unresolved_keys': len(partly_scored_keys),
            'partly_scored_unresolved_rows': partly_rows,
        },
        'unresolved_rows_by_configuration': [
            {'configuration_id': configuration_id, 'unresolved_rows': count}
            for configuration_id, count in sorted(unresolved_by_configuration.items())
        ],
        'records': record_results,
    }


def attach_partial_demand(report, cases):
    """Attach conditional demand without changing any complete-score disposition.

    Cases belong to their own declared scenario, not an inferred compatible
    configuration. Sensitivity levels, profiles and phases are never summed.
    """
    if not isinstance(cases, list):
        raise ValueError('supplemental cases must be an array')
    result = copy.deepcopy(report)
    records = {row['record_key']: row for row in result['records']}
    seen, identities, cells = set(), set(), 0
    for case in cases:
        if not isinstance(case, dict):
            raise ValueError('supplemental case must be an object')
        fields = ('record_key', 'scenario_id', 'user_profile_id', 'phase', 'assumption')
        if any(not isinstance(case.get(k), str) or not case[k].strip() for k in fields):
            raise ValueError('supplemental identity, scope and assumption must be nonempty strings')
        key = case['record_key']
        if key not in records:
            raise ValueError(f'unknown supplemental identity: {key}')
        if case.get('complete_screen_score') is not None:
            raise ValueError('supplemental demand cannot supply a complete score')
        identity = tuple(case[k] for k in fields[:-1])
        if identity in seen:
            raise ValueError(f'duplicate supplemental scope: {identity}')
        seen.add(identity)
        levels = case.get('levels')
        if not isinstance(levels, list) or not levels:
            raise ValueError('supplemental case requires sensitivity levels')
        level_ids = set()
        for level in levels:
            if not isinstance(level, dict) or not isinstance(level.get('id'), str) or not level['id']:
                raise ValueError('sensitivity level requires id')
            if level['id'] in level_ids:
                raise ValueError('duplicate sensitivity level')
            level_ids.add(level['id'])
            if 'accepted_inputs' not in level:
                raise ValueError('accepted inputs must be explicit, numeric or unknown')
            accepted = level['accepted_inputs']
            if accepted is None:
                reason = level.get('accepted_inputs_unknown_reason')
                if not isinstance(reason, str) or not reason.strip():
                    raise ValueError('unknown accepted inputs require an explicit reason')
            numeric_fields = ('encounters', 'attention_minutes')
            if accepted is not None:
                numeric_fields += ('accepted_inputs',)
            for field in numeric_fields:
                value = level.get(field)
                if (not isinstance(value, Real) or isinstance(value, bool) or
                        not math.isfinite(value) or value < 0):
                    raise ValueError(f'supplemental {field} must be finite nonnegative numeric')
            if accepted is not None and accepted > level['encounters'] + 1e-9:
                raise ValueError('accepted inputs cannot exceed encounters')
            if level['encounters'] == 0 and level['attention_minutes'] != 0:
                raise ValueError('zero encounters cannot consume field attention')
            cells += 1
        attached = copy.deepcopy(case)
        attached['complete_screen_score'] = None
        attached['aggregation'] = 'Separate conditional scenario; never fill canonical scope gaps or sum sensitivity/profile alternatives.'
        records[key].setdefault('supplemental_partial_demand', []).append(attached)
        identities.add(key)
    result['supplemental_summary'] = {
        'identities': len(identities), 'profile_phase_cases': len(seen),
        'sensitivity_cells': cells, 'canonical_score_rows_changed': 0,
        'complete_scores_inferred': 0,
    }
    return result


def verify_partial_sources(partial, read_source):
    """Reject stale projections and restrict fingerprint names to sibling inputs."""
    if partial.get('schema') != 'supplemental-partial-demand.v1':
        raise ValueError('unsupported supplemental demand schema')
    fingerprints = partial.get('input_sha256')
    if not isinstance(fingerprints, dict) or not fingerprints:
        raise ValueError('supplemental demand requires source fingerprints')
    for name, expected in fingerprints.items():
        if (not isinstance(name, str) or Path(name).name != name or name in ('.', '..') or
                not isinstance(expected, str) or len(expected) != 64):
            raise ValueError('invalid supplemental source fingerprint')
        if hashlib.sha256(read_source(name)).hexdigest() != expected:
            raise ValueError(f'stale supplemental source: {name}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--input', type=Path, default=Path(__file__).resolve().with_name('hypothetical-results.json'))
    parser.add_argument('--output', type=Path, default=Path(__file__).resolve().with_name('all-screen-score-coverage.json'))
    parser.add_argument('--partial-demand', type=Path,
                        help='Optional separately scoped conditional demand; does not fill score gaps')
    args = parser.parse_args()
    source_bytes = args.input.read_bytes()
    result = generate(json.loads(source_bytes))
    if args.partial_demand:
        partial_bytes = args.partial_demand.read_bytes()
        partial = json.loads(partial_bytes)
        def read_sibling(name):
            source = args.partial_demand.parent / name
            if source.is_symlink():
                raise ValueError(f'supplemental source must not be a symlink: {name}')
            return source.read_bytes()
        verify_partial_sources(partial, read_sibling)
        result = attach_partial_demand(result, partial['cases'])
        result['supplemental_input_sha256'] = hashlib.sha256(partial_bytes).hexdigest()
    result['input_sha256'] = hashlib.sha256(source_bytes).hexdigest()
    args.output.write_text(json.dumps(result, indent=2, ensure_ascii=False) + '\n')
    print(json.dumps({'type': 'result', 'status': 'pass', **result['summary']}))


if __name__ == '__main__':
    main()
