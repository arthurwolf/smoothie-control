"""Score how similar the screen files of Smoothie Control are (read-only)."""
import yaml, json, glob, os, sys, re, collections, itertools, zlib

Loader = getattr(yaml, 'CSafeLoader', yaml.SafeLoader)
ROOT = 'examples/interface-sets/'
out_dir = sys.argv[1]
files = (glob.glob(ROOT + '*/*.yaml') + glob.glob('demos/*/**/*.yaml', recursive=True)
         + glob.glob('examples/shared-screens/**/*.yaml', recursive=True))


def strip(value, drop):
    if isinstance(value, dict):
        return {k: strip(v, drop) for k, v in value.items() if k not in drop}
    if isinstance(value, list):
        return [strip(v, drop) for v in value]
    if isinstance(value, str):  # shared/x/y/name.yaml and name.yaml are the same destination
        return re.sub(r'shared/[\w\-/]*/(?=[\w\-]+\.yaml)', '', value)
    return value


def content(value, found):
    """What the operator sees and does: labels, live values, icons, actions."""
    if isinstance(value, dict):
        for key in ('text', 'label', 'title', 'placeholder', 'asset'):
            if isinstance(value.get(key), str):
                found.add(f'{key}={value[key]}')
        for key, binding in (value.get('bindings') or {}).items():
            found.add(f'bind {key}={binding}')
        for actions in (value.get('events') or {}).values():
            for action in actions:
                found.add('act ' + json.dumps(action, sort_keys=True))
        for child in value.values():
            content(child, found)
    elif isinstance(value, list):
        for child in value:
            content(child, found)


screens, other = {}, collections.Counter()
for path in files:
    doc = yaml.load(open(path), Loader=Loader)
    if not isinstance(doc, dict) or 'root' not in doc:
        other['not a screen with a body'] += 1
        continue
    family = ('SHARED' if 'shared-screens' in path else path.split('/')[-2] if path.startswith(ROOT)
              else 'demo:' + path.split('/')[1])
    name = path.split('shared-screens/')[1] if family == 'SHARED' else os.path.basename(path)
    bare = strip(doc, ('id',))
    found = set()
    content(bare, found)
    exact = json.dumps(bare, sort_keys=True)
    screens[path] = dict(
        fam=family, name=name, bytes=os.path.getsize(path), content=found, exact=exact,
        nocond=json.dumps(strip(doc, ('id', 'visible_when', 'enabled_when', 'extensions', 'session_defaults')), sort_keys=True),
        param='parameters' in doc, z=len(zlib.compress(exact.encode(), 9)))
print('screens with a body:', len(screens), dict(other))


def jaccard(a, b):
    return len(a & b) / len(a | b) if a | b else 1.0


def compression_gain(a, b):
    """Share of the smaller file that compression gets for free when it follows the other (line-sorted chunks)."""
    x, y = screens[a], screens[b]
    small, big = sorted((x, y), key=lambda s: len(s['exact']))
    step, total = 12000, 0
    for start in range(0, len(small['exact']), step):  # zlib only looks back 32 KiB, so pair matching chunks
        piece = small['exact'][start:start + step].encode()
        ref = big['exact'][max(0, start - 8000):start + step + 8000].encode()[-32000:]
        comp = zlib.compressobj(9, zdict=ref)
        total += len(comp.compress(piece) + comp.flush())
    return max(0.0, 1 - total / small['z'])


by_name = collections.defaultdict(list)
for path, screen in screens.items():
    if path.startswith(ROOT):
        by_name[screen['name']].append(path)

rows = []
for name, paths in by_name.items():
    if len(paths) < 2:
        continue

    def groups(key):
        grouped = collections.defaultdict(list)
        for path in paths:
            grouped[screens[path][key]].append(screens[path]['fam'])
        return sorted(grouped.values(), key=len, reverse=True)

    pairs = list(itertools.combinations(paths, 2))
    scores = {pair: jaccard(screens[pair[0]]['content'], screens[pair[1]]['content']) for pair in pairs}
    parent = {p: p for p in paths}

    def find(x):
        while parent[x] != x:
            x = parent[x]
        return x

    for (a, b), score in scores.items():
        if score >= 0.8:
            parent[find(a)] = find(b)
    clusters = collections.defaultdict(list)
    for path in paths:
        clusters[find(path)].append(screens[path]['fam'])
    gains = sorted(compression_gain(*pair) for pair in pairs)
    rows.append(dict(
        name=name, n=len(paths), exact=groups('exact'), nocond=groups('nocond'),
        clusters=sorted(clusters.values(), key=len, reverse=True),
        jmed=sorted(scores.values())[len(scores) // 2], gain=gains[len(gains) // 2],
        kb=sum(screens[p]['bytes'] for p in paths) // 1024, param=any(screens[p]['param'] for p in paths),
        redundant=len(paths) - len(clusters)))
rows.sort(key=lambda r: (-r['redundant'], -r['jmed']))
json.dump(rows, open(out_dir + '/rows.json', 'w'))
print('name | copies | identical groups | identical ignoring show/hide rules | >=80% same content groups | median content score | compression score | KB | parameterized')
for r in rows:
    print(f"{r['name'][:-5]:28} {r['n']:2} {[len(g) for g in r['exact']]} {[len(g) for g in r['nocond']]} "
          f"{[len(g) for g in r['clusters']]} J={r['jmed']:.2f} C={r['gain']:.2f} {r['kb']}K {'P' if r['param'] else ''}")

print('\nDIFFERENT FILE NAMES, or a family/demo copy of an existing shared screen (content score >= 0.75)')
seen = collections.defaultdict(list)
for a, b in itertools.combinations(screens, 2):
    x, y = screens[a], screens[b]
    na, nb = os.path.basename(a), os.path.basename(b)
    if na == nb and a.startswith(ROOT) and b.startswith(ROOT):
        continue
    if len(x['content']) < 5 or len(y['content']) < 5:
        continue
    score = jaccard(x['content'], y['content'])
    if score >= 0.75:
        ka = 'SHARED:' + x['name'] if x['fam'] == 'SHARED' else na
        kb = 'SHARED:' + y['name'] if y['fam'] == 'SHARED' else nb
        seen[tuple(sorted((ka, kb)))].append((round(score, 2), x['fam'], y['fam']))
for key, hits in sorted(seen.items(), key=lambda kv: -max(h[0] for h in kv[1])):
    print(key, len(hits), max(hits)[0], sorted({f for h in hits for f in h[1:]}))
