#!/usr/bin/env python3
"""Stage the SD-card content tree the firmware reads (nothing of this is linked into the flash image).

Layout written under --out (plan section 3.1):
  data/screens/src/demo/                 <- demos/3d-printer
  data/screens/src/<family>/             <- examples/interface-sets/<family>
  data/screens/src/shared/               <- examples/shared-screens (one physical copy of the shared library)
  data/screens/compiled/<target>/...     <- SCPK packs of every source YAML for every board target, plus
                                            compiled/FORMAT (tools/screens-compile.ts; needs bun; --no-packs omits)
  data/fonts/montserrat-<N>.bin          <- generate_sd_fonts.py output (--fonts)
  i18n/<name>.yaml                       <- examples/i18n (language catalogues)
  data/system/                           <- repository data/system/ when present (device compiler files)
config.yaml is not staged: the device keeps its own.

Each repository folder is copied whole according to the content rule of
content_tree.py: every regular file except dot-names, the directories source/,
tests/ and __pycache__/, and *.py, *.pyc and *.md files (generators, their tests,
README notes). Symbolic links, special files, invalid FAT names and ASCII case
collisions are errors. package.yaml is metadata only (plan U9): it lists no files
and carries no hashes, so a package.yaml with a `files` key is rejected here;
interface.yaml must exist and its id must equal the card folder name.

Other modes: --compare-card (read-only comparison of a staged tree with a card)
and --publish-fonts CARD (add missing validated fonts without replacing files).
"""
import argparse, ctypes, hashlib, json, os, secrets, shutil, stat, struct, subprocess, sys
from pathlib import Path
import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
import content_tree  # noqa: E402
from content_tree import (ROOT, SHARED_FOLDER, SHARED_LIBRARY, content_files, interface_sources,  # noqa: E402
                          inspect_member, portable_key, read_content_members, reject_local_shared, safe_member)

REQUIRED_FONT_SIZES = (12, 14, 16, 18, 20, 22, 24, 28, 32)
METADATA_LIMIT = 262144
SCREEN_COMPILER = Path(__file__).resolve().parents[2] / 'tools/screens-compile.ts'
SYSTEM_FOLDER = 'data/system'


def file_digest(path):
    digest = hashlib.sha256()
    with path.open('rb') as source:
        while chunk := source.read(64 * 1024):
            digest.update(chunk)
    return digest.hexdigest()


def iter_card_comparison(staged, card, prefix=None):
    """Compare staged files to a card without writing either tree.

    The result is a point-in-time comparison, not permission to replace files
    or a guarantee that either tree remains unchanged after inspection.
    """
    for root in (staged, card):
        if root.is_symlink() or not root.is_dir():
            raise ValueError(f'Expected an existing non-symlink directory: {root}')
    staged_root, card_root = staged.resolve(), card.resolve()
    if staged_root.is_relative_to(card_root) or card_root.is_relative_to(staged_root):
        raise ValueError('Staged tree and card must be separate directories')
    scope = staged if prefix is None else safe_member(staged, prefix)
    if not scope.exists():
        raise ValueError(f'Staged comparison scope does not exist: {prefix}')
    if not scope.is_file() and not scope.is_dir():
        raise ValueError(f'Unsupported staged comparison scope: {scope}')
    # Sorted siblings keep Path ordering without materializing the full tree.
    # Recheck each path as it is consumed, including after a caller resumes.
    pending = [scope] if scope.is_file() else sorted(scope.iterdir(), reverse=True)
    listings = {}
    while pending:
        source = pending.pop()
        relative = source.relative_to(staged).as_posix()
        _, info = inspect_member(staged, relative, listings=listings)
        if info is None:
            raise FileNotFoundError(f'Staged member disappeared: {source}')
        if stat.S_ISDIR(info.st_mode):
            pending.extend(sorted(source.iterdir(), reverse=True))
            continue
        if not stat.S_ISREG(info.st_mode):
            raise ValueError(f'Unsupported staged entry: {source}')
        destination, target = inspect_member(card, relative, listings=listings)
        source_hash = file_digest(source)
        if target is None:
            status, card_hash = 'missing', None
        elif not stat.S_ISREG(target.st_mode):
            status, card_hash = 'conflict', None
        else:
            card_hash = file_digest(destination)
            status = 'identical' if source_hash == card_hash else 'conflict'
        yield {'path': relative, 'status': status,
               'staged_sha256': source_hash, 'card_sha256': card_hash}


def plan_card_update(staged, card):
    """Return a complete comparison, or raise if any entry cannot be checked."""
    return list(iter_card_comparison(staged, card))


