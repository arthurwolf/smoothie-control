#!/usr/bin/env python3
"""Reconcile retained semantic review decisions with every catalogue state."""
import argparse
import hashlib
import json
from collections import defaultdict
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews


def generate(folder):
    catalog_path = folder / 'catalog.json'
    catalog = json.loads(catalog_path.read_text())
    reviews = json.loads((folder / 'taxonomy-review.json').read_text())
    mapping = json.loads((folder / 'mapping.json').read_text())
    source_catalog = json.loads((folder / 'source-catalog.json').read_text())
    effective = evaluate_purpose_reviews(folder, catalog, source_catalog, reviews)
    key = lambda row: (row['interface_id'], row['screen_id'])
    decisions = defaultdict(list)
    for group in reviews:
        for row in group['reviewed']:
            decisions[key(row)].append({
                'group': group['group'], 'verdict': row['verdict'],
                'reason': row['reason'], 'type_at_review': row['current_type_id'],
            })
    corrections = {key(row): row for row in mapping['corrections']}
    records = []
    identities = {key(row) for row in catalog['screens']}
    assert len(identities) == len(catalog['screens'])
    assert set(decisions) <= identities and set(corrections) <= identities
    for screen in catalog['screens']:
        identity = key(screen)
        records.append({
            'interface_id': identity[0], 'screen_id': identity[1],
            'current_type_id': screen['type_id'],
            'functional_classification_applicability': 'not applicable: physical reference; historical decision retained' if screen.get('entity_kind') == 'physical-reference' else 'operational candidate; entity verification remains separate',
            'entity_kind': screen.get('entity_kind', 'screen-state'),
            'entity_review_status': screen.get('entity_kind_review_status', 'legacy-unverified'),
            'individual_review_records': decisions.get(identity, []),
            'effective_purpose_review': effective['screens'][identity],
            'semantic_correction': corrections.get(identity),
            'review_trace': 'individual decision retained' if identity in decisions else 'batch-only trace',
            'visual_acceptance': 'unverified',
        })
    count = sum(bool(row['individual_review_records']) for row in records)
    return {
        'scope': 'Every current catalogue state; review trace is not image or runtime acceptance. Repeated group membership is deduplicated by interface and screen identity.',
        'catalog_sha256': hashlib.sha256(catalog_path.read_bytes()).hexdigest(),
        'total_states': len(records),
        'states_with_retained_individual_decisions': count,
        'states_with_batch_only_trace': len(records) - count,
        'purpose_resolution_errors': effective['errors'],
        'screens': records,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    result = generate(folder)
    path = folder / 'classification-review-coverage.json'
    if args.verify_only:
        assert json.loads(path.read_text()) == result, 'Classification review coverage is stale'
    else:
        path.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n')
    print(json.dumps({'type': 'result', **{name: result[name] for name in (
        'total_states', 'states_with_retained_individual_decisions', 'states_with_batch_only_trace')}}))


if __name__ == '__main__':
    main()
