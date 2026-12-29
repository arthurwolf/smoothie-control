"""List the settings, request contracts and edit limits per source layout."""
import json
from hashlib import sha256
from pathlib import Path
import sys
from inventory import ROOT, ScreenLoader, yaml, nodes


INPUTS = {'text_input', 'number_input'} | {
    path.stem for path in (ROOT / 'contracts/components/input').glob('*.yaml')
}


def controls(root):
    fields = []
    effects = set()
    for n in nodes(root):
        kind = n['kind']
        if kind in INPUTS:
            fields.append({k:n[k] for k in ('kind','id','charset','max_length','min','max','step') if k in n})
        if kind in ('set_setting','set_state'):
            effects.add(kind + ':' + n['key'])
        if kind == 'machine_request':
            effects.add(kind + ':' + n['intent']['kind'])
        if kind in ('invoke_entry','run_plugin','show_dialog','toggle','play_sound'):
            effects.add(kind)
    return dict(fields=fields, effects=sorted(effects))


def encode(path):
    raw=path.read_bytes()
    doc=yaml.load(raw, Loader=ScreenLoader)
    return from_document(doc, dict(destination=str(path),sha256=sha256(raw).hexdigest()))


def from_document(doc, record):
    return dict(**record,
                layouts=[controls(v['root']) for v in [doc,*doc.get('variants',[])]])


if __name__=='__main__':
    folder = Path(__file__).parent/'rollout'
    routes = sorted({r['destination'] for r in map(json.loads,(folder/'routes.jsonl').open())})
    for dest in routes:
        print(json.dumps(dict(type='result',**encode(Path(dest)))))
