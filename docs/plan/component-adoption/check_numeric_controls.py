"""Verify slider/readout pairs and signed adjustments in saved screen definitions."""
import argparse
from collections import Counter
import csv
import hashlib
import json
import re
from pathlib import Path

from inventory import ALIAS, ROOT, ScreenLoader, classify, nodes, yaml


def paired_field(slider, controls):
    """A numeric editor shares the draft. A readout may wrap it with unit()."""
    key = slider["id"]
    draft = slider.get("bindings", {}).get("value", "")
    if not draft or slider.get("show_value", True):
        return None
    for field in controls:
        kind = field["kind"]
        if kind not in ("text", "number_input"):
            continue
        identifier = field.get("id", "")
        bindings = field.get("bindings", {})
        if kind == "text":
            if identifier != key + "_reading" or field.get("text_align") != "center":
                continue
            text = compact(bindings.get("text", ""))
            value = compact(draft)
            if text == value or text.startswith((f"unit(({value}),", f"unit({value},")):
                return field
        elif compact(draft) == compact(bindings.get("value", "")):
            return field
    return None


def compact(expression):
    return "".join(expression.split())


def adjustment_sign(button):
    """Recognize literal increments of the edited draft, even if both icon and sign disappeared."""
    for action in button.get("events", {}).get("activate", []):
        if action.get("kind") != "set_state":
            continue
        value = action.get("value")
        if not isinstance(value, dict) or not isinstance(value.get("expr"), str):
            continue
        field = re.escape(action.get("scope", "screen") + "." + action["key"])
        change = re.search(field + r"(?:\?\?-?\d+(?:\.\d+)?)?\)*([+-])\(?(-?\d+(?:\.\d+)?)\)*(?:,|$)",
                           compact(value["expr"]))
        if change and float(change[2]):
            negative = (change[1] == "-") != (float(change[2]) < 0)
            return "−" if negative else "+"
    return None


def check_layout(digest, path, layout_index, root):
    controls = list(nodes(root))
    for node in controls:
        kind = node["kind"]
        identifier = node.get("id", "")
        pair = ""
        error = ""
        mode = kind
        if kind == "slider":
            field = paired_field(node, controls)
            if field:
                pair = field["id"]
                mode = "exact" if field["kind"] == "number_input" else "readout"
            else:
                error = "Expected a matching numeric editor or centred readout with show_value false"
        elif kind == "button":
            sign = node.get("extensions", {}).get("smoothie:step-sign")
            asset = node.get("asset", "")
            direction = adjustment_sign(node)
            if not direction and not sign and not asset.endswith(("square-rounded-minus.png", "square-rounded-plus.png")):
                continue
            mode = "step"
            expected = {"+": "square-rounded-plus.png", "−": "square-rounded-minus.png"}
            icon = (ROOT / "examples/shared-screens" / asset[7:] if asset.startswith("shared/")
                    else path.parent / asset)
            if direction and direction != sign:
                error = "Signed step does not match the draft adjustment"
            elif sign not in expected or Path(asset).name != expected[sign]:
                error = "The sign and filled adjustment icon must agree"
            elif not icon.is_file():
                error = "Missing step icon asset"
        elif kind == "text_input":
            # The Pi host parses these strings only when reviewing the draft.
            travel = path.name == "pi-travel.yaml" and re.fullmatch(r"[xyzabc]_(min|max|feed)", identifier)
            baud = path.name == "controller-profile.yaml" and identifier == "profile_baud"
            if not (travel or baud):
                continue
            mode = "numeric_text"
            if node.get("text_align") != "center" or node.get("style", {}).get("text_role") != "section":
                error = "Expected a prominent centred numeric draft"
        elif kind not in ("number_input", "value", "axis_jog_steps", "axis_pad", "z_control"):
            continue
        yield dict(source=path.relative_to(ROOT).as_posix(), source_sha256=digest, layout_index=layout_index,
                   control_id=identifier, kind=kind, display=mode, paired_id=pair), error


def audit():
    for folder in ("examples/interface-sets", "examples/shared-screens", "demos", "firmware/content"):
        for path in sorted((ROOT / folder).rglob("*.y*ml")):
            if path.is_symlink() or classify(path.relative_to(ROOT).as_posix()) not in ("operator", "demo"):
                continue
            raw = path.read_bytes()
            if not re.search(rb"""number_input|text_input|step-sign|slider|square-rounded|axis_jog_steps|axis_pad|z_control|kind["']?\s*:\s*["']?value\b|[ )][+-]\s*\(?-?\d""", raw):
                continue
            doc = yaml.load(raw, Loader=ScreenLoader)
            if not isinstance(doc, dict) or not doc.get("root") or ALIAS in doc.get("extensions", {}):
                continue
            digest = hashlib.sha256(raw).hexdigest()
            for index, variant in enumerate([doc, *doc.get("variants", [])]):
                yield from check_layout(digest, path, index, variant.get("root"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="Optional per-control CSV")
    args = parser.parse_args()
    rows = []
    errors = 0
    for row, issue in audit():
        rows.append(row)
        if issue:
            errors += 1
            print(json.dumps(dict(type="error", message=issue, **row)))
    if not rows:
        raise SystemExit("No numeric controls found")
    if args.output:
        with args.output.open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=rows[0].keys())
            writer.writeheader()
            writer.writerows(rows)
    print(json.dumps(dict(type="summary", errors=errors, controls=Counter(r["display"] for r in rows),
                          sources=len({r["source"] for r in rows}), output=str(args.output) if args.output else None)))
    raise SystemExit(bool(errors))
