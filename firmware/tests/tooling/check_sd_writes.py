#!/usr/bin/env python3
"""Single-writer guard for SD and interface-flash content.

Plan docs/plan/2026-11-20-compiled-screens-plain-folders.md section 3.3: every durable write under
/sd and /flash goes through ContentFiles (storage/content_files.cpp). This scanner reports any
other firmware source with a write-capable file-system call. Files listed in
sd_write_allowlist.txt are exempt; legacy entries name the plan task that removes them.

Output: JSONL on stdout ({"type": "violation"|"summary", ...}); exit 1 on violations.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

# fopen's mode is the last string literal before the closing parenthesis.
FOPEN = re.compile(r'\bfopen\s*\(.*?,\s*"([^"]*)"\s*\)')
PATTERNS = [
    re.compile(r'\bopen\s*\([^;]*\bO_(WRONLY|RDWR|CREAT|TRUNC)\b'),
    re.compile(r'\bf_(write|unlink|rename|mkdir|chmod|truncate|mkfs)\s*\('),
    re.compile(r'\bsdmmc_write_sectors\s*\('),
]
# Free-function calls; a preceding type name means a declaration (e.g. "Status remove(").
CALL = re.compile(r'(?<![\w.>:])(?:::)?(rename|unlink|remove|mkdir|rmdir|ftruncate)\s*\(')
DECLARATION = re.compile(r'([A-Za-z_][\w:<>,]*[&*]?)\s+$')
KEYWORDS = {"return", "else", "do", "throw", "case", "co_return"}


def writes(code: str) -> bool:
    if any(pattern.search(code) for pattern in PATTERNS):
        return True
    if any(set(mode) & set("wa+") for mode in FOPEN.findall(code)):
        return True
    for match in CALL.finditer(code):
        declared = DECLARATION.search(code[:match.start()])
        if not declared or declared.group(1) in KEYWORDS:
            return True
    return False
SUFFIXES = {".c", ".cc", ".cpp", ".h", ".hpp"}
SKIP_PARTS = {"tests", "managed_components", "build", "target-output", "host-output", "node_modules"}
COMMENT = re.compile(r'//.*$')


def load_allowlist(path: Path) -> set[str]:
    entries = set()
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            entries.add(line)
    return entries


def scan(repo: Path, roots: list[str], allow: set[str]) -> list[dict]:
    found = []
    for root in roots:
        base = repo / root
        if not base.exists():
            continue
        for file in sorted(base.rglob("*")):
            if file.suffix not in SUFFIXES or not file.is_file():
                continue
            relative = file.relative_to(repo).as_posix()
            if SKIP_PARTS.intersection(file.relative_to(repo).parts) or relative in allow:
                continue
            for number, line in enumerate(file.read_text(errors="replace").splitlines(), 1):
                code = COMMENT.sub("", line)
                if writes(code):
                    found.append({"type": "violation", "file": relative, "line": number, "text": line.strip()[:160]})
    return found


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--repo", default=str(Path(__file__).resolve().parents[3]))
    parser.add_argument("--allowlist", default=str(Path(__file__).with_name("sd_write_allowlist.txt")))
    parser.add_argument("--root", action="append", default=None, help="Directory to scan relative to --repo (default: firmware)")
    args = parser.parse_args()
    repo = Path(args.repo)
    violations = scan(repo, args.root or ["firmware"], load_allowlist(Path(args.allowlist)))
    for violation in violations:
        print(json.dumps(violation))
    print(json.dumps({"type": "summary", "violations": len(violations)}))
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