def read_metadata(folder, name, limit=METADATA_LIMIT):
    """Read one small YAML mapping without following links."""
    path = safe_member(folder, name)
    if not path.is_file():
        raise ValueError(f'Missing {name} in {folder}')
    with path.open('rb') as source:
        data = source.read(limit + 1)
    if len(data) > limit:
        raise ValueError(f'{name} exceeds {limit} bytes in {folder}')
    document = yaml.safe_load(data)
    if not isinstance(document, dict):
        raise ValueError(f'{name} must be a mapping in {folder}')
    return document


def stage_folder(source, target):
    """Copy the content files of source into a new target folder; returns (files, bytes)."""
    return _stage_members(source, target, content_files(source))


def _stage_members(source, target, files):
    """Read the validated inventory before creating any destination files."""
    members = read_content_members(source, files)
    target.mkdir(parents=True)  # Exclusive: never merge into an existing folder.
    for relative, data in members:
        destination = target / relative
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open('xb') as output:
            output.write(data)
    return len(members), sum(len(data) for _, data in members)


def stage_package(source, target):
    """Validate one interface folder, then stage it as target; returns (package_id, files, bytes)."""
    manifest = read_metadata(source, 'package.yaml')
    if 'files' in manifest:
        raise ValueError(f'{source}/package.yaml lists files; package.yaml is metadata only (plan U9)')
    package_id = manifest.get('package_id')
    entry = manifest.get('entry_screen')
    if not isinstance(package_id, str) or not package_id or not isinstance(entry, str):
        raise ValueError(f'{source}/package.yaml needs package_id and entry_screen')
    metadata = read_metadata(source, 'interface.yaml')
    if metadata.get('id') != target.name:
        raise ValueError(f'{source}/interface.yaml id {metadata.get("id")!r} must equal folder name {target.name!r}')
    files = content_files(source)
    reject_local_shared(source, files)
    for name in [entry] + ([manifest['theme']] if isinstance(manifest.get('theme'), str) else []):
        if name not in files:
            raise ValueError(f'{source}/package.yaml names a missing file: {name}')
    count, total = _stage_members(source, target, files)
    return package_id, count, total


def validate_font_tables(path, expected_size):
    """Check the generated binary format before publishing a staged card."""
    with path.open('rb') as source:
        data = source.read(256 * 1024 + 1)
    if len(data) > 256 * 1024:
        raise ValueError(f'Font too large: {path.name}')
    offset = 0
    tables = {}
    for label in (b'head', b'cmap', b'loca', b'glyf', b'kern'):
        if len(data) - offset < 8:
            raise ValueError(f'Truncated font: {path.name}')
        length, actual = struct.unpack_from('<I4s', data, offset)
        if actual != label or length < 8 or length > len(data) - offset:
            raise ValueError(f'Invalid font table: {path.name}')
        tables[label] = (offset, length)
        if label == b'head':
            if length != 48 or struct.unpack_from('<H', data, offset + 14)[0] != expected_size:
                raise ValueError(f'Invalid font header: {path.name}')
        offset += length
    if offset != len(data):
        raise ValueError(f'Trailing font data: {path.name}')
    def invalid():
        raise ValueError(f'Invalid font structure: {path.name}')

    u16 = lambda at: struct.unpack_from('<H', data, at)[0]
    u32 = lambda at: struct.unpack_from('<I', data, at)[0]
    cmap, cmap_len = tables[b'cmap']
    loca, loca_len = tables[b'loca']
    glyf, glyf_len = tables[b'glyf']
    kern, kern_len = tables[b'kern']
    if (u32(8) != 1 or u16(12) != 4 or data[34:43] != bytes((1, 1, 1, 4, 8, 8, 16, 0, 0))
            or cmap_len < 44 or u32(cmap + 8) != 2 or loca_len < 12):
        invalid()
    count = u32(loca + 8)
    if count < 2 or count > 2048 or loca_len != 12 + count * 4 or kern_len < 16:
        invalid()
    if data[kern + 8] != 3 or u16(kern + 12) != count:
        invalid()
    rows, cols = data[kern + 14:kern + 16]
    if not rows or not cols or kern_len != 16 + 2 * count + rows * cols:
        invalid()
    if any(value > rows for value in data[kern + 16:kern + 16 + count]) or any(
            value > cols for value in data[kern + 16 + count:kern + 16 + 2 * count]):
        invalid()
    for i in range(count):
        start = u32(loca + 12 + i * 4)
        end = u32(loca + 16 + i * 4) if i + 1 < count else glyf_len
        if start < 8 or end < start or end > glyf_len or end - start < 6:
            invalid()
        at = glyf + start
        advance = data[at] * 256 + data[at + 1]
        bitmap = (data[at + 4] * data[at + 5] + 1) // 2
        if advance > 4095 or end - start != 6 + bitmap or (i == 0 and (advance or data[at + 2] or data[at + 3] or bitmap)):
            invalid()
    previous_end = 0
    for i in range(2):
        at = cmap + 12 + i * 16
        offset, start, length, first, entries, fmt = struct.unpack_from('<IIHHHB', data, at)
        if not length or start > 0x10ffff or length > 0x110000 - start or (i and start < previous_end):
            invalid()
        previous_end = start + length
        if i == 0:
            if fmt != 2 or entries or first + length > count:
                invalid()
        else:
            if fmt != 1 or not entries or offset < 44 or offset > cmap_len or entries > (cmap_len - offset) // 4:
                invalid()
            previous = -1
            for j in range(entries):
                code = u16(cmap + offset + j * 2)
                glyph = u16(cmap + offset + entries * 2 + j * 2)
                if code >= length or code <= previous or first + glyph >= count:
                    invalid()
                previous = code
    return data


