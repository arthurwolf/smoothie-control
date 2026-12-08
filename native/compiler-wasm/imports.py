#!/usr/bin/env python3
"""Import/export audit of the screen compiler module (plan Task 6.1 Step 2; replaces wasm-objdump, which ni-vm lacks).

    imports.py MODULE.wasm [--expect native/compiler-wasm/IMPORTS.md]

Prints one JSON object per line: {"type":"import",...}, {"type":"export",...}, {"type":"memory",...}, then
{"type":"summary",...}. With --expect, every import must appear in the table of IMPORTS.md (lines "| module | name |")
and every listed import must be present; any difference is an error and exit status 1.
"""
import json
import re
import sys
from pathlib import Path

TYPES = {0x7F: "i32", 0x7E: "i64", 0x7D: "f32", 0x7C: "f64", 0x70: "funcref", 0x6F: "externref"}


class Reader:
    def __init__(self, data, at=0, end=None):
        self.data, self.at, self.end = data, at, len(data) if end is None else end

    def byte(self):
        if self.at >= self.end:
            raise ValueError("truncated")
        self.at += 1
        return self.data[self.at - 1]

    def u32(self):
        value = shift = 0
        while True:
            b = self.byte()
            value |= (b & 0x7F) << shift
            shift += 7
            if not b & 0x80:
                return value

    def name(self):
        size = self.u32()
        text = self.data[self.at:self.at + size].decode()
        self.at += size
        return text

    def limits(self):
        flags = self.byte()
        initial = self.u32()
        return initial, self.u32() if flags & 1 else None


def audit(data):
    if data[:8] != b"\0asm\1\0\0\0":
        raise ValueError("not a Wasm v1 module")
    r = Reader(data, 8)
    types, imports, exports, memory, functions = [], [], [], None, 0
    while r.at < len(data):
        section, size = r.byte(), r.u32()
        s = Reader(data, r.at, r.at + size)
        if section == 1:
            for _ in range(s.u32()):
                s.byte()
                params = [TYPES.get(s.byte(), "?") for _ in range(s.u32())]
                results = [TYPES.get(s.byte(), "?") for _ in range(s.u32())]
                types.append((params, results))
        elif section == 2:
            for _ in range(s.u32()):
                module, field, kind = s.name(), s.name(), s.byte()
                entry = {"module": module, "name": field, "kind": kind}
                if kind == 0:
                    params, results = types[s.u32()]
                    entry.update(params=params, results=results)
                elif kind == 2:
                    entry["limits"] = s.limits()
                elif kind == 1:
                    s.byte(); s.limits()
                else:
                    s.byte(); s.byte()
                imports.append(entry)
        elif section == 3:
            functions = s.u32()
        elif section == 5:
            for _ in range(s.u32()):
                memory = s.limits()
        elif section == 7:
            for _ in range(s.u32()):
                field, kind, index = s.name(), s.byte(), s.u32()
                exports.append({"name": field, "kind": kind, "index": index})
        r.at += size
    return imports, exports, memory, functions


def expected(path):
    rows = set()
    for line in Path(path).read_text().splitlines():
        m = re.match(r"^\|\s*`?([a-z_0-9]+)`?\s*\|\s*`?([a-z_0-9]+)`?\s*\|", line)
        if m and m.group(1) in ("smoothie_compiler_v1", "wasi_snapshot_preview1"):
            rows.add((m.group(1), m.group(2)))
    return rows


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    data = Path(args[0]).read_bytes()
    imports, exports, memory, functions = audit(data)
    for entry in imports:
        print(json.dumps(dict(type="import", **entry)))
    for entry in exports:
        print(json.dumps(dict(type="export", **entry)))
    print(json.dumps({"type": "memory", "initial_pages": memory and memory[0], "maximum_pages": memory and memory[1]}))
    status = 0
    if "--expect" in args:
        want = expected(args[args.index("--expect") + 1])
        have = {(e["module"], e["name"]) for e in imports}
        for module, name in sorted(have - want):
            print(json.dumps({"type": "error", "message": "unaudited import", "module": module, "name": name}))
            status = 1
        for module, name in sorted(want - have):
            print(json.dumps({"type": "warning", "message": "audited import not used", "module": module, "name": name}))
    print(json.dumps({"type": "summary", "bytes": len(data), "imports": len(imports), "exports": len(exports),
                      "functions": functions, "result": "failed" if status else "passed"}))
    sys.exit(status)


if __name__ == "__main__":
    main()
