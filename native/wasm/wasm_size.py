#!/usr/bin/env python3
"""Report the browser engine's WebAssembly size and its largest functions.

Usage: wasm_size.py ENGINE.wasm ENGINE.mjs. ENGINE.wasm is the size link built with --profiling-funcs; the
reported sizes exclude its `name` section, so they equal the shipped binary. Prints one JSON result line and
one JSON line per top function.
"""
import gzip, json, os, re, sys
from collections import Counter


def leb(data, i):
    value = shift = 0
    while True:
        byte = data[i]; i += 1
        value |= (byte & 0x7F) << shift; shift += 7
        if byte < 0x80: return value, i


def sections(data):
    i = 8
    while i < len(data):
        kind = data[i]; size, j = leb(data, i + 1)
        yield kind, i, j, j + size
        i = j + size


def main():
    wasm = open(sys.argv[1], "rb").read()
    imports = 0; bodies = []; names = {}; name_range = (0, 0)
    for kind, start, body, end in sections(wasm):
        if kind == 2:  # imported functions shift function indices
            count, i = leb(wasm, body)
            for _ in range(count):
                for _ in range(2):
                    n, i = leb(wasm, i); i += n
                k = wasm[i]; i += 1
                if k == 0: _, i = leb(wasm, i); imports += 1
                elif k == 1: i += 1; flags, i = leb(wasm, i); _, i = leb(wasm, i); i = leb(wasm, i)[1] if flags & 1 else i
                elif k == 2: flags, i = leb(wasm, i); _, i = leb(wasm, i); i = leb(wasm, i)[1] if flags & 1 else i
                else: i += 2
        elif kind == 10:
            count, i = leb(wasm, body)
            for _ in range(count):
                size, i = leb(wasm, i); bodies.append(size); i += size
        elif kind == 0:
            n, i = leb(wasm, body)
            if wasm[i:i + n] == b"name":
                name_range = (start, end); i += n
                while i < end:
                    sub = wasm[i]; size, i = leb(wasm, i + 1); stop = i + size
                    if sub == 1:
                        count, i = leb(wasm, i)
                        for _ in range(count):
                            index, i = leb(wasm, i); n, i = leb(wasm, i)
                            names[index] = wasm[i:i + n].decode("utf-8", "replace"); i += n
                    i = stop
    shipped = wasm[:name_range[0]] + wasm[name_range[1]:]
    print(json.dumps({"type": "result", "wasm_bytes": len(shipped), "wasm_gzip_bytes": len(gzip.compress(shipped, 9)),
                      "module_bytes": os.path.getsize(sys.argv[2]), "code_bytes": sum(bodies), "functions": len(bodies)}))
    groups = Counter()
    rows = []
    for index, size in enumerate(bodies):
        name = names.get(index + imports, f"f{index}")
        rows.append((size, name))
        groups[re.sub(r"\(.*", "", name).split("<")[0][:80]] += size
    for size, name in sorted(rows, reverse=True)[:25]:
        print(json.dumps({"type": "function", "bytes": size, "name": name[:160]}))
    for name, size in groups.most_common(25):
        print(json.dumps({"type": "group", "bytes": size, "name": name}))


if __name__ == "__main__":
    main()
