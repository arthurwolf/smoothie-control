#!/usr/bin/env python3
"""Screen census (plan Task 0a): files, bytes, roots, nodes, variants, placeholders, duplicates, large documents.
Usage: census.py OUT.json   (reads examples/interface-sets and examples/shared-screens)"""
import hashlib, json, re, sys
from pathlib import Path
import yaml
Loader = getattr(yaml, "CSafeLoader", yaml.SafeLoader)
import os
ROOT = Path(os.environ.get("CENSUS_EXAMPLES") or Path(__file__).resolve().parents[2] / "examples")
SKIP = re.compile(r"^(package|theme.*)\.yaml$")

def count_nodes(node):
    if isinstance(node, dict):
        return (1 if "kind" in node and "id" in node else 0) + sum(count_nodes(v) for v in node.values())
    if isinstance(node, list):
        return sum(count_nodes(v) for v in node)
    return 0

def roots_of(doc):
    out = []
    if isinstance(doc.get("root"), dict): out.append(doc["root"])
    for v in doc.get("variants") or []:
        if isinstance(v, dict) and isinstance(v.get("root"), dict): out.append(v["root"])
    return out

def body_hash(doc):
    clone = {k: v for k, v in doc.items() if k != "id"}
    return hashlib.sha256(json.dumps(clone, sort_keys=True, default=str).encode()).hexdigest()

def main():
    sets, files, groups = {}, 0, {}
    total = dict(files=0, bytes=0, lines=0, roots=0, nodes=0, variants=0, when_variants=0, placeholder_roots=0, expr_bytes=0, over_200k=0, largest=0)
    for path in sorted(set(ROOT.glob("*/*/**/*.yaml")) | set(ROOT.glob("shared-screens/**/*.yaml"))):
        rel = path.relative_to(ROOT)
        if SKIP.match(path.name) or path.name == "frame.yaml" and False: continue
        text = path.read_text(); size = len(text.encode())
        try: doc = yaml.load(text, Loader=Loader)
        except Exception: continue
        if not isinstance(doc, dict) or ("root" not in doc and "variants" not in doc): continue
        group = rel.parts[1] if rel.parts[0] == "interface-sets" else "shared-screens"
        s = sets.setdefault(group, {k: 0 for k in total})
        rts = roots_of(doc); vs = doc.get("variants") or []
        placeholders = text.count("Waiting for the machine profile")
        exprs = sum(len(m) for m in re.findall(r"(?m)^\s*(?:visible_when|enabled_when|when):\s*(.+)$", text))
        nodes = sum(count_nodes(r) for r in rts)
        lines = text.count("\n")
        conditional = sum(1 for v in vs if isinstance(v, dict) and v.get("when"))
        for t in (s, total):
            t["files"] += 1; t["bytes"] += size; t["lines"] += lines; t["roots"] += len(rts)
            t["nodes"] += nodes; t["variants"] += len(vs)
            t["when_variants"] += conditional
            t["placeholder_roots"] += placeholders; t["expr_bytes"] += exprs
            t["over_200k"] += size > 200_000; t["largest"] = max(t["largest"], size)
        if group != "shared-screens": groups.setdefault(body_hash(doc), []).append(str(rel))
    dup = [g for g in groups.values() if len(g) > 1]
    report = {"total": total, "sets": sets, "identical_except_id_groups": len(dup), "identical_except_id_files": sum(len(g) for g in dup), "duplicate_groups": dup[:60]}
    Path(sys.argv[1]).write_text(json.dumps(report, indent=1))
    print(json.dumps({"type": "summary", **total, "identical_groups": len(dup), "out": sys.argv[1]}))
main()
