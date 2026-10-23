"""Source-declared optional citation links; never an offline runtime exemption."""
from pathlib import Path, PurePosixPath
from urllib.parse import urlsplit


def _contained_source(ref, docs_root):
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
    if path.parts[:3] != ('research', 'panel-research', 'sources'):
        return None
    docs_root = Path(docs_root).resolve()
    source_root = (docs_root / 'research/panel-research/sources').resolve()
    if not source_root.is_relative_to(docs_root):
        return None
    target = (docs_root / url.path).resolve()
    if (not target.is_relative_to(docs_root)
            or not target.is_relative_to(source_root) or not target.is_file()):
        return None
    return url.path


def local_primary_citations(catalog, docs_root):
    """Derive eligible paths only from canonical source_document.local records."""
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
    return declared


def is_local_primary_citation(tag, key, ref, declared, docs_root):
    """Only an anchor href to a declared, still-existing contained file qualifies."""
    if tag != 'a' or key != 'href':
        return False
    path = _contained_source(ref, docs_root)
    return path is not None and path in declared
