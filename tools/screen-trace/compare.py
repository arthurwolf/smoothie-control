#!/usr/bin/env python3
"""Compare two trace files from trace.ts. Usage: compare.py BEFORE.json AFTER.json [--list N]"""
import json, sys, collections
a = json.load(open(sys.argv[1]))["cases"]; b = json.load(open(sys.argv[2]))["cases"]
HK = "hash_nr" if "--ignore-reasons" in sys.argv else "hash"
# Size-named sets keep only their own range (small: not the workspace preset; large: only the workspace preset); compare just that range.
LARGE = {"workspace-1024x600", "wide-800x480", "mid-600x450"}
def in_scope(key):
    set_name, preset = key.split("/")[0], key.split("@")[1]
    return preset in LARGE if set_name == "universal-large" else preset not in LARGE if set_name == "universal-small" else True
if "--scoped" in sys.argv:
    a = {k: v for k, v in a.items() if in_scope(k)}; b = {k: v for k, v in b.items() if in_scope(k)}
same = [k for k in a if k in b and a[k][HK] == b[k][HK]]
diff = [k for k in a if k in b and a[k][HK] != b[k][HK]]
missing = [k for k in a if k not in b]; added = [k for k in b if k not in a]
by = collections.Counter((k.split("/")[0], k.split("@")[-1]) for k in diff)
screens = sorted({k.split("@")[0] for k in diff})
print(json.dumps({"type": "summary", "identical": len(same), "different": len(diff), "missing": len(missing), "added": len(added), "different_screens": len(screens),
                  "by_set_state": {f"{s}/{st}": n for (s, st), n in sorted(by.items())}}))
n = int(sys.argv[sys.argv.index("--list") + 1]) if "--list" in sys.argv else 0
for k in diff[:n]: print(k, a[k]["nodes"], "->", b[k]["nodes"])
