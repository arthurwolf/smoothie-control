"""Shared rules for first-party SD content folders (standard library only).

An interface is a plain folder (plan section 3.1): on the card it lives at
data/screens/src/<folder>/, and the shared library at data/screens/src/shared/.
Package manifests no longer list or hash their files (plan U9): the folder is the
inventory. This module decides which files of a repository folder are content.

Content rule: every regular file below the folder is content, except
- names starting with "." (hidden files, editor/temporary files; the catalogue
  ignores dot-names as well),
- any directory named "source", "tests" or "__pycache__" (authoring inputs and tooling),
- files ending in ".py", ".pyc" or ".md" (generators, their tests and README notes).
Symbolic links and special files anywhere in the folder are errors, never skipped.

build_sd_content.py, embed_demo.py and audit_sd_links.py all use this rule, so the
staged card, the embedded demo and the link audit see the same file set.
"""
import json
import os
from pathlib import Path
import re
import stat

ROOT = Path(__file__).resolve().parents[2]
SHARED_FOLDER = 'shared'
SHARED_LIBRARY = ROOT / 'examples/shared-screens'
DEMO_SOURCE = ROOT / 'demos/3d-printer'
FAMILY_ROOT = ROOT / 'examples/interface-sets'
EXCLUDED_DIRECTORIES = frozenset({'source', 'tests', '__pycache__'})
EXCLUDED_SUFFIXES = ('.py', '.pyc', '.md')
MAX_PATH_BYTES = 512
_ASCII_FOLD = str.maketrans("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz")
# Folder grammar of the firmware catalogue (revision_name rule: 1-64 of [A-Za-z0-9_-]).
FOLDER_NAME = re.compile(r'[A-Za-z0-9_-]{1,64}')


def portable_key(value):
    """Match the runtime ASCII case folding, independent of the host filesystem."""
    return value.lower() if value.isascii() else value.translate(_ASCII_FOLD)


_INVALID_CHARACTER = re.compile(r'[\\:?#*"<>|\x00-\x1f\x7f\ud800-\udfff]')


def check_path_text(path):
    """Reject paths the runtime and FAT cannot represent identically."""
    if (not isinstance(path, str) or not path or path.startswith('/')
            or _INVALID_CHARACTER.search(path)
            or len(path.encode('utf-8')) > MAX_PATH_BYTES
            or any(part in ('', '.', '..') or part.endswith((' ', '.')) for part in path.split('/'))):
        raise ValueError(f'Invalid content path: {path!r}')


def safe_member(root, path, *, listings=None):
    """Resolve a portable relative path without traversal, links or case aliases."""
    member, _ = inspect_member(root, path, listings=listings)
    if not member.resolve().is_relative_to(root.resolve()):
        raise ValueError(f'Content path escapes root: {path}')
    return member


def read_snapshot(path, expected, *, destination=None):
    """Read only the regular file seen in the inventory, up to its original length."""
    def open_regular(name, flags):
        return os.open(name, flags | getattr(os, 'O_NOFOLLOW', 0) | getattr(os, 'O_NONBLOCK', 0))

    def unchanged(actual):
        return (os.path.samestat(actual, expected) and actual.st_size == expected.st_size
                and actual.st_mtime_ns == expected.st_mtime_ns and actual.st_ctime_ns == expected.st_ctime_ns)

    if not stat.S_ISREG(expected.st_mode):
        raise ValueError(f'Expected a regular content file: {path}')
    with open(path, 'rb', opener=open_regular) as stream:
        if unchanged(os.fstat(stream.fileno())):
            if destination is None:
                data = stream.read(expected.st_size)
                if len(data) == expected.st_size and unchanged(os.fstat(stream.fileno())):
                    return data
            else:
                remaining = expected.st_size
                while remaining:
                    block = stream.read(min(remaining, 64 * 1024))
                    if not block:
                        break
                    if destination.write(block) != len(block):
                        raise OSError(f'short write while copying content: {path}')
                    remaining -= len(block)
                if not remaining and unchanged(os.fstat(stream.fileno())):
                    return
    raise ValueError(f'file changed while reading content: {path}')


def read_content_members(root, paths):
    """Share directory listings only while reading one batch of authored files."""
    listings = {}
    members = []
    for path in paths:
        member, info = inspect_member(root, path, listings=listings)
        if info is None or not stat.S_ISREG(info.st_mode):
            raise ValueError(f'Expected a regular content file: {member}')
        members.append((path, read_snapshot(member, info)))
    return members


def _case_collision(directory, info, part, listings):
    folded = portable_key(part)
    if listings is None:
        return any(name != part and portable_key(name) == folded for name in os.listdir(directory))
    # Reload after a rename, directory replacement or new member.
    stamp = (info.st_dev, info.st_ino, info.st_mtime_ns, info.st_ctime_ns)
    previous, names = listings.get(directory, (None, None))
    if previous != stamp:
        names = {}
        for name in os.listdir(directory):
            key = portable_key(name)
            # One spelling is enough. Multiple spellings conflict with every lookup.
            names[key] = None if key in names else name
        listings[directory] = (stamp, names)
    return names.get(folded, part) != part


