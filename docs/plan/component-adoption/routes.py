"""Resolve static destinations, recording source callers and parameter cases."""
from collections import defaultdict
from itertools import product
import json
from pathlib import Path
import sys

base = Path(sys.argv[1])
rows = {r['source']:r for r in map(json.loads,(base/'screens.jsonl').open())
        if r['scope'] in {'operator','demo','example'}}
shared = 'examples/shared-screens/'
families = 'examples/interface-sets/'


def locate(path, target):
    if target.startswith('shared/'):
        return shared + target[7:]
    if path.startswith(shared):
        return None
    return str(Path(path).parent / target)


def resolve(path):
    chain = []
    arguments = {}
    while rows[path]['alias']:
        if path in chain:
            raise ValueError(chain)
        chain.append(path)
        alias = rows[path]['alias']
        arguments.update(alias.get('arguments',{}))
        path = locate(path, alias['target'])
    return path, arguments


callers = defaultdict(list)
for path,row in rows.items():
    for edge in row['links']:
        target = edge.get('target')
        if isinstance(target,str):
            dest = locate(path,target)
            if dest in rows:
                callers[resolve(dest)[0]].append([path,target,edge.get('arguments',{})])

cases = []
for path,row in rows.items():
    dest, fixed = resolve(path)
    params = rows[dest]['parameters']
    directory = str(Path(path).parent)
    for combination in product(*(v['values'] for v in params.values())):
        values = dict(zip(params, combination))
        if any(values.get(k,v)!=v for k,v in fixed.items()):
            continue
        cases.append(dict(source=path,destination=dest,directory=directory,parameters=values|fixed))
with (base/'routes.jsonl').open('x') as out:
    for case in cases:
        print(json.dumps(case,ensure_ascii=False),file=out)
with (base/'callers.json').open('x') as out:
    json.dump(callers,out,ensure_ascii=False)
print(json.dumps(dict(type='summary',output=str(base),cases=len(cases),sources=len(set(c['source'] for c in cases)),
                      destinations=len(set(c['destination'] for c in cases)),callers=sum(map(len,callers.values())))))
