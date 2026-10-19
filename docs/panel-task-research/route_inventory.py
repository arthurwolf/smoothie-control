#!/usr/bin/env python3
"""Index documented graph routes without inferring observed screen use."""
import argparse
import hashlib
import json
from collections import defaultdict, deque
from pathlib import Path


def build_inventory(project_root):
    folder = project_root / 'docs/panel-task-research'
    catalog_path = folder / 'catalog.json'
    catalog = json.loads(catalog_path.read_text())
    members = defaultdict(list)
    for screen in catalog['screens']:
        members[screen['source_file']].append(screen)
    graphs = []
    states = []
    for source_file, screens in sorted(members.items()):
        graph_path = project_root / source_file
        graph = json.loads(graph_path.read_text())
        node_ids = {screen['id'] for screen in graph['screens']}
        assert len(node_ids) == len(graph['screens']), source_file
        assert {screen['screen_id'] for screen in screens} == node_ids, source_file
        entity_by_id = {screen['screen_id']: screen.get('entity_kind', 'screen-state') for screen in screens}
        adjacency = defaultdict(list)
        edges = []
        invalid = []
        for index, edge in enumerate(graph['transitions']):
            record = {
                'source_index': index,
                'source_id': edge.get('id'),
                'from': edge['from'], 'to': edge['to'],
                'action': edge.get('action', ''),
                'entity_link_kind': 'physical-reference evidence link' if any(entity_by_id.get(edge[key]) == 'physical-reference' for key in ('from', 'to')) else 'recorded operational-candidate link',
                'conditions': edge.get('conditions', ''),
                'evidence': [
                    {'source_id': item.get('source'), 'locator': item.get('locator')}
                    for item in edge.get('evidence', [])
                ],
            }
            edges.append(record)
            if edge['from'] not in node_ids or edge['to'] not in node_ids:
                invalid.append(index)
                continue
            adjacency[edge['from']].append((edge['to'], index))
        initial = graph['initial_screen']
        paths = {initial: []} if initial in node_ids else {}
        queue = deque(paths)
        while queue:
            current = queue.popleft()
            for target, edge_index in adjacency[current]:
                if target not in paths:
                    paths[target] = paths[current] + [edge_index]
                    queue.append(target)
        sources = {source['id']: source for source in graph.get('sources', [])}
        graphs.append({
            'interface_id': graph['id'], 'source_file': source_file,
            'source_sha256': hashlib.sha256(graph_path.read_bytes()).hexdigest(),
            'initial_screen': initial, 'states': len(node_ids),
            'reachable_states': len(paths), 'unreachable_states': len(node_ids - paths.keys()),
            'invalid_edge_indices': invalid, 'edges': edges,
            'source_documents': [
                {key: source[key] for key in ['id', 'title', 'url', 'local', 'version'] if key in source}
                for source in sources.values()
            ],
            'recorded_unknowns': graph.get('unknowns', []),
        })
        for screen in screens:
            node_id = screen['screen_id']
            path = paths.get(node_id)
            states.append({
                'interface_id': graph['id'], 'screen_id': node_id,
                'canonical_state_status': 'recorded node identity; alias equivalence not established',
                'entity_kind': entity_by_id[node_id],
                'screen_route_validity': 'not applicable: physical reference' if entity_by_id[node_id] == 'physical-reference' else 'unverified: raw reachability does not establish an operational screen route',
                'initial_screen': initial,
                'route_status': 'documented graph path exists' if path is not None else 'no recorded path from initial state',
                'example_path_edge_indices': path,
                'path_has_conditions': any(edges[index]['conditions'] for index in path) if path is not None else None,
                'path_has_missing_citations': any(not edges[index]['evidence'] for index in path) if path is not None else None,
                'node_conditions': screen.get('conditions', ''),
                'applicability': 'exact installed module, options and version still require review',
                'encounters_per_task': None,
                'attention_share_per_task': None,
                'screen_score': None,
            })
    assert len(states) == len(catalog['screens'])
    return {
        'method': 'Breadth-first example path through recorded directed edges, in source order. All counts and example paths retain raw source nodes, including hardware references. This is a reachability index, not a preferred route, task route, measured visit count or assertion that conditional transitions apply together.',
        'alias_policy': 'No nodes are merged based on matching titles or image hashes. Alternate layouts and shared captures need explicit canonical-state review.',
        'acceptance': 'Routes are recorded source-graph claims; their citations are indexed, not freshly reverified. Unreachable states remain catalogued. Screen encounters, time allocation and importance remain unresolved.',
        'catalog_sha256': hashlib.sha256(catalog_path.read_bytes()).hexdigest(),
        'summary': {
            'interfaces': len(graphs), 'states': len(states),
            'physical_reference_records': sum(row['entity_kind'] == 'physical-reference' for row in states),
            'operational_candidate_records': sum(row['entity_kind'] != 'physical-reference' for row in states),
            'reachable_states': sum(graph['reachable_states'] for graph in graphs),
            'unreachable_states': sum(graph['unreachable_states'] for graph in graphs),
            'invalid_edges': sum(len(graph['invalid_edge_indices']) for graph in graphs),
        },
        'graphs': graphs, 'states': states,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true', help='Check that the published route inventory matches current inputs.')
    arguments = parser.parse_args()
    project_root = Path(__file__).resolve().parents[2]
    destination = Path(__file__).with_name('route-inventory.json')
    inventory = build_inventory(project_root)
    if arguments.verify_only:
        assert json.loads(destination.read_text()) == inventory, 'Route inventory is stale'
    else:
        destination.write_text(json.dumps(inventory, indent=2, ensure_ascii=False) + '\n')
    print(json.dumps({'type': 'result', 'status': 'pass', **inventory['summary']}))


if __name__ == '__main__':
    main()
