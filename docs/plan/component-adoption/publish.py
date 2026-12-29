"""Publish the ongoing rollout chapter in both offline records, preserving earlier chapters."""
import csv
from hashlib import sha256
from html import escape as esc
import json
from pathlib import Path
import re
import shutil
import sys
from PIL import Image

HERE = Path(__file__).resolve().parent
DOCS = HERE.parents[1]
GALLERY = DOCS/'component-adoption-gallery'
REVIEW = DOCS/'component-adoption-review'
START = '<!-- component rollout start -->'
END = '<!-- component rollout end -->'


def update(page, title, body, prompt):
    target = page.with_suffix('.html')
    text = target.read_text()
    chapter = (START+'<details open class="chapter" id="rollout"><summary>21 December 2026 · '+esc(title)+
               '</summary><aside><details><summary>Original request and source</summary>'+prompt+
               '</details></aside>'+body+'</details>'+END)
    if START in text:
        if text.count(START)!=1 or text.count(END)!=1:
            raise ValueError('Ambiguous chapter')
        text = text.split(START)[0]+chapter+text.split(END)[1]
    else:
        pos = text.index('<dialog ') if page==GALLERY else text.index('</main>')
        text = text[:pos]+chapter+text[pos:]
    target.write_text(text)


def kinds(row):
    """Keep cooperating components searchable without duplicating a comparison."""
    return [row['kind'], *row.get('also', [])]


def source_matches(row):
    source = HERE.parents[2]/row['route']
    return source.is_file() and sha256(source.read_bytes()).hexdigest() == row['after_source']


def compare(row):
    fields = ' '.join(f'data-{key}="{esc(row[key])}"' for key in ('category','interface','task'))
    fields += f' data-kind="{esc(" ".join(kinds(row)))}"'
    markup = f'<section {fields} id="{esc(row["id"])}"><strong>{esc(row["category"])} · {esc(" + ".join(kinds(row)))}</strong>'
    if row.get('supersedes'):
        markup += f' <a href="#{esc(row["supersedes"])}">Earlier comparison</a>'
    if row.get('replacement'):
        markup += f' <a href="#{esc(row["replacement"])}">Updated comparison</a>'
    if not source_matches(row):
        markup += '<p><strong>Earlier version.</strong> The screen source has changed since this capture.</p>'
    markup += f'<h2>{esc(row["task"])}</h2><small>{esc(row["route"])} · {esc(row["size"])} · {esc(row["state"])}</small>'
    markup += f'<p>{esc(row["benefit"])}</p><div class="pair">'
    for phase in ('before','after'):
        image = GALLERY/row[phase]
        if image.parent!=GALLERY or not image.is_file():
            raise ValueError(image)
        thumb = GALLERY/('preview-'+row[phase+'_image']+'.png')
        with Image.open(image) as original:
            if not thumb.exists():
                original.thumbnail((560,420),Image.Resampling.LANCZOS)
                original.save(thumb)
        markup += f'<button type="button"><b>{phase.title()}</b><img loading="lazy" src="{GALLERY.name}/{thumb.name}" data-full="{GALLERY.name}/{esc(image.name)}" alt="{esc(row["task"])}"></button>'
    return markup+'</div><details><summary>Source versions and check</summary><code>'+esc(row['before_source']+' → '+row['after_source'])+'</code><p>'+esc(row['check'])+'</p></details></section>'


