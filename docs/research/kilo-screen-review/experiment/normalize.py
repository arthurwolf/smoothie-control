import json
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent
fields = {"problems":("location","evidence","impact"), "improvements":("location","change","benefit")}
decoder = json.JSONDecoder()

def array(text):
    rest = text.lstrip()
    values = []
    while not rest.startswith("]"):
        if not rest.startswith("{"):
            raise ValueError("Expected an entry or the array close")
        value, finish = decoder.raw_decode(rest)
        values.append(value)
        rest = rest[finish:].lstrip()
        if rest.startswith(","):
            rest = rest[1:].lstrip()
        elif not rest.startswith("]"):
            raise ValueError("Missing entry delimiter")
    return values, rest[1:]

def extract(raw, sid):
    text = raw.strip()
    if text.startswith("```"):
        text = re.sub(r"^```(?:json)?\s*|\s*```$", "", text, flags=re.I)
    try:
        candidates = json.loads(text)["screens"]
        matches = [row for row in candidates if row.get("id") == sid]
        if len(matches) == 1:
            return matches[0]
        if len(matches) == 2 and {frozenset(row) for row in matches} == {
            frozenset({"id", "problems"}), frozenset({"id", "improvements"})
        }:
            return matches[0] | matches[1]
        populated = [row for row in matches if row.get("problems") or row.get("improvements")]
        if len(populated) == 1:
            return populated[0]
    except (ValueError, KeyError, TypeError):
        pass
    # Accept complete entries for the first matching screen. The outer wrapper may have
    # transposed closing delimiters or contain a repeated empty example.
    text = text.replace(chr(92)*2+'"', chr(92)+'"')
    head = re.match(r'^\s*\{\s*"screens"\s*:\s*\[\s*\{\s*"id"\s*:\s*"([^"]+)"\s*,\s*"problems"\s*:\s*\[', text)
    if not head or head[1] != sid:
        raise ValueError("No matching first screen")
    problems, rest = array(text[head.end():])
    head = re.match(r'^\s*,\s*"improvements"\s*:\s*\[', rest)
    if not head:
        raise ValueError("Missing improvements")
    improvements, rest = array(rest[head.end():])
    if not re.fullmatch(r'[\s}\],]*(?:\{\s*"id"\s*:\s*"[0-9]+"\s*,\s*"problems"\s*:\s*\[\s*\]\s*,\s*"improvements"\s*:\s*\[\s*\]\s*\}[\s}\],]*)?',rest):
        raise ValueError("Unrecognized tail after first screen")
    return dict(id=sid, problems=problems, improvements=improvements)

for path in sorted((root / "results").glob("kilo-*.json")):
    row = json.loads(path.read_text())
    if not row.get("raw"):
        continue
    try:
        item = row.get("result") or extract(row["raw"], row["id"])
        normalized = {"id": row["id"]}
        for key, keys in fields.items():
            entries = [{field: entry[field] for field in keys} for entry in item[key]]
            if len(entries)>3 or any(not isinstance(value,str) or not value.strip() for entry in entries for value in entry.values()):
                raise ValueError("Entry limit or value")
            if key=="problems" and any(entry["impact"] not in {"high","medium","low"} for entry in entries):
                raise ValueError("Invalid impact")
            normalized[key] = entries
    except (ValueError, KeyError, TypeError, AttributeError) as exc:
        print(json.dumps({"type":"error","path":path.name,"reason":str(exc)}))
        continue
    if row["status"] != "ok" or row.get("result") != normalized:
        row["normalization"] = "Recovered matching record or projected required fields without changing finding text"
        row["status"] = "ok"
        row.pop("error", None)
        row["result"] = normalized
        path.write_text(json.dumps(row, indent=2, ensure_ascii=False))