def publish_missing_fonts(staged, card):
    """Install missing validated font files, preserving every existing file."""
    for root in (staged, card):
        if root.is_symlink() or not root.is_dir():
            raise ValueError('Staged tree and card must be existing non-symlink directories')
    staged_root, card_root = staged.resolve(), card.resolve()
    if staged_root.is_relative_to(card_root) or card_root.is_relative_to(staged_root):
        raise ValueError('Staged tree and card must be separate directories')
    pending = []
    for size in REQUIRED_FONT_SIZES:
        relative = f'data/fonts/montserrat-{size}.bin'
        source = safe_member(staged, relative)
        data = validate_font_tables(source, size)
        destination = safe_member(card, relative)
        if destination.exists():
            if not destination.is_file() or destination.stat().st_size != len(data):
                raise ValueError(f'Existing font conflicts: {relative}')
            with destination.open('rb') as existing:
                if existing.read(len(data) + 1) != data:
                    raise ValueError(f'Existing font conflicts: {relative}')
        else:
            pending.append((relative, data))
    for relative, data in pending:
        destination = safe_member(card, relative)
        destination.parent.mkdir(parents=True, exist_ok=True)
        temporary = safe_member(card, 'data/fonts/.sc-font-' + secrets.token_hex(16))
        with temporary.open('xb') as output:
            output.write(data)
            output.flush()
            os.fsync(output.fileno())
        with temporary.open('rb') as installed:
            if installed.read(len(data) + 1) != data:
                raise ValueError(f'Font readback mismatch: {relative}')
        # Linux renameat2 refuses an existing destination atomically, unlike
        # rename(). Unsupported filesystems fail closed with the temp retained.
        try:
            rename = ctypes.CDLL(None, use_errno=True).renameat2
        except AttributeError as error:
            raise OSError('Atomic no-replace rename is unavailable') from error
        rename.argtypes = (ctypes.c_int, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_uint)
        rename.restype = ctypes.c_int
        if rename(-100, os.fsencode(temporary), -100, os.fsencode(destination), 1) != 0:
            code = ctypes.get_errno()
            raise OSError(code, os.strerror(code), str(destination))
    return len(pending)


