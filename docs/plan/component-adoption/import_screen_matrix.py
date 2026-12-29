"""Import current all-screen pair dispositions without closing uncertain evidence."""
import argparse
import csv
import json
from collections import Counter
from itertools import product
from pathlib import Path

DISPOSITION_STATUS = {
    'not_fit': 'unsuitable',
    'retain': 'adequate',
    'improve': 'pending_improvement',
    'uncertain': 'unreviewed',
}
DECISION_REFERENCE = 'decisions.md#baseline-and-audit'


def parse_pair_decisions(values, expected_kinds):
    decisions = {}
    for value in values:
        parts = value.split('|', 4)
        if len(parts) != 5:
            raise ValueError(f'Pair decision must have five fields: {value!r}')
        kind, disposition, requirement, observed, reason = map(str.strip, parts)
        if kind not in expected_kinds or disposition not in DISPOSITION_STATUS:
            raise ValueError(f'Unexpected pair decision: {value!r}')
        if kind in decisions:
            raise ValueError(f'Duplicate pair decision for {kind}')
        if not requirement or not observed or not reason:
            raise ValueError(f'Incomplete pair evidence for {kind}')
        decisions[kind] = dict(disposition=disposition, requirement=requirement,
                               observed=observed, reason=reason)
    return decisions


def import_reviews(scope, old_rows, review_rows, evidence_name='screen-matrix-evidence-2026-12-28.jsonl'):
    destinations = scope['destinations']
    kinds = set(scope['components'])
    pair_by_key = {(r['destination'], r['kind']): dict(r) for r in old_rows}
    expected = set(product(destinations, kinds))
    if len(pair_by_key) != len(old_rows) or pair_by_key.keys() != expected:
        raise ValueError('Pair ledger does not match the current destination and component set')

    history = []
    evidence = []
    seen = set()
    disposition_counts = Counter()
    exact_screens = 0
    stale_screens = 0
    invalid_screens = 0

    # This is a fresh all-pairs review. Preserve old decisions in history, then
    # reopen the current ledger so a missing response cannot inherit a prior
    # decision and masquerade as covered by this pass.
    for (path, kind), row in pair_by_key.items():
        prior_status = row['status']
        prior_reference = row.get('decision_reference', '')
        if prior_status != 'unreviewed' or prior_reference:
            history.append(dict(destination=path, kind=kind,
                                prior_status=prior_status, prior_reference=prior_reference,
                                status='unreviewed', decision_reference='',
                                source_sha256=destinations[path],
                                disposition='reopened_for_current_review'))
        row['status'] = 'unreviewed'
        row['decision_reference'] = ''

    for review in review_rows:
        path = review.get('destination')
        if path not in destinations:
            raise ValueError(f'Unexpected reviewed destination: {path}')
        if path in seen:
            raise ValueError(f'Duplicate reviewed destination: {path}')
        seen.add(path)
        current_hash = destinations[path]
        reviewed_hash = review.get('current_source_sha256')
        source_current = review.get('source_current_at_review') in (True, 'True')
        if (not source_current or reviewed_hash != current_hash or
                review.get('prompt_source_sha256', reviewed_hash) != current_hash):
            stale_screens += 1
            continue
        try:
            decisions = parse_pair_decisions(review.get('pair_decisions', []), kinds)
        except ValueError:
            invalid_screens += 1
            continue
        exact_screens += 1
        evidence.append({
            'destination': path,
            'sha256': current_hash,
            'scope': review.get('scope'),
            'request_id': review.get('request_id'),
            'assessment': review.get('assessment'),
            'proposal_reviews': review.get('proposal_reviews', []),
            'pair_decisions': review.get('pair_decisions', []),
            'evidence_groups': review.get('evidence_groups', []),
            'improvements': review.get('improvements', []),
            'unresolved': review.get('unresolved', []),
        })
        for kind, decision in decisions.items():
            key = (path, kind)
            row = pair_by_key[key]
            status = DISPOSITION_STATUS[decision['disposition']]
            reference = f'{DECISION_REFERENCE} | {evidence_name}'
            if status != 'unreviewed' or reference:
                history.append(dict(destination=path, kind=kind,
                                    prior_status=row['status'], prior_reference=row['decision_reference'],
                                    status=status, decision_reference=reference,
                                    source_sha256=current_hash, disposition=decision['disposition']))
            row['status'] = status
            row['decision_reference'] = reference
            disposition_counts[decision['disposition']] += 1

    unreviewed = sum(row['status'] == 'unreviewed' for row in pair_by_key.values())
    ordered = [pair_by_key[key] for key in sorted(expected)]
    return ordered, evidence, history, dict(
        destinations=len(destinations), kinds=len(kinds), total_pairs=len(expected),
        exact_screens=exact_screens, stale_screens=stale_screens,
        invalid_screens=invalid_screens, missing_screens=len(destinations)-len(seen),
        dispositions=dict(disposition_counts), pending_improvements=sum(
            r['status'] == 'pending_improvement' for r in ordered),
        reviewed_pairs=len(expected)-unreviewed, unreviewed_pairs=unreviewed,
        miss_allowance_pairs=int(len(expected)*0.05),
        within_miss_allowance=unreviewed <= len(expected)*0.05)


