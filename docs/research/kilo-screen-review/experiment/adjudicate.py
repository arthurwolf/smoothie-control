import hashlib
import html
import json
import pathlib
import random
import re
import statistics
import sys

from review_data import reviews

root = pathlib.Path(__file__).resolve().parent
page = root.parent / 'experiment.html'
transcript = pathlib.Path(sys.argv[1])
prompt = ''
for line in transcript.open():
    event = json.loads(line)
    payload = event.get('payload', {})
    for candidate in [payload.get('message'), *[part.get('text') for part in payload.get('content', []) if isinstance(part, dict)]]:
        if isinstance(candidate, str) and candidate.startswith('ok now look at what all of the models said'):
            prompt = candidate
            break
    if prompt:
        break
assert prompt, 'The follow-up request was not found in the transcript'

def load(name):
    return json.loads((root / name).read_text())

screens = load('screens.json')
names = {'luna':'GPT-6 Luna','terra':'GPT-6.1 Terra','sol':'GPT-6.2 Sol'}
names.update({str(i): m['id'] for i,m in enumerate(load('models.json')['models'])})
labels = {
    'rect':'The image is a compact rectangle, and the subtitle is readable.',
    'afford':'The action reads like plain text. A consistent button or row boundary would improve discoverability.',
    'scroll':'The visible chevron marks the scroll boundary. The frame can show partial content but cannot establish that content is unreachable.',
    'stop':'Stop is already labelled. A clearer symbol could help, but changing its scope, disabling it, or calling it Emergency Stop requires separate evidence.',
    'clip':'Clipping must be visible in the pixels. Proximity to an edge or an intentional scroll cutoff alone does not establish a broken control.',
    'icon':'The icon is visible. Its styling or interpretation is a design judgment and its function cannot be inferred from the glyph alone.',
    'mixed':'The frame supports part of this observation. The stated cause or another part of the claim is unproven.',
    'overlap':'Check whether the marker actually obscures the claimed text or line. A separate badge or adjacent icon does not count as overlap.',
    'units':'A local unit label helps only where the value lacks one or depends on a remote heading.',
    'active':'The screenshot does not establish the selected or active value. Show a separate, truthful active state when the runtime knows it.',
    'compact':'A tighter or better positioned layout can expose useful content while preserving instructions and continuous scrolling.',
    'label':'More specific visible wording can clarify the screen, coordinate frame, control, or next step when that information is actually known.',
    'redundant':'The frame already supplies some of the proposed information, so the added wording has limited benefit.',
    'style':'The visible visual treatment supports a polish suggestion. The particular styling preference has limited functional weight.',
    'direction':'Aligning control order or cues with the direction of travel can reduce ambiguity without changing the commands.',
    'hint':'The badge is consistent with a control hint across the sample. Its placement can be confusing, but the image does not establish a stray icon or unrelated feature.',
    'contrast':'The frame supports a readability judgment. Any contrast change should preserve meaning, including disabled and status states.',
    'space':'The visible whitespace leaves room for a compact, relevant status summary if that information is available.',
    'unknown':'Use an explicit missing or unknown state. The dash alone does not justify replacing it with an assumed machine value.',
    'touch':'A larger label or usable target is plausible when there is room. The screenshot does not establish touch hitbox dimensions.',
    'schematic':'The small schematic is visible. A larger or better-labelled view can improve interpretation, if the labels match its data.',
    'color':'Color may aid scanning, but the existing labels already distinguish these controls and the proposed color has limited added value.',
    'state':'A static frame cannot establish the proposed machine state, runtime behavior, or availability of additional data.',
    'prereq':'When an action is unavailable, a truthful explanation of its prerequisite helps without bypassing any interlock.',
    'padding':'The element is near an edge. Padding may improve visual separation, but crowding alone is not clipping.',
    'labels':'More specific labels would distinguish output Off from the separate Stop action without changing either action.',
    'disabled':'A muted appearance can be intentional. The screenshot alone does not establish a fault or prove the action is blocked.',
    'distance':'Related content is visually separated. Grouping it can make the relationship clearer without changing behavior.',
    'title':'The ellipsis is visible. More width, wrapping, or a deliberately shorter title can retain the screen identity.',
    'float':'The detached marker has no visible adjacent control boundary or label in this frame.',
    'focus':'The highlighted state is already visible. Distinguishing focus from selection is useful, but a focus-like highlight does not establish the active destination.',
    'wrap':'The percentages visibly wrap despite horizontal space. Fit them on one line and reserve room for the hint.',
    'duplicate':'The frame visibly repeats state and the Job label in two regions. Clearer destinations would resolve the ambiguity.',
}
graded_reasons = {
    ('clip', 0): 'The claimed content is intact in this frame. Being near the edge is not evidence of clipping.',
    ('clip', 3): 'The pixels show the cited content visibly cut off at the boundary.',
    ('overlap', 0): 'The objects mentioned do not visibly overlap in the screenshot.',
    ('overlap', 1): 'A marker is visible, but the claim misidentifies what is clipped or overlapped.',
    ('overlap', 2): 'The nearby marker is visible. Reserving space for it can help, although the exact obstruction described is not fully supported.',
    ('overlap', 3): 'The marker visibly crosses the cited content. Keeping it clear would preserve legibility.',
    ('scroll', 0): 'The small chevron is consistent with a scroll cue. The suggested removal or replacement rests on an unsupported interpretation.',
    ('unknown', 0): 'The missing or unknown reading does not support the specific machine state proposed.',
    ('disabled', 0): 'The pictured state does not establish that the button is disabled.',
    ('units', 0): 'The existing value already includes a movement unit.',
    ('focus', 0): 'The screenshot does not support the proposed active or selected state.',
}
score_names = ['Unsupported or counterproductive', 'Limited', 'Useful', 'Strong']
specific = {
    ('02','0',0):'The entire 10 button fits inside the circle.',
    ('04','1',1):'Returning to machine origin is a motion command. The home-shaped title icon does not establish a need for that command.',
    ('06','1',0):'No active origin is labelled. The far-right badge on the first row does not establish which origin is active.',
    ('08','3',0):'The bottom of the word “policy” is visibly cut by the scrolling body boundary.',
    ('09','luna',0):'The existing position card already reads 30 mm.',
    ('11','2',3):'The Z-position card already spans both columns.',
    ('12','1',1):'Feature unavailability is not a reason to disable Stop.',
    ('13','1',1):'An additional Abort action is not justified without knowing the existing Stop semantics.',
    ('14','2',1):'An unknown reference reading does not prove the axis is unhomed.',
    ('15','1',0):'The first preset has a small marker, not evidence of a selected request. The Requested field still shows a dash.',
    ('16','3',0):'The mapping value is cut by the scroll viewport. No right-hand toggle is visible in the field.',
    ('17','0',0):'Back uses the normal footer styling, and the screenshot does not show navigation being blocked.',
    ('18','1',0):'Connection is genuinely cut by the scroll edge. The chevron sits on that edge and is not the sole cause.',
    ('19','2',1):'A door-state reading has no physical unit. The bare dash could still be labelled more clearly.',
}
answers = reviews()
lines = (root/'adjudication.txt').read_text().splitlines()
assert len(lines) == 9 * len(screens)
records = []
for screen_index, screen in enumerate(screens):
    offset = screen_index * 9
    sid = screen['id']
    assert lines[offset] == sid
    blob = (root/screen['image']).read_bytes()
    assert hashlib.sha256(blob).hexdigest() == screen['sha256']
    for model_index, (key, name) in enumerate(names.items()):
        answer = answers[sid,key]
        comments = [(category,item) for category in ('problems','improvements') for item in answer[category]]
        marks = lines[offset+model_index+1].split()
        assert len(comments)==len(marks), (sid,key,len(comments),len(marks))
        for index, ((category,item), mark) in enumerate(zip(comments,marks)):
            score, code = int(mark[0]), mark[1:]
            records.append(dict(screen=sid, model=name, category=category,index=index + 1,
                                comment=item, score=score,
                                rationale=specific.get((sid,key,index),graded_reasons.get((code,score),labels[code]))))
