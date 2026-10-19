#!/usr/bin/env python3
"""Stage the SD-card content tree the firmware reads (nothing of this is linked into the flash image).

Layout written under --out:
  interfaces/demo/                 <- demos/3d-printer (package.yaml + exactly its listed files)
  interfaces/<family>/             <- examples/interface-sets/<family> (same rule)
  shared/<library>/<geometry>/     <- examples/shared-screens (one physical copy)
  data/fonts/montserrat-<N>.bin    <- generate_sd_fonts.py output (--fonts)
Every package is checked against its package.yaml (byte length and sha256) before copying.
"""
import argparse, hashlib, json, shutil, sys
from pathlib import Path
import yaml

ROOT = Path(__file__).resolve().parents[2]


def portable_key(value):
    """Match the runtime inventory ASCII folding, independent of host filesystem."""
    return value.translate(str.maketrans("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz"))


def safe_member(root, path):
    """Resolve a portable inventory path without traversal or filesystem links."""
    if (not isinstance(path, str) or not path or path.startswith('/')
            or any(char in path for char in '\\:?#')
            or any(ord(char) < 32 or ord(char) == 127 for char in path)
            or any(0xD800 <= ord(char) <= 0xDFFF for char in path)
            or len(path.encode('utf-8')) > 1024
            or any(part in ('', '.', '..') for part in path.split('/'))):
        raise ValueError(f'Invalid content path: {path!r}')
    member = root
    for part in path.split('/'):
        if member.is_dir():
            for child in member.iterdir():
                if portable_key(child.name) == portable_key(part) and child.name != part:
                    raise ValueError(f'Case collision in content path: {path}')
        member = member / part
        if member.is_symlink():
            raise ValueError(f'Symlink in content path: {path}')
    if not member.resolve().is_relative_to(root.resolve()):
        raise ValueError(f'Content path escapes root: {path}')
    return member


def stage_package(source, target, *, shared_source=None, shared_target=None):
    """Validate all bytes before staging local files and hash-pinned shared members."""
    manifest_bytes = safe_member(source, "package.yaml").read_bytes()
    manifest = yaml.safe_load(manifest_bytes)
    seen_paths = {'package.yaml'}
    directory_paths = set()
    seen_components = {}
    for entry in manifest["files"]:
        path = entry['path']
        safe_member(source, path)
        key = portable_key(path)
        parent_paths = {'/'.join(key.split('/')[:depth]) for depth in range(1, len(key.split('/')))}
        if key in seen_paths or key in directory_paths or seen_paths.intersection(parent_paths):
            raise ValueError(f'Content path collision (duplicate, case or file/directory): {path}')
        seen_paths.add(key)
        directory_paths.update(parent_paths)
        components = path.split('/')
        for depth in range(1, len(components) + 1):
            prefix = '/'.join(components[:depth])
            folded = portable_key(prefix)
            if folded in seen_components and seen_components[folded] != prefix:
                raise ValueError(f'Case collision in content path: {path}')
            seen_components[folded] = prefix
    members = []
    total = 0
    for entry in manifest['files']:
        path = entry['path']
        shared = path.startswith('shared/')
        if shared and (shared_source is None or shared_target is None):
            raise ValueError(f'Shared content roots required for {path}')
        relative = path[len('shared/'):] if shared else path
        origin = safe_member(shared_source if shared else source, relative)
        destination = safe_member(shared_target if shared else target, relative)
        data = origin.read_bytes()
        if len(data) != entry["byte_length"] or hashlib.sha256(data).hexdigest() != entry["sha256"]:
            raise ValueError(f"{origin} does not match package.yaml")
        if destination.exists() and destination.read_bytes() != data:
            raise ValueError(f'Conflicting shared content at {destination}')
        members.append((destination, data))
        total += len(data)
    target.mkdir(parents=True)
    for destination, data in members:
        destination.parent.mkdir(parents=True, exist_ok=True)
        if not destination.exists():
            destination.write_bytes(data)
    # Publish only the manifest snapshot whose dependencies were validated and written.
    (target / "package.yaml").write_bytes(manifest_bytes)
    return manifest["package_id"], len(manifest["files"]) + 1, total


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="new, empty staging folder")
    parser.add_argument("--fonts", type=Path, required=True, help="folder with montserrat-<N>.bin")
    args = parser.parse_args()
    if args.out.exists() and any(args.out.iterdir()):
        sys.exit("--out must be empty")
    sources = {"demo": ROOT / "demos/3d-printer"}
    for folder in sorted((ROOT / "examples/interface-sets").iterdir()):
        if (folder / "package.yaml").is_file():
            sources[folder.name] = folder
    for name, source in sources.items():
        try:
            package_id, files, size = stage_package(
                source, args.out / "interfaces" / name,
                shared_source=ROOT / 'examples/shared-screens', shared_target=args.out / 'shared')
        except (ValueError, OSError) as error:
            sys.exit(str(error))
        print(json.dumps({"type": "artifact", "interface": name, "package_id": package_id, "files": files, "bytes": size}))
    fonts = args.out / "data/fonts"
    fonts.mkdir(parents=True)
    for font in sorted(args.fonts.glob("montserrat-*.bin")):
        shutil.copy2(font, fonts / font.name)
    print(json.dumps({"type": "summary", "interfaces": len(sources), "fonts": len(list(fonts.iterdir()))}))


if __name__ == "__main__":
    main()
