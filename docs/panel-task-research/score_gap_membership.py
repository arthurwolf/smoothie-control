"""Separate declared compatibility from task eligibility without assigning demand."""


def _index(rows, key, label):
    result = {}
    for row in rows:
        value = key(row)
        if not isinstance(value, str) or not value or value in result:
            raise ValueError('Missing or duplicate ' + label)
        result[value] = row
    return result


def _membership(value, label):
    if (not isinstance(value, list) or any(not isinstance(x, str) or not x for x in value)
            or len(value) != len(set(value))):
        raise ValueError('Malformed ' + label)
    return set(value)


def build_membership_audit(gap_audit, model):
    """Join unresolved results exactly; membership is never numerical participation."""
    records = _index(model['records'], lambda r: r['interface_id'] + '/' + r['screen_id'], 'record')
    configs = _index(model['configurations'], lambda r: r['configuration_id'], 'configuration')
    scopes = _index(model['scopes'], lambda r: r['scope']['scope_id'], 'scope')
    results = {key: _index(value['results'], lambda r: r['record_key'], 'scope result')
               for key, value in scopes.items()}
    rows, seen = [], set()
    for entry in gap_audit['unresolved_rows']:
        scope, result = entry['scope'], entry['result']
        scope_id, record_key = scope['scope_id'], result['record_key']
        identity = (scope_id, record_key)
        if identity in seen:
            raise ValueError('Duplicate gap row')
        seen.add(identity)
        if scope_id not in scopes or record_key not in records:
            raise ValueError('Missing scope or record')
        if scope != scopes[scope_id]['scope'] or result != results[scope_id].get(record_key):
            raise ValueError('Gap row differs from authoritative scope/result')
        if result.get('status') != 'unresolved' or 'score' not in result or result['score'] is not None:
            raise ValueError('Gap row must have unresolved status and null score')
        config_id = scope['configuration_id']
        if config_id not in configs:
            raise ValueError('Missing configuration')
        record, config = records[record_key], configs[config_id]
        if (result['state_id'] != record['state_id'] or
                scope['interface_id'] != record['interface_id'] or
                scope['interface_id'] != config['interface_id']):
            raise ValueError('Conflicting state or interface identity')
        compatible = config_id in _membership(record['compatible_configuration_ids'], 'compatibility')
        eligible = record['state_id'] in _membership(config['eligible_state_ids'], 'eligibility')
        if eligible and not compatible:
            raise ValueError('Eligible state is incompatible with configuration')
        rows.append(dict(scope_id=scope_id, configuration_id=config_id, record_key=record_key,
                         state_id=record['state_id'], compatible=compatible, eligible=eligible,
                         status='unresolved', score=None))
    rows.sort(key=lambda r: (r['scope_id'], r['record_key']))
    return dict(schema='score-gap-membership.v1', input_summary=dict(
        model_records=len(records), model_configurations=len(configs),
        model_scopes=len(scopes), gap_rows=len(rows)), counts=dict(
        unresolved_rows=len(rows), compatible_rows=sum(r['compatible'] for r in rows),
        eligible_rows=sum(r['eligible'] for r in rows),
        compatible_but_not_eligible_rows=sum(r['compatible'] and not r['eligible'] for r in rows),
        incompatible_rows=sum(not r['compatible'] for r in rows)), rows=rows,
        limits=['Compatibility and eligibility answer different questions.',
                'Eligibility does not establish task participation, frequency, allocation or importance.',
                'Excluded states are not assigned zero demand; original null scores remain null.'])


def main():
    import argparse
    import hashlib
    import json
    from pathlib import Path

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--gap', type=Path, required=True)
    parser.add_argument('--model', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    paths = (args.gap, args.model)
    inputs = [p.read_bytes() for p in paths]
    result = build_membership_audit(*(json.loads(value) for value in inputs))
    result['input_sha256'] = {p.name: hashlib.sha256(value).hexdigest()
                              for p, value in zip(paths, inputs)}
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(dict(type='result', output=str(args.output), counts=result['counts'])))


if __name__ == '__main__':
    main()