def followup_rows(manifest, responses):
    """Bind each response to the requested file revision, even if it is now stale."""
    requests = {r['custom_id']: r['targets'] for r in manifest['requests']}
    if len(requests) != len(manifest['requests']):
        raise ValueError('Repeated request identifier')
    seen = set()
    for response in responses:
        key = response['custom_id']
        if key not in requests:
            raise ValueError(f'Unexpected or repeated response {key}')
        expected = requests.pop(key)
        targets = {t['destination']: t for t in expected}
        if len(targets) != len(expected):
            raise ValueError(f'Repeated target in {key}')
        body = response['response']['body']
        if response.get('error') or response['response']['status_code'] != 200 or body['status'] != 'completed':
            raise ValueError(f'Incomplete response {key}')
        texts = [part['text'] for item in body['output'] if item['type'] == 'message'
                 for part in item['content'] if part['type'] == 'output_text']
        if len(texts) != 1:
            raise ValueError(f'Expected one report in {key}')
        for result in json.loads(texts[0])['targets']:
            path = result['target_id']
            target = targets.pop(path, None)
            if not target or path in seen or target['source_sha256'] != result['source_sha256']:
                raise ValueError(f'Unmatched review {key} {path}')
            seen.add(path)
            yield dict(result, destination=path, request_id=key, scope=target['scope'],
                       prompt_source_sha256=target['source_sha256'],
                       current_source_sha256=result['source_sha256'], source_current_at_review=True)
        if targets:
            raise ValueError(f'Missing targets in {key}: {sorted(targets)}')
    if requests or len(seen) != manifest['screen_count']:
        raise ValueError('Follow-up response set differs from manifest')


def merge_reviews(scope, previous, followup):
    """Prefer a matching revision, then the latest review. Preserve displaced reports."""
    selected, displaced = {}, []
    for batch in (previous, followup):
        seen = set()
        for row in batch:
            path = row['destination']
            if path in seen or path not in scope['destinations']:
                raise ValueError(f'Duplicate or unknown target {path}')
            seen.add(path)
            current = scope['destinations'][path]
            old = selected.get(path)
            if old:
                if (old.get('prompt_source_sha256') == current and
                        row.get('prompt_source_sha256') != current):
                    displaced.append(row)
                    continue
                displaced.append(old)
            selected[path] = row
    return list(selected.values()), displaced


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--scope', type=Path, required=True)
    parser.add_argument('--pairs', type=Path, required=True)
    parser.add_argument('--reviews', type=Path, required=True)
    parser.add_argument('--followup-manifest', type=Path)
    parser.add_argument('--followup-output', type=Path)
    parser.add_argument('--output-dir', type=Path, required=True)
    args = parser.parse_args()
    scope = json.loads(args.scope.read_text())
    with args.pairs.open(newline='') as stream:
        old_rows = list(csv.DictReader(stream))
    review_rows = [json.loads(line) for line in args.reviews.read_text().splitlines() if line.strip()]
    if bool(args.followup_manifest) != bool(args.followup_output):
        parser.error('Supply both follow-up files together')
    displaced = []
    if args.followup_manifest:
        manifest = json.loads(args.followup_manifest.read_text())
        if set(manifest['active_component_kinds']) != set(scope['components']):
            raise ValueError('Follow-up component set differs from scope')
        with args.followup_output.open() as stream:
            review_rows, displaced = merge_reviews(scope, review_rows, followup_rows(manifest, map(json.loads, stream)))
    name = 'screen-matrix-evidence-2026-12-28.jsonl'
    if args.followup_manifest:
        name = 'screen-matrix-evidence-followup-r2-2026-12-28.jsonl'
    pairs, evidence, history, summary = import_reviews(scope, old_rows, review_rows, name)
    args.output_dir.mkdir(parents=True, exist_ok=False)
    with (args.output_dir/'pairs.csv').open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=['destination','kind','status','decision_reference'])
        writer.writeheader(); writer.writerows(pairs)
    for name, rows in [(name, evidence), ('history.jsonl', history), ('superseded.jsonl', displaced)]:
        with (args.output_dir/name).open('x') as stream:
            for row in rows: print(json.dumps(row, ensure_ascii=False), file=stream)
    (args.output_dir/'summary.json').write_text(json.dumps(summary, indent=2)+'\n')
    print(json.dumps({'type':'summary','output':str(args.output_dir),**summary},separators=(',',':')))


if __name__ == '__main__':
    main()
