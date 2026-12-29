"""Follow authored links from every package-local file, retaining the package across shared routes."""
from collections import Counter, deque
import csv
import json
from pathlib import Path
import sys


def trace(folder):
    with (folder/'screens.jsonl').open() as stream:
        rows = {r['source']:r for r in map(json.loads,stream)
                if r['scope'] in {'operator','demo','example'}}
    shared = 'examples/shared-screens/'
    queue = deque((str(Path(path).parent),path) for path in rows if not path.startswith(shared))
    seen = set()
    counts = Counter()
    with (folder/'contexts.csv').open('x') as out:
        writer = csv.writer(out)
        writer.writerow(['package','caller','edge_index','target','resolved','arguments'])
        while queue:
            package, source = queue.popleft()
            if (package,source) in seen:
                continue
            seen.add((package,source))
            row = rows[source]
            edges = [row['alias']] if row['alias'] else row['links']
            for index, edge in enumerate(edges):
                target = edge.get('target','')
                path = shared + target[7:] if target.startswith('shared/') else package+'/'+target
                if path in rows:
                    queue.append((package,path))
                    counts['resolved'] += 1
                else:
                    counts['unresolved'] += 1
                writer.writerow([package,source,'alias' if row['alias'] else index,target,
                                 path if path in rows else '',json.dumps(edge.get('arguments',{}))])
    with (folder/'interfaces.csv').open('x') as out:
        writer = csv.writer(out)
        writer.writerow(['package','scope','kind','direct','nested','files'])
        with (folder/'components.csv').open() as stream:
            kinds = [r['kind'] for r in csv.DictReader(stream)]
        for package in sorted({p for p,_ in seen}):
            screens = [rows[path] for p,path in seen if p==package and not rows[path]['alias']]
            scope = next(r['scope'] for path,r in rows.items() if str(Path(path).parent)==package)
            for k in kinds:
                writer.writerow([package,scope,k,*[sum(r[m].get(k,0) for r in screens) for m in ('direct','nested')],
                                 sum(k in r['direct'] or k in r['nested'] for r in screens)])
    print(json.dumps(dict(type='summary',output=str(folder),contexts=len(seen),links=counts,
                          without_static_package=sorted(rows.keys()-{s for _,s in seen}))))


if __name__ == '__main__':
    trace(Path(sys.argv[1]))
