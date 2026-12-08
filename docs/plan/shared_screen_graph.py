"""Resolve authored baseline references in each active interface's namespace."""
import argparse
from collections import defaultdict, deque
import json
from pathlib import Path
import re


DIRECT_PARAMETER = re.compile(r'^parameters\.([\w-]+)$')
MACHINE_LIBRARY = 'shared/machine-v1/'


def argument_domains(destination, arguments, source_parameters):
    domains = {}
    for name, spec in destination.get('parameters', {}).items():
        value = arguments.get(name, spec.get('default'))
        if isinstance(value, dict):
            expr = value.get('expr')
            match = DIRECT_PARAMETER.fullmatch(expr) if isinstance(expr, str) else None
            parameter = source_parameters.get(match[1]) if match else None
            domains[name] = {'expression': expr, 'values': parameter.get('values', ()) if parameter else None}
        else:
            domains[name] = {'values': [value]}
    return domains


def target_status(destination, arguments, domains):
    if destination is None:
        return 'missing destination'
    if destination['kind'] not in {'screen', 'alias'}:
        return 'destination is not a screen'
    if destination['kind'] == 'alias':
        return 'alias rejects incoming arguments' if arguments else 'resolved'
    parameters = destination.get('parameters', {})
    for name in arguments:
        spec = parameters.get(name)
        if not spec:
            return f'unknown argument {name}'
        values = domains[name]['values']
        if values is not None and any(argument not in spec.get('values', ()) for argument in values):
            return f'argument {name} is outside the declared values'
    if any(domain['values'] is None for domain in domains.values()):
        return 'runtime argument values'
    return 'resolved'


def consumer_graph(consumer, local, shared):
    members = local | shared
    # Local screens include direct paths and saved destinations even when no menu links to them.
    queue = deque(local)
    visited = set()
    while queue:
        origin = queue.popleft()
        if origin in visited:
            continue
        visited.add(origin)
        row = members[origin]
        for edge in row.get('references', ()):
            reference = edge['reference']
            kind = reference.get('kind')
            fields = ('target',) if kind == 'navigate' else (
                'asset', 'theme', 'frame', 'entry_screen', 'extends', 'wasm_path')
            for name in fields:
                if name not in reference:
                    continue
                route = reference[name]
                if name == 'frame' and row['kind'] == 'screen' and route == 'none':
                    continue
                target = members.get(route) if isinstance(route, str) else None
                domains = {}
                if not isinstance(route, str):
                    status = 'dynamic'
                elif kind == 'navigate':
                    arguments = reference.get('arguments', {})
                    if target:
                        domains = argument_domains(target, arguments, row.get('parameters', {}))
                    status = target_status(target, arguments, domains)
                    if row['kind'] == 'alias' and target and target['kind'] == 'alias':
                        status = 'chained alias'
                    elif row['kind'] == 'alias' and target and not arguments and target.get('parameters'):
                        status = 'empty relocation targets a parameterized screen'
                else:
                    status = 'resolved' if target else 'missing dependency'
                if target and status in {'resolved', 'runtime argument values'}:
                    queue.append(route)
                yield dict(consumer=consumer, origin=origin, target=route, field=name,
                           status=status, shared_to_local=origin in shared and route in local
                           if isinstance(route, str) else False,
                           target_sha256=target and target['sha256'], argument_domains=domains, **edge)
            if kind in {'run_plugin', 'back'}:
                yield dict(consumer=consumer, origin=origin, status='host or history dependent', **edge)


def build_graph(baseline, output):
    packages = defaultdict(dict)
    with baseline.open() as stream:
        for line in stream:
            row = json.loads(line)
            if row['kind'] != 'retired':
                packages[row['consumer']][row['route']] = row
    shared = {f'shared/{path}': row for path, row in packages.pop('shared').items()}
    pending = output.with_suffix('.tmp')
    with pending.open('w') as stream:
        for consumer, local in sorted(packages.items()):
            manifest = local.get('package.yaml')
            required = set(manifest.get('required_content', [])) if manifest else set()
            library = {
                path: row for path, row in shared.items()
                if not path.startswith(MACHINE_LIBRARY) or path in required
            } if manifest and consumer != 'demo/c6-compact' else {}
            for edge in consumer_graph(consumer, local, library):
                stream.write(json.dumps(edge, ensure_ascii=False, sort_keys=True) + '\n')
    pending.replace(output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    build_graph(args.baseline, args.output)
