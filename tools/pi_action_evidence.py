"""Recount a saved Pi report. No screen evaluation or machine access."""
import argparse
from collections import Counter
import json
from pathlib import Path
import sys

from inventory_evidence import records
from pi_action_inventory import FAMILIES


def compare_counts(expected, observed, label):
    if not isinstance(expected, dict) or any(type(n) is not int or n < 0 for n in expected.values()):
        raise ValueError(f'{label}: expected nonnegative integer counts')
    if expected != dict(observed):
        keys = sorted(k for k in expected.keys() | observed.keys() if expected.get(k) != observed.get(k))
        raise ValueError(f'{label}: mismatched counts for {keys[:5]}')


class FamilyEvidence:
    def __init__(self):
        self.pages = {}
        self.denied = set()
        self.writes = Counter()
        self.references = {}
        self.counts = Counter(setup_denied=0)
        self.classifications = {'v1': Counter(), 'v2': Counter()}
        self.current = None
        self.actions = 0
        self.locations = set()

    def include(self, row):
        kind = row['type']
        if kind == 'setting_references':
            key = row['setting']
            if key in self.references:
                raise ValueError(f'Duplicate setting reference {key}')
            self.references[key] = row['occurrences']
            self.current = None
            return
        page = row['page']
        if kind == 'setup_denied':
            edge = page, row['target']
            if edge in self.denied:
                raise ValueError(f'Duplicate denied edge {edge}')
            self.denied.add(edge)
            self.counts['setup_denied'] += 1
            return
        group = row['group']
        if kind == 'screen':
            if page in self.pages:
                raise ValueError(f'Duplicate screen {page}')
            if group not in ('home', 'alias', 'recovery', 'utility', 'untraced'):
                raise ValueError(f'Unknown screen group {group}')
            if bool(row['alias']) != (group == 'alias'):
                raise ValueError(f'Inconsistent alias for {page}')
            self.current = page
            self.locations.clear()
            self.pages[page] = group
            self.counts[group + '.screens'] += 1
            return
        if kind not in ('action', 'guidance_layout'):
            raise ValueError(f'Unexpected record {kind}')
        if self.current != page or self.pages[page] != group or group == 'alias':
            raise ValueError(f'{page}: wrong screen for {kind}')
        category = row['category']
        guidance = category in ('static_reading', 'navigation_with_text')
        if guidance != (kind == 'guidance_layout'):
            raise ValueError(f'{page}: invalid category for {kind}')
        if guidance:
            if type(row['layout']) is not int or row['layout'] < 0:
                raise ValueError(f'{page}: invalid guidance layout')
            identity = ('guidance_layout', row['layout'])
        else:
            location = row['location']
            if not isinstance(location, list) or any(
                    not isinstance(key, str) and not (type(key) is int and key >= 0)
                    for key in location):
                raise ValueError(f'{page}: invalid action location')
            identity = (category, tuple(location))
        if identity in self.locations:
            raise ValueError(f'{page}: duplicate location {identity}')
        self.locations.add(identity)
        self.counts[group + '.' + category] += 1
        self.actions += int(kind == 'action')
        if category == 'set_setting':
            if row['setting'] != row['action']['key']:
                raise ValueError(f'{page}: setting key disagrees with action')
            self.writes[row['setting']] += 1
        elif category == 'machine_request':
            self.request(row, group)

    def request(self, row, group):
        if row['profiles'].keys() != self.classifications.keys():
            raise ValueError('Missing or unknown machine profile')
        for version, profile in row['profiles'].items():
            self.classifications[version][group + '.' + profile['classification']] += 1
        origin = row['request_origin']
        self.counts[group + '.origin.' + origin] += 1
        if any(row['feedback_bindings'].values()):
            self.counts[group + '.feedback_text_candidate'] += 1
            return
        self.counts[group + '.feedback_unmapped'] += 1
        self.counts[group + '.unmapped.' + origin] += 1
        suffix = 'related_text_only' if row['related_display_data'] else 'no_related_text'
        self.counts[group + '.' + suffix] += 1

    def finish(self, summary):
        if not self.pages:
            raise ValueError('No screens')
        for page, target in self.denied:
            if page not in self.pages or target not in self.pages:
                raise ValueError(f'Unknown denied edge {page} -> {target}')
        compare_counts(self.references, self.writes, 'Settings')
        compare_counts(summary['counts'], self.counts, 'Actions')
        if summary['classifications'].keys() != self.classifications.keys():
            raise ValueError('Incomplete profile summary')
        for version, counts in self.classifications.items():
            compare_counts(summary['classifications'][version], counts, version)
        return dict(screens=len(self.pages), actions=self.actions, writes=self.writes.total(),
                    denied=len(self.denied), requests=self.classifications['v1'].total())


def reconcile(rows):
    finished = {}
    active = None
    for index, row in enumerate(rows, 1):
        if row['type'] in ('host_operation', 'plugin_contract', 'plugin_fixture') and active is None and not finished:
            continue
        family = row.get('family')
        if family not in FAMILIES or family in finished or active not in (None, family):
            raise ValueError(f'Row {index}: unexpected family {family}')
        if active is None:
            active = family
            report = FamilyEvidence()
        try:
            if row['type'] == 'summary':
                finished[family] = report.finish(row)
                active = None
            else:
                report.include(row)
        except (KeyError, ValueError, TypeError, AttributeError) as exc:
            raise ValueError(f'{family}, row {index}: {exc}') from exc
    if set(finished) != set(FAMILIES):
        raise ValueError(f'Missing summaries: {sorted(set(FAMILIES) - finished.keys())}')
    return dict(type='summary', families=finished)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report', type=Path)
    try:
        print(json.dumps(reconcile(records(parser.parse_args().report))))
    except (OSError, ValueError) as exc:
        print(json.dumps(dict(type='error', error=str(exc))))
        sys.exit(1)
