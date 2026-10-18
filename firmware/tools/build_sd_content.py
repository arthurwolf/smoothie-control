#!/usr/bin/env python3
"""Stage the SD-card content tree the firmware reads (nothing of this is linked into the flash image).

Layout written under --out:
  interfaces/demo/                 <- demos/3d-printer (package.yaml + exactly its listed files)
  interfaces/<family>/             <- examples/interface-sets/<family> (same rule)
  data/fonts/montserrat-<N>.bin    <- generate_sd_fonts.py output (--fonts)
Every package is checked against its package.yaml (byte length and sha256) before copying.
"""
import argparse, hashlib, json, shutil, sys
from pathlib import Path
import yaml

ROOT = Path(__file__).resolve().parents[2]


def stage_package(source, target):
    manifest = yaml.safe_load((source / "package.yaml").read_text())
    target.mkdir(parents=True)
    shutil.copy2(source / "package.yaml", target / "package.yaml")
    total = 0
    for entry in manifest["files"]:
        data = (source / entry["path"]).read_bytes()
        if len(data) != entry["byte_length"] or hashlib.sha256(data).hexdigest() != entry["sha256"]:
            sys.exit(f"{source}/{entry['path']} does not match package.yaml")
        (target / entry["path"]).parent.mkdir(parents=True, exist_ok=True)
        (target / entry["path"]).write_bytes(data)
        total += len(data)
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
        package_id, files, size = stage_package(source, args.out / "interfaces" / name)
        print(json.dumps({"type": "artifact", "interface": name, "package_id": package_id, "files": files, "bytes": size}))
    fonts = args.out / "data/fonts"
    fonts.mkdir(parents=True)
    for font in sorted(args.fonts.glob("montserrat-*.bin")):
        shutil.copy2(font, fonts / font.name)
    print(json.dumps({"type": "summary", "interfaces": len(sources), "fonts": len(list(fonts.iterdir()))}))


if __name__ == "__main__":
    main()
