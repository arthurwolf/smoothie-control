"""Reconcile the source snapshots and project the open component review without guessing decisions."""
import csv
from hashlib import sha256
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[3]
COMPONENTS = ROOT / 'contracts/components'
RECOVERY = 'native/core/src/connection_recovery.hpp'


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def scope(snapshot):
    registry = json.loads((COMPONENTS/'registry.json').read_text())['components']
    sources = {p.stem:p for p in COMPONENTS.glob('*/*.yaml') if p.parent.name != 'archive'}
    if sources.keys() != registry.keys():
        raise ValueError(sorted(sources.keys() ^ registry.keys()))
    screen_rows = {r['source']:r for r in map(json.loads,(snapshot/'screens.jsonl').open())}
    routes = list(map(json.loads,(snapshot/'routes.jsonl').open()))
    destinations = {c['destination']:screen_rows[c['destination']]['sha256'] for c in routes}
    recovery = (ROOT/RECOVERY).read_text()
    for entry in ['connection_recovery_screen','capability_placeholder_screen']:
        if entry+'(' not in recovery:
            raise ValueError(entry)
        destinations[RECOVERY+'#'+entry] = digest(ROOT/RECOVERY)
    gallery = json.JSONDecoder().raw_decode((ROOT/'docs/component-pairs/gallery.js').read_text().split('=',1)[1])[0]
    proposals = {row['k']:row['paths'] for row in gallery if row['k'] in registry}
    if any(len(paths)!=2 for paths in proposals.values()):
        raise ValueError('Reconcile gallery proposal count')
    platform = ROOT/'packages/browser-platform'
    export = json.loads((platform/'package.json').read_text())['exports']['./displays']
    display_source = (platform/export).read_text()
    presets = re.findall(r"\{id:'([^']+)',label:'[^']+',width:(\d+),height:(\d+),shape:'(\w+)'", display_source)
    if not presets or len(presets) != display_source.count("{id:") or len({p[0] for p in presets}) != len(presets):
        raise ValueError('Incomplete or duplicate display presets')
    controls = re.search(r'export type ControlScheme = ([^;]+)',(ROOT/'packages/contracts/src/core.ts').read_text())[1]
    return dict(destinations=destinations,components={k:digest(p) for k,p in sources.items()},
                registry=digest(COMPONENTS/'registry.json'),proposals=proposals,
                missing_proposals=sorted(registry.keys()-proposals.keys()),
                presets=presets,controls=re.findall('"([^"]+)"',controls),
                themes={p.name:digest(p) for p in (ROOT/'themes').glob('*.yaml')})


def export(snapshot):
    data = scope(snapshot)
    (snapshot/'scope.json').write_text(json.dumps(data,indent=2)+'\n')
    with (snapshot/'pairs.csv').open('x') as out:
        writer=csv.writer(out)
        writer.writerow(['destination','kind','status','decision_reference'])
        for dest in sorted(data['destinations']):
            for kind in sorted(data['components']):
                writer.writerow([dest,kind,'unreviewed',''])
    print(json.dumps(dict(type='summary',output=str(snapshot),counts={k:len(v) for k,v in data.items() if k!='registry'})))


if __name__ == '__main__':
    export(Path(sys.argv[1]))
