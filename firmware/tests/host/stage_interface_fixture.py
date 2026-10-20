#!/usr/bin/env python3
"""Stage actual authored interfaces through the production SD stager for host tests.

No fonts are fabricated: this fixture tests discovery and package admission,
not rendering or physical SD access. The output must be new and empty.
"""
import importlib.util
import json
import sys
import shutil
from pathlib import Path

root = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location("production_sd_stager", root / "firmware/tools/build_sd_content.py")
stager = importlib.util.module_from_spec(spec)
spec.loader.exec_module(stager)
out = Path(sys.argv[1]).resolve()
if len(sys.argv) == 3 and sys.argv[2] == "--cleanup":
    if out.name != "first-party-sd" or out.parent.name != "host-output" or (out / ".host-fixture").read_text() != "actual-first-party-sd-test\n":
        raise SystemExit("Refuse to clean an unowned fixture")
    shutil.rmtree(out)
    print(json.dumps({"type": "summary", "fixture": "actual_first_party_sd", "cleanup": "completed"}))
    raise SystemExit(0)
if out.exists():
    raise SystemExit("Refuse to overwrite an existing fixture")
sources = {"demo": root / "demos/3d-printer"}
sources.update({folder.name: folder for folder in sorted((root / "examples/interface-sets").iterdir()) if (folder / "package.yaml").is_file()})
if len(sources) != 12:
    raise SystemExit(f"Expected demo plus eleven authored families, found {len(sources)}")
for name, source in sources.items():
    package_id, files, size = stager.stage_package(source, out / "interfaces" / name,
        shared_source=root / "examples/shared-screens", shared_target=out / "shared")
    print(json.dumps({"type": "artifact", "fixture": "actual_first_party_sd", "id": name,
        "package_id": package_id, "files": files, "bytes": size}))
(out / ".host-fixture").write_text("actual-first-party-sd-test\n")
print(json.dumps({"type": "summary", "fixture": "actual_first_party_sd", "interfaces": len(sources), "fonts": 0, "rendered": False}))