def compile_packs(screens):
    """Compile every staged source for all board targets; returns the compiler's summary, raising with its errors."""
    bun = shutil.which('bun') or str(Path.home() / '.bun/bin/bun')
    command = [bun, str(SCREEN_COMPILER), '--src', str(screens), '--out', str(screens), '--all-board-targets', '--jsonl']
    result = subprocess.run(command, capture_output=True, text=True)
    lines = result.stdout.splitlines()
    if result.returncode != 0:
        errors = [line for line in lines if '"type":"error"' in line]
        raise ValueError('\n'.join(errors[:40] + [result.stderr.strip()[-2000:],
                                                   f'Screen compilation failed (exit {result.returncode})']).strip())
    return json.loads(lines[-1])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", type=Path, required=True, help="new empty staging folder, or existing staged folder for comparison/font publication")
    parser.add_argument("--fonts", type=Path, help="folder with montserrat-<N>.bin")
    parser.add_argument("--emulate-interfaces", nargs="+", metavar="FOLDER",
                        help="stage only these emulator interfaces and the shared library (requires --no-packs)")
    parser.add_argument("--no-packs", action="store_true",
                        help="stage source YAML only; the device compiles each screen when it is first opened")
    parser.add_argument("--compare-card", type=Path, help="read-only comparison of an existing staged --out tree with this card root")
    parser.add_argument("--compare-prefix", help="compare only this staged relative file or directory (e.g. data/screens/src/printer)")
    parser.add_argument("--publish-fonts", type=Path, metavar="CARD", help="add missing staged fonts to this card root without replacing existing files")
    args = parser.parse_args()
    if args.emulate_interfaces and (not args.no_packs or args.compare_card or args.publish_fonts):
        parser.error('--emulate-interfaces requires source-only staging with --no-packs')
    if args.publish_fonts is not None:
        if args.fonts is not None or args.compare_card is not None or args.compare_prefix is not None:
            parser.error('--publish-fonts excludes staging and comparison options')
        try:
            count = publish_missing_fonts(args.out, args.publish_fonts)
        except (OSError, ValueError) as error:
            sys.exit(str(error))
        print(json.dumps({'type': 'result', 'fonts_written': count}))
        return
    if args.compare_card is not None:
        if args.fonts is not None:
            parser.error('--fonts is not used for a card comparison')
        counts = {status: 0 for status in ('missing', 'identical', 'conflict')}
        try:
            for item in iter_card_comparison(args.out, args.compare_card, args.compare_prefix):
                counts[item['status']] += 1
                print(json.dumps({'type': 'comparison', **item}), flush=True)
        except (OSError, ValueError) as error:
            sys.exit(str(error))
        print(json.dumps({'type': 'summary', 'scope': args.compare_prefix or '.', **counts}))
        return
    if args.compare_prefix is not None:
        parser.error('--compare-prefix requires --compare-card')
    if args.fonts is None:
        parser.error('--fonts is required when staging')
    if args.out.is_symlink():
        sys.exit("--out must not be a symbolic link")
    if args.out.exists() and any(args.out.iterdir()):
        sys.exit("--out must be empty")
    # Reject an incomplete font set before staging any interface.
    font_files = [args.fonts / f'montserrat-{size}.bin' for size in REQUIRED_FONT_SIZES]
    missing_fonts = [font.name for font in font_files
                     if font.is_symlink() or not font.is_file() or font.stat().st_size == 0]
    if missing_fonts:
        sys.exit('Missing or empty SD fonts: ' + ', '.join(missing_fonts))
    try:
        validated_fonts = [validate_font_tables(font, size)
                           for size, font in zip(REQUIRED_FONT_SIZES, font_files)]
        sources = interface_sources(ROOT)
        if args.emulate_interfaces:
            selected = set(args.emulate_interfaces)
            unknown = selected.difference(sources, {SHARED_FOLDER})
            if unknown:
                raise ValueError(f'Unknown emulated interfaces: {sorted(unknown)}')
            sources = {name: folder for name, folder in sources.items() if name in selected}
    except (ValueError, OSError) as error:
        sys.exit(str(error))
    screens = args.out / 'data/screens/src'
    for name, source in sources.items():
        try:
            package_id, files, size = stage_package(source, screens / name)
        except (ValueError, OSError, yaml.YAMLError) as error:
            sys.exit(str(error))
        print(json.dumps({"type": "artifact", "interface": name, "package_id": package_id, "files": files, "bytes": size}))
    try:
        files, size = stage_folder(ROOT / SHARED_LIBRARY.relative_to(content_tree.ROOT), screens / SHARED_FOLDER)
    except (ValueError, OSError) as error:
        sys.exit(str(error))
    print(json.dumps({"type": "artifact", "library": SHARED_FOLDER, "files": files, "bytes": size}))
    # Language catalogues (test data today); the card's i18n/selected file names the one in use.
    (args.out / "i18n").mkdir()
    for catalogue in sorted((ROOT / "examples/i18n").glob("*.test.yaml")):
        (args.out / "i18n" / catalogue.name.replace(".test", "")).write_bytes(catalogue.read_bytes())
    fonts = args.out / "data/fonts"
    fonts.mkdir(parents=True)
    for font, data in zip(font_files, validated_fonts):
        (fonts / font.name).write_bytes(data)
    system = content_tree.ROOT / SYSTEM_FOLDER
    if system.is_dir():
        try:
            files, size = stage_folder(system, args.out / SYSTEM_FOLDER)
        except (ValueError, OSError) as error:
            sys.exit(str(error))
        print(json.dumps({"type": "artifact", "system": SYSTEM_FOLDER, "files": files, "bytes": size}))
    if not args.no_packs:
        # After stage_folder: pack stamps are the staged files' size and modification time.
        try:
            summary = compile_packs(args.out / 'data/screens')
        except (OSError, ValueError, IndexError) as error:
            sys.exit(str(error))
        print(json.dumps({"type": "artifact", "packs": summary["compiled"], "path": str(args.out / 'data/screens/compiled')}))
    print(json.dumps({"type": "summary", "interfaces": len(sources), "fonts": len(list(fonts.iterdir()))}))


if __name__ == "__main__":
    main()
