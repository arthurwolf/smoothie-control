import collections
import hashlib
import json
import pathlib
import struct
import sys

root = pathlib.Path(__file__).resolve().parent

def read(path):
    return json.loads((root / path).read_text())

def check_item(item, expected_id):
    assert set(item) == {"id", "problems", "improvements"}, item
    assert item["id"] == expected_id, item
    for key, fields in (("problems", {"location", "evidence", "impact"}), ("improvements", {"location", "change", "benefit"})):
        entries = item[key]
        assert isinstance(entries, list) and len(entries) <= 3, (key, entries)
        for entry in entries:
            assert set(entry) == fields and all(isinstance(v, str) and v.strip() for v in entry.values()), entry
            if key == "problems":
                assert entry["impact"] in {"high", "medium", "low"}, entry

screens = read("screens.json")
expected = [f"{i:02d}" for i in range(1,21)]
assert [row["id"] for row in screens] == expected
assert len({row["family"] for row in screens}) == 11
assert len({row["sha256"] for row in screens}) == 20
for row in screens:
    pixels = (root / row["image"]).read_bytes()
    assert pixels.startswith(b"\x89PNG\r\n\x1a\n")
    assert struct.unpack(">II", pixels[16:24]) == (row["width"], row["height"])
    assert hashlib.sha256(pixels).hexdigest() == row["sha256"]
if "--screens" in sys.argv:
    print(json.dumps({"type":"result", "screens":20, "families":11, "distinct_images":20}))
    sys.exit(0)
reference = {}
for name in ("luna","terra","sol"):
    items = [item for part in (1,2) for item in read(f"results/reference-{name}-part{part}.json")["screens"]]
    assert collections.Counter(row["id"] for row in items) == collections.Counter(expected)
    for item in items:
        check_item(item, item["id"])
    reference[name] = len(items)
gateway = {}
for index, model in enumerate(read("models.json")["models"]):
    counts = collections.Counter()
    for sid in expected:
        row = read(f"results/kilo-{index}-{sid}.json")
        assert row["model"] == model["id"] and row["id"] == sid
        assert row["status"] in {"ok","format_error","unavailable"}
        if row["status"] == "ok":
            check_item(row["result"], sid)
        counts[row["status"]] += 1
    gateway[model["id"]] = counts
print(json.dumps({"type":"result", "screens":20, "reference":reference, "gateway":gateway}, indent=2))
