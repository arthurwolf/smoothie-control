"""Append the reviewed Astra snapshot without changing the implementation ledger."""
import json
from html import escape
from pathlib import Path
from shutil import copyfile
from zipfile import ZipFile, ZIP_DEFLATED

source = Path(__file__).resolve().parent / 'astra'
assets = source.parents[2] / 'component-adoption-review'
page = assets.with_suffix('.html')
transcript = next(Path.home().glob('.codex/sessions/**/*01a29165-65ab-7253-bc9f-5d2f7639a377.jsonl'))
prompts = []
for line in transcript.open():
    if '"role":"user"' not in line[:210]:
        continue
    event = json.loads(line)
    if event.get('ordinal') in (23027,23080,23108,23280,23338,23364,23452):
        prompts.append(escape(event['payload']['content'][0]['text']))
assert len(prompts) == 7
rows = list(map(json.loads, (source/'by-screen.jsonl').open()))
assert len(rows) == 649 and sum(len(r['suggestions']) for r in rows) == 3017
names = sorted({s['kind'] for r in rows for s in r['suggestions']})
assert len(names) == 54
links = []
for name, label in [('reviewed-changes.csv','All proposals and rejections'),('by-screen.jsonl','Per-screen data'),('all-usage.csv','Batch costs'),('source-followup.json','Three updated screens')]:
    target = assets / ('astra-'+name)
    copyfile(source/name, target)
    links.append(f'<a download href="{assets.name}/{target.name}">{label}</a>')
with ZipFile(assets/'astra-reviews.zip','w',ZIP_DEFLATED) as archive:
    for path in sorted(source.iterdir()):
        if path.is_file() and path.suffix in ('.csv','.jsonl','.txt','.json'):
            archive.write(path,path.name)
links.append(f'<a download href="{assets.name}/astra-reviews.zip">Both reviews and supporting files</a>')
chapter = f'''<details open class="chapter" id="astra"><summary>23 December 2026 · 3,017 proposed changes across 649 screens</summary>
<aside><details><summary>Original requests and source</summary>
{''.join('<blockquote style="white-space:pre-wrap">'+q+'</blockquote>' for q in prompts)}
<code>{escape(str(transcript))}</code></details></aside>
<h2>Find a proposed change</h2>
<p>GPT-6.3 Astra reviewed 647 screens at four simulated sizes and two runtime screens from source. It kept 1,711 suggestions, revised 1,164, added 142 and dropped 57. Implementation and testing remain separate.</p>
<p>The review covered 73,946 of 73,986 screen and component pairs. The 40 gaps fall within the requested 5% tolerance. Estimated Batch cost was $85.66 after $41.47 in net cache savings.</p>
<style>#astra {{overflow-wrap:anywhere}} #astra :is(select,input) {{font:inherit;padding:.45em;max-width:100%;box-sizing:border-box}} #astra article {{padding:1em 0;border-top:1px solid #8797aa66}} #astra article summary {{cursor:pointer}} #astra label {{display:inline-block;max-width:100%;margin:0 .6em .6em 0}}</style>
<label>Screen path<br><input type="search" id="screen-path" placeholder="e.g. live-inputs"></label>
<label>Component<br><select id="component-name"><option value="">All 54 kinds</option>{''.join('<option>'+escape(k)+'</option>' for k in names)}</select></label>
<p id="astra-count" aria-live="polite"></p>
<details><summary>Evidence and downloads</summary><p>Copied from docs/plan/component-adoption/astra. The original reviews preserve the component numbers listed in components.csv. The follow-up covers changes to display settings, login and Wi-Fi.</p><div class="jump">{' '.join(links)}</div></details>
<div id="astra-results">'''
sections = [chapter]
for row in rows:
    path = escape(row['path'])
    chapter = f'<article><details><summary>{path} · {len(row["suggestions"])} proposals</summary>'
    if row['source_changed']=='True':
        chapter += '<strong>Source changed after review. See the follow-up in Evidence and downloads.</strong>'
    chapter += '<p>'+escape(row['assessment'])+'</p>'
    for s in row['suggestions']:
        chapter += f'<section data-kind="{escape(s["kind"])}"><strong>{escape(s["kind"])} · {escape(s["status"])}</strong>'
        for field in ('target','change','reason'):
            if s[field]:
                chapter += '<p>'+escape(str(s[field]))+'</p>'
        chapter += '</section>'
    chapter += '<h3>Checks and uncertainties</h3><ul>'+''.join('<li>'+escape(str(x))+'</li>' for x in row['verify']+row['uncertain'])+'</ul></details></article>'
    sections.append(chapter)
chapter = ''.join(sections) + '''</div><script>
{
    const query=document.querySelector('#screen-path'), kind=document.querySelector('#component-name');
    const articles=[...document.querySelectorAll('#astra-results article')];
    function filterReview(){
        let screens=0, changes=0;
        for(const article of articles){
            const match=article.querySelector('summary').textContent.toLowerCase().includes(query.value.trim().toLowerCase());
            let count=0;
            for(const item of article.querySelectorAll('section')){
                item.hidden=!!kind.value && item.dataset.kind!==kind.value;
                if(!item.hidden) count++;
            }
            article.hidden=!match || (!!kind.value && !count);
            if(!article.hidden){ screens++; changes+=count; }
        }
        document.querySelector('#astra-count').textContent=screens+' of 649 screens · '+changes+' of 3,017 proposals';
    }
    query.addEventListener('input',filterReview);
    kind.addEventListener('change',filterReview);
    filterReview();
}
</script></details>'''
text = page.read_text()
start, end = '<!-- astra start -->','<!-- astra end -->'
if start in text:
    text = text.split(start)[0]+text.split(end)[1]
assert text.count('</main>') == 1
text = text.replace('<details open class="chapter">','<details class="chapter">')
page.write_text(text.replace('</main>',start+chapter+end+'</main>'))
print(json.dumps(dict(type='artifact',path=str(page),screens=len(rows))))
