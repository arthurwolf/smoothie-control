"""Stage one plain interface for the Raspberry Pi Screen storage page."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "firmware/tools"))
from build_sd_content import content_files, file_digest, read_metadata, safe_member, stage_package


def inspect(folder):
    """Match the panel's depth-first, byte-ordered review digest."""
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError("Choose a regular interface directory")
    info = read_metadata(folder, "interface.yaml", limit=4096)
    name = info.get("id")
    if not isinstance(name, str) or not re.fullmatch("[a-z][a-z0-9_-]{0,47}", name) or name == "shared":
        raise ValueError("Invalid interface folder ID")
    package = read_metadata(folder, "package.yaml")
    version = package.get("package_version")
    if not isinstance(version, str) or not version or len(version.encode()) > 128:
        raise ValueError("Check package_version in package.yaml")
    if package.get("frame") is not None:
        raise ValueError("Use a screen-specific frame for this interface")
    required_files = package.get("required_content", [])
    if not isinstance(required_files, list) or not all(isinstance(item, str) for item in required_files):
        raise ValueError("Expected required_content to list file names")
    if package.get("plugins", []) != []:
        raise ValueError("Panel installation accepts interfaces without plugins")
    files = content_files(folder)
    if len(files) > 2048:
        raise ValueError("Interface exceeds the file limit")
    total = 0
    directories = set()
    index = hashlib.sha256()
    for path in sorted(files, key=lambda value: tuple(value.encode().split(b"/"))):
        parts = path.split("/")
        if len(parts) > 13 or len(path.encode()) > 400 or path.lower().endswith(".wasm"):
            raise ValueError(f"Unsupported member {path}")
        for end in range(1, len(parts)):
            directories.add(tuple(parts[:end]))
        if len(directories) + len(files) > 2048:
            raise ValueError("Too many files and folders")
        member = safe_member(folder, path)
        size = member.stat().st_size
        total += size
        if not 0 < size <= 16 << 20 or total > 64 << 20:
            raise ValueError(f"Check file and total size at {path}")
        index.update(path.encode() + b"\0" + file_digest(member).encode("ascii"))
    for required in required_files:
        if not required.startswith("shared/") and required not in files:
            raise ValueError(f"Missing required file {required}")
    return dict(id=name, version=version, files=len(files), bytes=total,
                sha256=index.hexdigest())


def prepare(source, destination):
    before = inspect(source)
    if destination.name != before["id"]:
        raise ValueError("Use the interface ID as the destination folder name")
    if destination.resolve().is_relative_to(source.resolve()):
        raise ValueError("Choose a destination outside the source folder")
    stage_package(source, destination)
    after = inspect(destination)
    if after != before:
        raise ValueError("The staged folder differs from the source. Do not upload it")
    return dict(type="artifact", folder=str(destination), panel_digest=after["sha256"][:12], **after)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path, help="New folder named for the interface ID")
    args = parser.parse_args()
    try:
        print(json.dumps(prepare(args.source, args.destination)))
    except (OSError, ValueError, TypeError, yaml.YAMLError) as error:
        print(json.dumps(dict(type="error", message=str(error))), file=sys.stderr)
        sys.exit(1)
