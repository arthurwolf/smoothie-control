"""Strict recount (read-only): only the screen id and generated node ids (n12) are ignored."""
import yaml, json, glob, os, re, collections

Loader = getattr(yaml, 'CSafeLoader', yaml.SafeLoader)
ROOT = 'examples/interface-sets/'


def strip(value, top=False):
    if isinstance(value, dict):
        return {k: strip(v) for k, v in value.items()
                if not (k == 'id' and (top or re.fullmatch(r'n\d+', str(v))))}
    if isinstance(value, list):
        return [strip(v) for v in value]
    return value


groups = collections.defaultdict(list)
total = total_bytes = 0
for path in glob.glob(ROOT + '*/*.yaml'):
    total += 1
    total_bytes += os.path.getsize(path)
    doc = yaml.load(open(path), Loader=Loader)
    if 'root' not in doc or 'smoothie-control:route-alias' in (doc.get('extensions') or {}):
        continue
    groups[os.path.basename(path), json.dumps(strip(doc, True), sort_keys=True)].append(path)

files = size = parameterized = 0
for (name, body), paths in sorted(groups.items()):
    if len(paths) < 2:
        continue
    files += len(paths) - 1
    sizes = [os.path.getsize(p) for p in paths]
    size += sum(sizes) - max(sizes)
    if 'parameters' in json.loads(body):
        parameterized += len(paths) - 1
print(json.dumps(dict(redundant_files=files, parameterized=parameterized, redundant_bytes=size,
                      family_files=total, family_bytes=total_bytes)))

shared = {}
for path in glob.glob('examples/shared-screens/machine-v1/**/*.yaml', recursive=True):
    shared[os.path.basename(path)] = path
for family in ('universal-small', 'universal-large'):
    local = []
    for path in glob.glob(ROOT + family + '/*.yaml'):
        doc = yaml.load(open(path), Loader=Loader)
        names = {'jobs.yaml': 'file-browser.yaml', 'diagnostics.yaml': 'overview.yaml', 'health-center.yaml': 'health.yaml',
                 'job-center.yaml': 'workflow.yaml', 'job-recovery.yaml': 'recovery.yaml', 'run-printer.yaml': 'playback.yaml',
                 'connection-review.yaml': 'review.yaml', 'observation-center.yaml': 'overview.yaml'}
        name = os.path.basename(path)
        if 'root' in doc and 'smoothie-control:route-alias' not in (doc.get('extensions') or {}) and names.get(name, name) in shared:
            local.append(name[:-5])
    print(family, 'local screens that have a shared counterpart:', len(local), sorted(local))