def inspect_member(root, path, *, listings):
    """Inspect an existing or missing path for a read-only batch.

    Each component is a validated single name. Check it without following links,
    then reuse that result for the next directory lookup and final file type.
    Only the directory listings may be shared across calls, never file status.
    """
    check_path_text(path)
    member = root
    info = root.lstat()
    if stat.S_ISLNK(info.st_mode):
        raise ValueError(f'Symlink in content root: {root}')
    for part in path.split('/'):
        if not stat.S_ISDIR(info.st_mode):
            raise ValueError(f'Content path parent is not a directory: {member}')
        if _case_collision(member, info, part, listings):
            raise ValueError(f'Case collision in content path: {path}')
        member = member / part
        try:
            info = member.lstat()
        except FileNotFoundError:
            return root / path, None
        if stat.S_ISLNK(info.st_mode):
            raise ValueError(f'Symlink in content path: {path}')
    return member, info


def is_tooling(relative):
    """True for files the content rule excludes (see module docstring)."""
    parts = relative.split('/')
    return (any(part.startswith('.') for part in parts)
            or any(part in EXCLUDED_DIRECTORIES for part in parts[:-1])
            or parts[-1].endswith(EXCLUDED_SUFFIXES))


def content_files(folder):
    """Return the sorted relative paths of every content file below folder.

    Raises ValueError for a linked or missing folder, a symbolic link or special
    file inside it, an invalid path, or two paths that differ only by ASCII case
    (including a file and a directory with the same folded name).
    """
    if folder.is_symlink() or not folder.is_dir():
        raise ValueError(f'Content folder must be an existing non-symlink directory: {folder}')
    found = []
    pending = [(folder, '')]
    while pending:
        directory, prefix = pending.pop()
        with os.scandir(directory) as entries:
            children = sorted(entries, key=lambda entry: entry.name)
        for entry in children:
            relative = prefix + entry.name
            if entry.is_symlink():
                if is_tooling(relative):
                    continue
                raise ValueError(f'Symlink in content folder: {relative}')
            if entry.is_dir(follow_symlinks=False):
                if not is_tooling(relative + '/x'):
                    pending.append((entry.path, relative + '/'))
                continue
            if is_tooling(relative):
                continue
            if not entry.is_file(follow_symlinks=False):
                raise ValueError(f'Unsupported entry in content folder: {relative}')
            check_path_text(relative)
            found.append(relative)
    # Every path prefix must have one spelling per folded key. On a case-sensitive
    # host this also catches a file and a directory whose names differ only by case.
    spelling = {}
    for relative in found:
        parts = relative.split('/')
        for depth in range(1, len(parts) + 1):
            prefix = '/'.join(parts[:depth])
            if spelling.setdefault(portable_key(prefix), prefix) != prefix:
                raise ValueError(f'Case collision in content path: {relative}')
    return sorted(found)


def authoring_only(folder):
    return (folder.name in ('layout-refinements', '__pycache__')
            and not any(p.suffix.lower() in ('.yaml', '.yml') for p in folder.rglob('*')))


def interface_sources(root=None):
    """Map card folder name -> repository folder for every first-party interface.

    The demo (demos/3d-printer) is staged as "demo"; every directory of
    examples/interface-sets except generator data and bytecode is a family. It must hold
    package.yaml; links, the reserved name "shared", invalid folder names and
    case-folded duplicates are errors.
    """
    root = ROOT if root is None else root
    demo = root / 'demos/3d-printer'
    sources = {'demo': demo}
    names = {'demo', SHARED_FOLDER}
    families = root / 'examples/interface-sets'
    for folder in sorted(families.iterdir()):
        if folder.is_symlink():
            raise ValueError(f'Linked interface directory: {folder}')
        if not folder.is_dir():
            continue
        # Only generator folders may lack a manifest. Never silently drop an incomplete family.
        if authoring_only(folder):
            continue
        key = portable_key(folder.name)
        if not FOLDER_NAME.fullmatch(folder.name) or key in names:
            raise ValueError(f'Invalid, reserved or duplicate interface folder name: {folder.name}')
        if folder.joinpath('package.yaml').is_symlink() or not folder.joinpath('package.yaml').is_file():
            raise ValueError(f'Interface directory without package manifest: {folder}')
        sources[folder.name] = folder
        names.add(key)
    return sources


def reject_local_shared(folder, files):
    """An interface may not carry its own shared/ tree: shared/... always names the library."""
    for relative in files:
        if portable_key(relative.split('/')[0]) == SHARED_FOLDER and '/' in relative:
            raise ValueError(f'Interface folder {folder.name} contains a local shared/ tree '
                             f'that would shadow the shared library: {relative}')


def bundled_library(library, documents, required=()):
    """Return the declared first-party library and icons used by any saved variant."""
    names = content_files(library)
    policy_path = library / 'source/library.json'
    if not policy_path.exists():
        # Standalone demos can provide a partial library with no policy of their own.
        defaults = Path(__file__).resolve().parents[2] / 'examples/shared-screens/source/library.json'
        declared = tuple(json.loads(defaults.read_bytes())['declared'])
        return read_content_members(library, [name for name in names
            if not name.startswith(declared) or 'shared/' + name in required])
    policy = json.loads(policy_path.read_bytes())
    common = tuple(policy['common'])
    icons = policy['icons']
    selected = [name for name in names if name.startswith(common) or
                'shared/' + name in required or name == icons + 'LICENSE.txt']
    files = read_content_members(library, selected)
    used = {icons + name + '.png' for name in policy['runtime_icons']}
    for path, data in [*documents, *files]:
        if path.endswith(('.yaml', '.yml')):
            used.update(match.decode() for match in re.findall(rb'shared/(icons/[\w-]+\.png)', data))
    return sorted(files + read_content_members(library, sorted(used.difference(selected))))