assert len(records)==493

def summarize(groups):
    flat = [item for group in groups for item in group]
    count = len(flat)
    useful = sum(value >= 2 for value in flat)
    # Extra comments cannot lower yield. At most two useful comments per screen count toward breadth-adjusted yield.
    return dict(comments=count, strong=flat.count(3), useful=useful, unsupported=flat.count(0),
                coverage=sum(any(value>=2 for value in group) for group in groups),
                precision=useful/count if count else None,
                yield_per_screen=sum(min(2,sum(value>=2 for value in group)) for group in groups)/len(groups))

rng = random.Random(48291)
sample_indices = [rng.choices(range(20),k=20) for _ in range(5000)]
def band(values):
    values = sorted(x for x in values if x is not None)
    return [values[int((len(values)-1)*q)] for q in (.025,.975)] if values else None

statistics_out = {}
for category in ('problems','improvements'):
    statistics_out[category] = {}
    for model in names.values():
        groups = [[row['score'] for row in records if row['model']==model and row['category']==category and row['screen']==screen['id']] for screen in screens]
        summary = summarize(groups)
        boot = [summarize([groups[index] for index in indices]) for indices in sample_indices]
        for metric in ('precision','yield_per_screen'):
            summary[metric+'_interval'] = band([run[metric] for run in boot])
        statistics_out[category][model] = summary

def escape(value):
    return html.escape(str(value))

out = {'scale':score_names,'scores':records,'statistics':statistics_out}
(root/'score-results.json').write_text(json.dumps(out, ensure_ascii=False, indent=2)+'\n')

