#!/usr/bin/env python3
"""Restore checksum-verified SDK parser source before a standalone host suite."""
import fcntl
import os
from pathlib import Path
from target_job import prepare_sdk


def main():
    if not os.environ.get("NI_BUILD_REMOTE_JOB") or Path("/etc/hostname").read_text().strip() != "ubuntu-vm":
        raise SystemExit("SDK preparation requires a ni-build remote job on ni-vm")
    cache = Path("/data/smoothie-control-esp32-validation-deps-20261013")
    cache.mkdir(exist_ok=True)
    (cache / ".scratch-reaper").touch()
    # Share target-job ownership: never race an extraction or cache consumer.
    with (cache / "dependencies.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        sdk = prepare_sdk(cache / "dependencies")
        parser = sdk / "components/http_parser/http_parser.c"
        if not parser.is_file():
            raise RuntimeError("Pinned SDK does not contain its expected HTTP parser")


if __name__ == "__main__":
    main()
