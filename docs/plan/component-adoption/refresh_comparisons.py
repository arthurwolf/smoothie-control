"""Refresh explicitly reviewed captures, retaining every earlier comparison and anchor."""
import argparse
import json
import re
from pathlib import Path
from audit import GALLERY, LEDGER, ROOT, digest, image_pair, revision_links


def prepare(row, spec, baseline, directory):
    """Validate a staged comparison without publishing either image."""
    name = row['id']
    if not re.fullmatch('[a-z0-9_-]+', name):
        raise ValueError(name)
    if baseline[row['route']] != spec['before_source'] or row['before_source'] != spec['before_source']:
        raise ValueError(f'{name}: baseline mismatch')
    if digest(ROOT / row['route']) != spec['after_source']:
        raise ValueError(f'{name}: current screen changed')
    if not spec['check'].strip() or not spec['benefit'].strip():
        raise ValueError(f'{name}: missing review')
    revision = dict(row, supersedes=name, id=name+'-'+spec['after_source'][:10],
                    after_source=spec['after_source'], check=spec['check'], benefit=spec['benefit'])
    for side in ('before','after'):
        source = directory / f'{name}-{side}.png'
        sha = digest(source)
        if not sha or sha != spec[side+'_image']:
            raise ValueError(f'{source}: missing or changed since inspection')
        revision[side] = source.name
        revision[side+'_image'] = sha
    return revision


def validate_revisions(current, previous, staged=None):
    """Keep earlier anchors reachable and reject repeated visual changes."""
    revision_links(current, previous)
    changes = {}
    images = {}
    for row in current:
        pair, delta = image_pair(row, staged[row['id']]) if staged and row['id'] in staged else image_pair(row)
        for index, key in ((images, pair[1]), (changes, delta)):
            if key in index:
                raise ValueError(f"Repeated image or change: {index[key]} and {row['id']}")
            index[key] = row['id']


def refresh(directory, manifest):
    changes, history = [GALLERY / key for key in ('changes.jsonl','history.jsonl')]
    existing = {p:p.read_bytes() for p in (changes, history)}
    current, previous = [list(map(json.loads, data.splitlines())) for data in existing.values()]
    baseline = json.loads((LEDGER/'scope.json').read_text())['destinations']
    requested = json.loads(manifest.read_text())
    if not requested or set(requested) - {r['id'] for r in current}:
        raise ValueError('Expected current comparison IDs')
    revised = [prepare(r,requested[r['id']],baseline,directory) if r['id'] in requested else r
               for r in current]
    previous.extend(r for r in current if r['id'] in requested)
    staged_images = {r['id']:directory for r in revised if r.get('supersedes') in requested}
    validate_revisions(revised, previous, staged_images)
    for p,data in existing.items():
        if p.read_bytes()!=data:
            raise ValueError(f'{p} changed during review')
    for row in revised:
        if row['id'] not in staged_images:
            continue
        for side in ('before','after'):
            sha = row[side+'_image']
            source = directory / row[side]
            target = GALLERY / f'{row["id"]}-{side}-{sha[:12]}.png'
            if not target.exists():
                with target.open('xb') as out:
                    out.write(source.read_bytes())
            if digest(target) != sha:
                raise ValueError(f'{target}: image changed during publication')
            row[side] = target.name
    pending = {}
    for p,records in ((history,previous),(changes,revised)):
        staged = p.with_suffix('.jsonl.pending')
        with staged.open('x') as out:
            for record in records:
                print(json.dumps(record,ensure_ascii=False),file=out)
        pending[p] = staged
    for p, staged in pending.items():
        if p.read_bytes() != existing[p]:
            raise ValueError(f'{p} changed while staging revisions')
        staged.replace(p)
    print(json.dumps(dict(type='summary',updated=len(requested),current=len(revised),history=len(previous))))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--images',type=Path,required=True)
    parser.add_argument('--review',type=Path,required=True)
    args = parser.parse_args()
    refresh(args.images,args.review)
