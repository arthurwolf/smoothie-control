"""Source-declared citations and manifest-bound historical images for offline checks."""
import hashlib
from pathlib import Path, PurePosixPath
from urllib.parse import urlsplit


def _contained_file(ref, docs_root, root_parts):
    """Require a literal relative source path and recheck containment/existence."""
    if not isinstance(ref, str) or not ref or '\\' in ref or '%' in ref:
        return None
    try:
        url = urlsplit(ref)
    except ValueError:
        return None
    path = PurePosixPath(url.path)
    if url.scheme or url.netloc or path.is_absolute() or '..' in path.parts:
        return None
    if path.parts[:len(root_parts)] != root_parts:
        return None
    docs_root = Path(docs_root).resolve()
    source_root = docs_root.joinpath(*root_parts).resolve()
    if not source_root.is_relative_to(docs_root):
        return None
    target = (docs_root / url.path).resolve()
    if (not target.is_relative_to(docs_root)
            or not target.is_relative_to(source_root) or not target.is_file()):
        return None
    return url.path


def _contained_source(ref, docs_root):
    return _contained_file(ref, docs_root, ('research', 'panel-research', 'sources'))


def local_primary_citations(catalog, docs_root, *, primary_evidence=()):
    """Use canonical documents plus explicitly supplied source/locator evidence.

    Evidence local paths may be corpus-relative (sources/...), docs-relative
    (research/...) or repository-relative (docs/research/...). They grant only
    anchor citations after the same containment checks, never runtime resources.
    """
    declared = set()
    def visit(node):
        if isinstance(node, dict):
            document = node.get('source_document')
            if isinstance(document, dict):
                local = document.get('local')
                if isinstance(local, str) and local.startswith('sources/'):
                    ref = 'research/panel-research/' + local
                    if _contained_source(ref, docs_root) is not None:
                        declared.add(ref)
            for value in node.values():
                visit(value)
        elif isinstance(node, list):
            for value in node:
                visit(value)
    visit(catalog)
    for evidence in primary_evidence:
        if not isinstance(evidence, dict):
            continue
        if not all(isinstance(evidence.get(key), str) and evidence[key].strip()
                   for key in ('source_id', 'locator', 'local')):
            continue
        local = evidence['local']
        if local.startswith('sources/'):
            ref = 'research/panel-research/' + local
        elif local.startswith('docs/research/panel-research/sources/'):
            ref = local[len('docs/'):]
        elif local.startswith('research/panel-research/sources/'):
            ref = local
        else:
            continue
        if _contained_source(ref, docs_root) is not None:
            declared.add(ref)
    return declared


def is_local_primary_citation(tag, key, ref, declared, docs_root):
    """Only an anchor href to a declared, still-existing contained file qualifies."""
    if tag != 'a' or key != 'href':
        return False
    path = _contained_source(ref, docs_root)
    return path is not None and path in declared


_ORIGINAL_IMAGE_ROOT = ('research', 'panel-research', 'assets')
_CANONICAL_IMAGE_ROOT = ('panel-task-research', 'images')


def _matching_original_image(ref, binding, docs_root):
    original = _contained_file(ref, docs_root, _ORIGINAL_IMAGE_ROOT)
    canonical = _contained_file(binding.get('canonical'), docs_root, _CANONICAL_IMAGE_ROOT)
    if original is None or canonical is None:
        return False
    # Recheck both copies and the manifest binding at use time as well as declaration.
    try:
        original_bytes = (Path(docs_root) / original).read_bytes()
        canonical_bytes = (Path(docs_root) / canonical).read_bytes()
    except OSError:
        return False
    return (original_bytes == canonical_bytes
            and len(canonical_bytes) == binding.get('bytes')
            and hashlib.sha256(canonical_bytes).hexdigest() == binding.get('sha256'))


def local_original_image_bindings(catalog, manifest, docs_root, *, references=None):
    """Bind declared historical image originals to identical manifest-owned copies.

    Optional references bounds hashing to requested HTML paths. No directory-wide
    exception is created; each returned path has a validated catalogue binding.
    """
    requested = None if references is None else {
        path for ref in references
        if (path := _contained_file(ref, docs_root, _ORIGINAL_IMAGE_ROOT)) is not None}
    declared = {}
    for screen in catalog.get('screens', []):
        image = screen.get('image', {})
        original = image.get('original_src')
        if not isinstance(original, str) or not original.startswith('assets/'):
            continue
        ref = 'research/panel-research/' + original
        if requested is not None and ref not in requested:
            continue
        canonical = _contained_file(image.get('src'), docs_root, _CANONICAL_IMAGE_ROOT)
        if canonical is None:
            continue
        entry = manifest.get(canonical[len('panel-task-research/'):])
        if not isinstance(entry, dict):
            continue
        binding = {'canonical': canonical, 'sha256': entry.get('sha256'), 'bytes': entry.get('bytes')}
        if _matching_original_image(ref, binding, docs_root):
            declared[ref] = binding
    return declared


def is_local_original_image(tag, key, ref, declared, docs_root):
    """Permit only displayed images/anchor links to still-matching originals."""
    if (tag, key) not in (('img', 'src'), ('a', 'href')):
        return False
    path = _contained_file(ref, docs_root, _ORIGINAL_IMAGE_ROOT)
    binding = declared.get(path)
    return isinstance(binding, dict) and _matching_original_image(ref, binding, docs_root)