def usage_summary():
    """Keep authored references separate from expansion estimates and screenshot counts."""
    folder = HERE / 'rollout'
    changes = list(map(json.loads, (folder/'source-changes.jsonl').open()))
    usage = list(csv.DictReader((folder/'usage.csv').open()))
    snapshot = json.loads((folder/'current-scope.json').read_text())['destinations']
    outdated = sum(not source_matches(dict(route=path.partition('#')[0], after_source=version))
                   for path, version in snapshot.items())
    warning = (f'<p><strong>Inventory refresh pending.</strong> {outdated} of {len(snapshot)} '
               'recorded destinations have changed since this count.</p>') if outdated else ''
    blocks = []
    for scope, name in [('operator', 'Operator interfaces'), ('demo', 'Demos'), ('example', 'Examples')]:
        sources = [r for r in changes if r['scope'] == scope]
        rows = [r for r in usage if r['scope'] == scope]
        categories = sorted({r['category'] for r in rows})
        existing = [r for r in sources if r['before'] is not None]
        new_screens = [r for r in sources if r['before'] is None]
        counts = sum(bool(r['direct']) for r in existing)
        gains = {kind for r in existing for kind, delta in r['direct'].items() if delta > 0}
        parts = [f'<h3>{name}</h3><p>Of {len(existing)} edited screens, {counts} changed their '
                 f'direct component counts. {len(gains)} kinds gained uses on at least one existing screen. '
                 f'{len(new_screens)} new screens have no baseline.</p>']
        for category in categories:
            members = [r for r in rows if r['category'] == category]
            def totals(field):
                return sum(int(r[field]) for r in members)
            on_existing = {r['kind']: sum(s['direct'].get(r['kind'], 0) for s in existing)
                           for r in members}
            new_total = 0
            for r in members:
                kind = r['kind']
                new_count = sum(s['direct'].get(kind, 0) for s in new_screens)
                if int(r['direct_after']) - int(r['direct_before']) != on_existing[kind] + new_count:
                    raise ValueError(f'Inconsistent direct counts for {scope}/{kind}')
                new_total += new_count
            parts.append(f'<details><summary>{esc(category.title())} · '
                         f'{totals("direct_before"):,} → {totals("direct_after"):,} direct</summary>'
                         f'<p>Net change on existing screens {sum(on_existing.values()):+,}. '
                         f'New screens account for {new_total:,} references.</p>'
                         f'<p>Nested references {totals("nested_before"):,} → {totals("nested_after"):,}</p><ul>')
            for r in members:
                parts.append(f'<li><code>{esc(r["kind"])}</code> · direct {int(r["direct_before"]):,} → '
                             f'{int(r["direct_after"]):,} (existing screens {on_existing[r["kind"]]:+,}) · nested {int(r["nested_before"]):,} → '
                             f'{int(r["nested_after"]):,}</li>')
            parts.append('</ul></details>')
        blocks.append(''.join(parts))
    return ('<section><h2>Changes since the rollout began</h2>' + warning +
            '<p>Each destination counts once, including concurrent edits. Direct references count every '
            'authored layout. Nested references count components inside component definitions, including '
            'conditional branches. Neither count measures visible instances or one-for-one replacements.</p>'
            + ''.join(blocks) + '</section>')


def retain_line_records():
    """Keep JSON Lines downloads readable in the offline inbox's plain-text viewer."""
    page = REVIEW.with_suffix('.html')
    text = page.read_text()
    pattern = re.compile(r'<a\b[^>]*href="(component-adoption-review/[^"]+?\.jsonl)(?:\.txt)?"[^>]*>')
    def retain(match):
        source = DOCS / match[1]
        if source.is_symlink() or not source.resolve().is_relative_to(REVIEW.resolve()):
            raise ValueError(source)
        target = source.with_suffix('.jsonl.txt')
        if target.is_symlink():
            raise ValueError(target)
        if not target.exists() or target.read_bytes() != source.read_bytes():
            shutil.copyfile(source, target)
        tag = match[0].replace('href="'+match[1]+'"', 'href="'+match[1]+'.txt"')
        return re.sub(r'\bdownload(?=[ >])', lambda _: 'download="'+esc(source.name)+'"', tag)
    page.write_text(pattern.sub(retain, text))
    for name in ('changes', 'history', 'related'):
        shutil.copyfile(GALLERY/(name+'.jsonl'), GALLERY/(name+'.jsonl.txt'))


