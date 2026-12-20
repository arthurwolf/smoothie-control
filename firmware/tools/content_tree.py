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
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
SHARED_FOLDER = 'shared'
SHARED_LIBRARY = ROOT / 'examples/shared-screens'
DEMO_SOURCE = ROOT / 'demos/3d-printer'
FAMILY_ROOT = ROOT / 'examples/interface-sets'
EXCLUDED_DIRECTORIES = frozenset({'source', 'tests', '__pycache__'})
EXCLUDED_SUFFIXES = ('.py', '.pyc', '.md')
MAX_PATH_BYTES = 512
# Folder grammar of the firmware catalogue (revision_name rule: 1-64 of [A-Za-z0-9_-]).
FOLDER_NAME = re.compile(r'[A-Za-z0-9_-]{1,64}')


def portable_key(value):
    """Match the runtime ASCII case folding, independent of the host filesystem."""
    return value.translate(str.maketrans("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz"))


def check_path_text(path):
    """Reject paths the runtime and FAT cannot represent identically."""
    if (not isinstance(path, str) or not path or path.startswith('/')
            or any(char in path for char in '\\:?#*"<>|')
            or any(ord(char) < 32 or ord(char) == 127 for char in path)
            or any(0xD800 <= ord(char) <= 0xDFFF for char in path)
            or len(path.encode('utf-8')) > MAX_PATH_BYTES
            or any(part in ('', '.', '..') or part.endswith((' ', '.')) for part in path.split('/'))):
        raise ValueError(f'Invalid content path: {path!r}')


def safe_member(root, path):
    """Resolve a portable relative path without traversal, links or case aliases."""
    check_path_text(path)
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
    pending = [folder]
    while pending:
        directory = pending.pop()
        for entry in sorted(directory.iterdir()):
            relative = entry.relative_to(folder).as_posix()
            if entry.is_symlink():
                if is_tooling(relative):
                    continue
                raise ValueError(f'Symlink in content folder: {relative}')
            if entry.is_dir():
                if not is_tooling(relative + '/x'):
                    pending.append(entry)
                continue
            if is_tooling(relative):
                continue
            if not entry.is_file():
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


def interface_sources(root=None):
    """Map card folder name -> repository folder for every first-party interface.

    The demo (demos/3d-printer) is staged as "demo"; every directory of
    examples/interface-sets that holds a YAML file is one family. It must hold
    package.yaml; links, the reserved name "shared", invalid folder names and
    case-folded duplicates are errors.
    """
    root = ROOT if root is None else root
    demo = root / 'demos/3d-printer'
    sources = {'demo': demo}
    families = root / 'examples/interface-sets'
    for folder in sorted(families.iterdir()):
        if folder.is_symlink():
            raise ValueError(f'Linked interface directory: {folder}')
        # The screen generator keeps its layout data and Python bytecode beside the families; neither holds a screen.
        if not folder.is_dir() or not any(folder.rglob('*.yaml')):
            continue
        if (not FOLDER_NAME.fullmatch(folder.name) or portable_key(folder.name) == SHARED_FOLDER
                or portable_key(folder.name) in {portable_key(name) for name in sources}):
            raise ValueError(f'Invalid, reserved or duplicate interface folder name: {folder.name}')
        if folder.joinpath('package.yaml').is_symlink() or not folder.joinpath('package.yaml').is_file():
            raise ValueError(f'Interface directory without package manifest: {folder}')
        sources[folder.name] = folder
    return sources


def reject_local_shared(folder, files):
    """An interface may not carry its own shared/ tree: shared/... always names the library."""
    for relative in files:
        if portable_key(relative.split('/')[0]) == SHARED_FOLDER and '/' in relative:
            raise ValueError(f'Interface folder {folder.name} contains a local shared/ tree '
                             f'that would shadow the shared library: {relative}')
