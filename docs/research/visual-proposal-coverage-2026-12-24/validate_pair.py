"""Validate one static evidence pair. This never decides that a proposal is ready.

Inputs come from a single verified immutable render receipt and an explicit proposal
manifest. Distinct visual, behavioral, and multi-size checks are still required.
"""
from pathlib import Path
import hashlib
from PIL import Image

MATCH = ("case_id", "interface", "requested_route", "resolved_route", "viewport",
         "fixture", "theme", "parameters", "control_scheme", "focused_node")

def validate_pair(before, after, root, expected_before, expected_after, expected=None):
    if not before or not after:
        return ["missing side"]
    errors = []
    root = Path(root).resolve()
    for name, record, sha, mockup in (
        ("before", before, expected_before, False), ("after", after, expected_after, True)):
        if record.get("status") != "captured-unreviewed" or record.get("mockup") != mockup:
            errors.append(name + ": wrong capture status/role")
        if record.get("source_sha256") != sha:
            errors.append(name + ": source hash differs from manifest")
        path = (root / str(record.get("png") or "")).resolve()
        if not path.is_relative_to(root) or not path.is_file():
            errors.append(name + ": missing or outside evidence")
            continue
        if hashlib.sha256(path.read_bytes()).hexdigest() != record.get("png_sha256"):
            errors.append(name + ": image hash mismatch")
        try:
            with Image.open(path) as im:
                im.verify()
            vp = record.get("context", {}).get("viewport", {})
            with Image.open(path) as im:
                if im.size != (vp.get("width"), vp.get("height")):
                    errors.append(name + ": image dimensions mismatch")
        except Exception as exc:
            errors.append(name + ": invalid image " + str(exc))
    if before.get("renderer_revision") != after.get("renderer_revision") or not before.get("renderer_revision"):
        errors.append("renderer mismatch")
    for k in MATCH:
        b, a = before.get("context", {}), after.get("context", {})
        if k not in b or k not in a or b[k] != a[k]:
            errors.append("context mismatch: " + k)
        if expected is not None and k in expected and (b.get(k) != expected[k] or a.get(k) != expected[k]):
            errors.append("manifest mismatch: " + k)
    if before.get("item") != after.get("item"):
        errors.append("requested case mismatch")
    return errors