def publish(transcript):
    messages = [x['content'][0]['text'] for x in map(lambda line:json.loads(line)['payload'],transcript.open())
                if x.get('role')=='user' and x['content'][0]['text'].startswith('/goal Implement and verify the ENTIRE Smoothie Control')]
    prompt = '<blockquote>'+esc(messages[0])+'</blockquote><code>'+esc(str(transcript.resolve()))+'</code>'
    rows = sorted(map(json.loads,(GALLERY/'changes.jsonl').open()),key=lambda r:(r['kind'],r['task']))
    matching = sum(map(source_matches, rows))
    freshness = (f'<p><strong>{matching} of {len(rows)} comparisons match the current screen files.</strong> '
                 'Earlier versions remain available for reference. Source matches alone do not establish visual or interaction coverage.</p>')
    controls = '<div class="jump">'
    for key in ('category','kind','interface','task'):
        controls += f'<label>{key.title()} <select style="max-width:220px" data-field="{key}"><option value="">All</option>'
        values = {kind for row in rows for kind in kinds(row)} if key == 'kind' else {r[key] for r in rows}
        controls += ''.join(f'<option>{esc(v)}</option>' for v in sorted(values))+'</select></label>'
    controls += ('<label>Review code <input id="comparison-code" type="search" size="9" '
                 'style="color-scheme:dark" autocomplete="off"></label>'
                 '<input type="button" style="color-scheme:dark" id="clear-comparisons" value="Clear filters">'
                 '</div><p aria-live="polite" id="count"></p>')
    script = """<script>
{
    const choices = Array.from(document.querySelectorAll('#rollout select'));
    const comparisons = document.querySelectorAll('#rollout section[data-kind]');
    const current = new Set(document.querySelectorAll('#adoptions section[data-kind]'));
    const code = document.getElementById('comparison-code');
    function filterComparisons() {
        const query = code.value.trim().toUpperCase();
        let visible = 0, related = 0;
        for (const comparison of comparisons) {
            const matchesCode = !query || Array.from(comparison.querySelectorAll('[data-review-ref]'))
                .some(badge => badge.dataset.reviewRef.toUpperCase() === query);
            comparison.hidden = !matchesCode || choices.some(choice => {
                if (!choice.value) return false;
                const field = choice.dataset.field;
                const value = comparison.dataset[field];
                return field === 'kind' ? !value.split(' ').includes(choice.value) : value !== choice.value;
            });
            if (!comparison.hidden) {
                if (current.has(comparison)) visible++;
                else related++;
            }
        }
        document.getElementById('count').textContent = visible + ' of ' + current.size +
            ' rollout comparisons shown. ' + related + ' related or historical examples shown separately. Target 300 verified changes.';
    }
    for (const choice of choices) choice.addEventListener('change', filterComparisons);
    code.addEventListener('input', filterComparisons);
    function clearFilters() {
        for (const choice of choices) choice.value = '';
        code.value = '';
        filterComparisons();
    }
    document.getElementById('clear-comparisons').addEventListener('click', clearFilters);
    window.addEventListener('hashchange', () => {
        const target = document.querySelector(':target');
        if (target?.closest('section[data-kind][hidden]')) {
            clearFilters();
            target.scrollIntoView();
        }
    });
    filterComparisons();
}
</script>"""
    related = list(map(json.loads, (GALLERY/'related.jsonl').open()))
    extra = '<h2>Behavior demonstrations and layout repairs excluded from the component count</h2>'
    extra += ''.join(map(compare, related))
    history = list(map(json.loads, (GALLERY/'history.jsonl').open()))
    revisions = {r['id']: r for r in rows + history}
    replacements = {r['supersedes']: r for r in revisions.values() if 'supersedes' in r}
    if len(revisions) != len(rows) + len(history) or set(replacements) != {r['id'] for r in history}:
        raise ValueError('Missing or duplicated gallery revision')
    extra += '<h2>Earlier comparisons excluded from the current count</h2>'
    for old in history:
        new = replacements[old['id']]
        if old['route'] != new['route'] or old['kind'] != new['kind']:
            raise ValueError(old['id'])
        extra += compare(dict(old, replacement=new['id']))
    update(GALLERY,'Rollout comparisons in progress', freshness+'<p>Matched browser renders from the indicated screen sources. Readings are simulated. Select a screenshot to enlarge it.</p>'+controls+'<div id="adoptions">'+''.join(map(compare,rows))+'</div>'+extra+script,prompt)
    links = []
    for path in sorted((HERE/'rollout').iterdir()):
        if path.suffix not in ('.csv','.json','.jsonl','.md') and not path.name.endswith('.jsonl.gz'):
            continue
        dest=REVIEW/('rollout-'+path.name)
        shutil.copyfile(path,dest)
        links.append(f'<a download href="{REVIEW.name}/{dest.name}">{esc(path.name)}</a>')
    counts={}
    for row in csv.DictReader((HERE/'rollout/pairs.csv').open()):
        counts[row['status']]=counts.get(row['status'],0)+1
    summary = ', '.join(f'{v:,} {esc(k)}' for k,v in counts.items())
    update(REVIEW,'Rollout coverage in progress', f'<p>Component and screen pairs · {summary}</p>'+freshness+f'<p><a href="{GALLERY.name}.html#rollout">Browse comparisons</a>. Final verification remains open.</p>'+ usage_summary() + (HERE/'progress.fragment').read_text() +'<details><summary>Rollout snapshot and evidence downloads</summary><p>Copied from docs/plan/component-adoption/rollout.</p><div class="jump">'+' '.join(links)+'</div></details>',prompt)
    retain_line_records()
    print(json.dumps(dict(type='summary',gallery=str(GALLERY.with_suffix('.html')),review=str(REVIEW.with_suffix('.html')),comparisons=len(rows))))


if __name__=='__main__':
    publish(Path(sys.argv[1]))
