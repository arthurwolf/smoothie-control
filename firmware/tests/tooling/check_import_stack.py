#!/usr/bin/env python3
"""Check selected size-optimized target frames, not the complete worker stack."""

import argparse
import json
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("report", type=Path, help="target platform-stack-usage.txt")
    args = parser.parse_args()
    # Volume::record_import was removed with the revision store (plan Task 1.11); interface
    # imports now land through the ContentFiles write session, whose commit is the bounded frame.
    budgets = {"ContentFiles::commit_session(": 1024}
    found = {name: [] for name in budgets}
    for line in args.report.read_text().splitlines():
        for name in budgets:
            if name in line:
                fields = line.rsplit("\t", 2)
                if len(fields) != 3 or fields[2] != "static" or not fields[1].isdigit():
                    print(json.dumps({"type": "error", "symbol": name, "message": "invalid stack report"}))
                    return 1
                found[name].append(int(fields[1]))
    failed = False
    for name, limit in budgets.items():
        values = found[name]
        passed = len(values) == 1 and values[0] <= limit
        failed |= not passed
        print(json.dumps({"type": "result", "symbol": name, "frame_bytes": values,
                          "limit_bytes": limit, "status": "passed" if passed else "failed"}))
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
