import html
import json
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parent
transcript = pathlib.Path(sys.argv[1])
prompt = ""
with transcript.open() as stream:
    for line in stream:
        event = json.loads(line)
        payload = event.get("payload", {})
        message = payload.get("output", "") if payload.get("name") == "goal_objective" else payload.get("message", "")
        if isinstance(message, str) and message.startswith("ok now what I'd like you to do is amonsst"):
            prompt = message
            break
if not prompt:
    prompt = f"Verbatim prompt not recoverable: user message not found in {transcript}"

def read(name, default):
    path = root / name
    return json.loads(path.read_text()) if path.exists() else default

def esc(value):
    return html.escape(str(value))

screens = read("screens.json", [])
models = read("models.json", {"models": []})["models"]
reference = {"Luna": "GPT-6 Luna", "Terra": "GPT-6.1 Terra", "Sol": "GPT-6.2 Sol"}
results = {}
for variant, model in reference.items():
    for part in (1, 2):
        for record in read(f"results/reference-{variant.lower()}-part{part}.json", {"screens":[]})["screens"]:
            results[model, record["id"]] = {"status": "ok", "result":record}
for path in (root / "results").glob("kilo-*.json"):
    row = json.loads(path.read_text())
    results[row["model"], row["id"]] = row
roster = [*reference.values(), *(model["id"] for model in models)]
cards = []
for screen in screens:
    sid = screen["id"]
    image = "experiment/" + screen["image"]
    reviews = []
    for model in roster:
        row = results.get((model, sid), {})
        if row.get("status") != "ok":
            raw = f'<pre>{esc(row["raw"])}</pre>' if row.get("raw") else ""
            body = f'<p>{esc(row.get("error","Awaiting review"))}</p>{raw}'
        else:
            item = row["result"]
            problems = ''.join(f'<li><strong>{esc(p["location"])}</strong> · {esc(p["impact"])} — {esc(p["evidence"])}</li>' for p in item["problems"])
            improvements = ''.join(f'<li><strong>{esc(p["location"])}</strong> — {esc(p["change"])} <small>{esc(p["benefit"])}</small></li>' for p in item["improvements"])
            body = (f'<h4>Problems</h4>{f"<ul>{problems}</ul>" if problems else "<p>None reported</p>"}'
                    f'<h4>Improvements</h4>{f"<ul>{improvements}</ul>" if improvements else "<p>None suggested</p>"}')
            if row.get("normalization"):
                body += f'<details><summary>Original response with formatting errors</summary><pre>{esc(row["raw"])}</pre></details>'
            if row.get("returned_model") and row["returned_model"] != model:
                body += f'<p>Gateway returned {esc(row["returned_model"])}</p>'
        reviews.append(f'<details class="review"><summary>{esc(model)}</summary>{body}</details>')
    title = f'{screen["family"]} / {screen["path"]}'
    viewport = screen["frame"]["viewport"]
    cards.append(f'<section id="screen-{sid}"><h2>{sid} · {esc(title)}</h2><p>{viewport["width"]} × {viewport["height"]} {esc(viewport["shape"])}</p>'
                 f'<div class="comparison"><button class="preview" aria-label="Enlarge {esc(title)}"><img src="{esc(image)}" alt="{esc(title)}"></button>'
                 f'<div>{"".join(reviews)}</div></div></section>')
nav = ' '.join(f'<a href="#screen-{s["id"]}">{s["id"]}</a>' for s in screens)
valid = sum(row.get("status") == "ok" for row in results.values())
page = f'''<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smoothie Control screenshot review</title>
<style>
*{{box-sizing:border-box}}body{{margin:0;background:#111821;color:#f1f5f7;font:16px/1.5 system-ui,sans-serif}}
main{{max-width:1450px;margin:auto;padding:clamp(16px,3vw,46px)}}h1,h2,h4,p{{margin:0 0 .55em}}
h1{{font-size:clamp(28px,4vw,48px)}}h2{{font-size:21px}}a{{color:#9fddff}}
nav{{display:flex;gap:8px;flex-wrap:wrap;margin:14px 0 24px}}nav a{{padding:4px 8px;border:1px solid #476170;border-radius:4px}}
section{{border-top:1px solid #476170;padding:24px 0;scroll-margin-top:14px}}summary{{cursor:pointer;color:#bbe2fa;padding:7px;overflow-wrap:anywhere}}
.comparison{{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.25fr);gap:20px;align-items:start}}
.review{{background:#182530;padding:0 8px;border-radius:4px;margin-bottom:6px}}ul{{padding-left:24px}}small{{color:#b8cad5}}
.preview{{padding:0;background:transparent;border:0;cursor:zoom-in;max-width:100%;text-align:left}}img{{display:block;max-width:100%;height:auto}}
blockquote{{max-height:8em;overflow:auto;color:#b8cad5;margin:8px 0 12px;padding-left:12px;border-left:2px solid #476170}}
code{{overflow-wrap:anywhere}}pre,blockquote{{white-space:pre-wrap;overflow-wrap:anywhere}}dialog{{background:transparent;border:0;padding:0;max-width:96vw;max-height:96vh}}
dialog::backdrop{{background:#000d}}dialog img{{object-fit:contain;max-width:96vw;max-height:96vh;cursor:zoom-out}}
@media(max-width:730px){{.comparison{{grid-template-columns:1fr}}}}
</style>
<main><h1>Smoothie Control screenshot review</h1><details open><summary>Model comparison</summary>
<blockquote>{esc(prompt)}</blockquote><p><code>{esc(transcript)}</code></p>
<p>{len(screens)} captured screens · {valid} of {len(screens)*len(roster)} structured reviews received</p>
<p><a href="experiment/method.md">Method and coverage</a> · <a href="experiment/rubric.txt">Reviewer rubric</a></p>
<nav aria-label="Screens">{nav}</nav>{"".join(cards)}</details></main>
<dialog aria-label="Full-size screenshot"><img alt=""></dialog>
<script>
const viewer=document.querySelector('dialog'), preview=viewer.querySelector('img');
document.querySelectorAll('.preview').forEach(button => button.addEventListener('click', () => {{
 const img=button.querySelector('img'); preview.src=img.src; preview.alt=img.alt; viewer.showModal();
}})); viewer.addEventListener('click', () => viewer.close());
</script></html>'''
output = root.parent / "experiment.html"
temp = output.with_suffix(".html.tmp")
temp.write_text(page)
temp.replace(output)
print(json.dumps({"type":"artifact","path":str(output),"screens":len(screens),"reviews":valid}))