def cards():
    for screen in screens:
        sid = screen['id']
        title = escape(f'{screen["family"]} / {screen["path"]}')
        yield f'<section id="scored-{sid}"><h2>{sid} · {title}</h2><div class="comparison"><button class="preview" aria-label="Enlarge {title}"><img src="experiment/{screen["image"]}" alt="{title}"></button><div>'
        for model in names.values():
            scores = [record for record in records if record['screen']==sid and record['model']==model]
            yield f'<details class="review"><summary>{escape(model)} · {len(scores)} comments</summary>'
            for category in ('problems','improvements'):
                yield f'<h4>{category.capitalize()}</h4>'
                entries = [row for row in scores if row['category']==category]
                if not entries:
                    yield '<p>No comments in this category.</p>'
                for row in entries:
                    item = row['comment']
                    score = row['score']
                    quoted = ' · '.join(escape(value) for value in item.values())
                    yield f'<div class="scored-comment"><p>{quoted}</p><p><strong>{score}/3 · {score_names[score]}</strong> — {escape(row["rationale"])}</p></div>'
            yield '</details>'
        yield '</div></div></section>'

def stats():
    yield '<section id="review-stats"><h2>Model statistics</h2><p>All 493 comments were checked against the 20 screenshots. Scores of 2 or 3 count as useful. Each model appears in both tables.</p>'
    yield '<p><strong>Quality</strong> is the useful share of comments made. <strong>Coverage</strong> is screens with any useful comment. <strong>Yield</strong> is useful comments per screenshot, allowing at most two per screenshot in each category. A model does not lose yield by offering additional ideas, and silence earns zero yield.</p>'
    yield '<p>Brackets give 95% resampling intervals, using the same 20 screenshot draws for all models. They reflect sample variability only. The screenshots were selected for diversity, related screens share layouts, and one reviewer scored the comments. Coverage is not recall because the experiment has no independent complete defect inventory. Gateway automatic routes may switch underlying models.</p>'
    yield '<p><strong>On this sample:</strong> Particle 1 produced the most useful defect reports per screenshot under the capped metric, covering 13 of 20 screens. Sol had the highest usability yield and reached all 20. Terra produced five useful defect reports from five comments, which shows why quality alone can give a misleading impression of breadth.</p>'
    for category, models in statistics_out.items():
        yield f'<h3>{category.capitalize()}</h3><div class="stat-scroll" tabindex="0"><table><thead><tr><th scope="col">Model</th><th scope="col">Comments</th><th scope="col">Strong</th><th scope="col">Unsupported</th><th scope="col">Quality [interval]</th><th scope="col">Coverage</th><th scope="col">Yield [interval]</th></tr></thead><tbody>'
        for name, row in models.items():
            quality = row['precision']
            q = row['precision_interval']
            yi = row['yield_per_screen_interval']
            quality_display = f'{quality:.0%} [{q[0]:.0%}–{q[1]:.0%}]' if q else 'No comments'
            yield f'<tr><th scope="row">{escape(name)}</th><td>{row["comments"]}</td><td>{row["strong"]}</td><td>{row["unsupported"]}</td><td>{quality_display}</td><td>{row["coverage"]}/20</td><td>{row["yield_per_screen"]:.2f} [{yi[0]:.2f}–{yi[1]:.2f}]</td></tr>'
        yield '</tbody></table></div>'
    yield '<p><a href="experiment/score-results.json">Download comment scores and statistics</a></p></section>'

chapter = ''.join([
    '<details id="adjudication" open><summary>Independent comment scores</summary>',
    f'<blockquote>{escape(prompt)}</blockquote><p><code>{escape(transcript)}</code></p>',
    '<p>3 = specific and well supported, 2 = useful with a caveat, 1 = limited or speculative, 0 = unsupported or counterproductive. For defect claims I checked the visible evidence. For suggestions I considered likely operator benefit and whether the change preserves control semantics.</p>',
    '<nav aria-label="Scored screenshots"><a href="#review-stats">Model statistics</a>',
    *[f'<a href="#scored-{row["id"]}">{row["id"]}</a>' for row in screens], '</nav>',
    *cards(), *stats(), '</details>',
])
source = page.read_text()
source = re.sub(r'<details id="adjudication" open>.*?(?=</main>)','',source, flags=re.S)
source = source.replace('<details open><summary>Model comparison','<details><summary>Model comparison')
source = source.replace('</main>',chapter+'</main>')
css = '''
.stat-scroll{overflow-x:auto}table{border-collapse:collapse;width:100%}
th,td{padding:8px;text-align:left;border-bottom:1px solid #476170}td{white-space:nowrap}
.scored-comment{border-top:1px solid #476170;padding:8px 0;margin:4px 0}
.scored-comment strong{color:#9fddff}
'''
if '.stat-scroll{' not in source:
    source = source.replace('</style>',css+'</style>')
temp=page.with_suffix('.html.tmp')
temp.write_text(source)
temp.replace(page)
print(json.dumps({'type':'result','screens':len(screens),'reviews':len(answers),'scored_comments':len(records),'path':str(page)}))
