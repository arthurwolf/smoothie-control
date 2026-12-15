#!/usr/bin/env python3
"""Fold changelog.d fragments into the root changelog at release time."""

import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATEGORIES = ("Added", "Changed", "Deprecated", "Removed", "Fixed", "Security")
UNRELEASED = "## [Unreleased]"


def parse_fragment(path: Path, text: str) -> dict[str, list[str]]:
    entries: dict[str, list[str]] = {}
    category = None
    for number, line in enumerate(text.splitlines(), 1):
        if not line.strip():
            continue
        if line.startswith("### ") and line[4:].strip() in CATEGORIES:
            category = line[4:].strip()
            entries.setdefault(category, [])
        elif category and line.startswith("- ") and line[2:].strip():
            entries[category].append(line)
        elif category and entries[category] and line.startswith(("  ", "\t")):
            entries[category][-1] += "\n" + line
        else:
            raise ValueError(f"{path}:{number}: expected a category or bullet")
    if not entries or not all(entries.values()):
        raise ValueError(f"{path}: each fragment needs a category and each category needs a bullet")
    return entries


def compile_changelog(root: Path, check: bool) -> int:
    changelog = root / "CHANGELOG.md"
    original = changelog.read_text(encoding="utf-8")
    headings = list(re.finditer(f"^{re.escape(UNRELEASED)}$", original, re.MULTILINE))
    if len(headings) != 1:
        raise ValueError(f"Expected one {UNRELEASED} heading in {changelog}")

    fragments = {}
    merged = {category: [] for category in CATEGORIES}
    for path in sorted((root / "changelog.d").iterdir()):
        if path.suffix != ".md" or path.name == "README.md":
            continue
        fragments[path] = path.read_text(encoding="utf-8")
        for category, bullets in parse_fragment(path, fragments[path]).items():
            merged[category].extend(bullets)

    sections = [
        f"### {category}\n" + "\n".join(bullets)
        for category, bullets in merged.items() if bullets
    ]
    block = "\n\n".join(sections).replace("](../", "](")
    if check or not fragments:
        return len(fragments)

    if changelog.read_text(encoding="utf-8") != original or any(
        path.read_text(encoding="utf-8") != text for path, text in fragments.items()
    ):
        raise ValueError("Changelog changed during compilation. Run again.")
    position = headings[0].end()
    changelog.write_text(original[:position] + "\n\n" + block + original[position:], encoding="utf-8")
    for path, text in fragments.items():
        if path.read_text(encoding="utf-8") != text:
            raise ValueError(f"Changed during compilation. Review {path} before retrying.")
        path.unlink()
    return len(fragments)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="validate without writing")
    args = parser.parse_args()
    try:
        count = compile_changelog(ROOT, args.check)
    except (ValueError, OSError) as error:
        parser.exit(1, f"{error}\n")
    print(f"{count} fragments {'validated' if args.check else 'folded'}")
