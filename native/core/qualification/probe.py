#!/usr/bin/env python3
"""One bounded observation for Ilium; no polling loop."""
import json
from pathlib import Path
import sys
out = Path(sys.argv[1])
record = json.loads((out / "progress.json").read_text())
owner = json.loads((out / "owner.json").read_text())
if record["status"] == "running":
    pid = Path("/proc") / str(owner["pid"])
    same_boot = Path("/proc/sys/kernel/random/boot_id").read_text().strip() == owner["boot_id"]
    command = (pid / "cmdline").read_bytes() if pid.exists() else b""
    if not same_boot or b"run_remote.py" not in command:
        record.update(status="error",error="Owned qualification process disappeared without a terminal result",message="Shared runtime qualification process gone without a result")
print(json.dumps(record))
