"""Validate narrow purpose-only resolutions without rewriting historical reviews.

Schema version 1 resolves exact uncertain taxonomy-review rows, never other
resolutions. This one-hop graph cannot contain self/cyclic supersession. Evidence
is a retained repository-relative JSON artifact with state-specific PDF pages
or explicit source-code / web-document file digests and inclusive line ranges.
Web documents also require exact state-bound screenshot image digests. A valid digest binds evidence;
it does not establish that its interpretation, usage or runtime was verified.
"""
import hashlib
import json
from collections import Counter, defaultdict
from pathlib import Path


def canonical_sha256(value):
    """Digest a complete JSON object, insensitive only to object-key order."""
    encoded = json.dumps(value, sort_keys=True, separators=(',', ':'), ensure_ascii=False).encode('utf-8')
    return hashlib.sha256(encoded).hexdigest()


def _identity(row):
    return tuple(value if isinstance(value, str) and value.strip() else None
                 for value in (row.get('interface_id'), row.get('screen_id')))


def _nodes(value):
    yield value
    if isinstance(value, dict):
        for child in value.values():
            yield from _nodes(child)
    elif isinstance(value, list):
        for child in value:
            yield from _nodes(child)


def _source_code_errors(project_root, artifact, source, resolution):
    files = source.get('files')
    if not isinstance(files, list) or not files:
        return ['source-code files must be a nonempty array']
    identity = artifact.get('source_identity', {}) if isinstance(artifact, dict) else {}
    identity = identity if isinstance(identity, dict) else {}
    artifact_interface = artifact.get('interface_id', identity.get('interface_id')) if isinstance(artifact, dict) else None
    dataset = identity.get('dataset')
    if artifact_interface is None and isinstance(dataset, str):
        artifact_interface = Path(dataset).stem
    records = [node for node in _nodes(artifact) if isinstance(node, dict)
               and node.get('screen_id') == resolution.get('screen_id')
               and node.get('interface_id', artifact_interface) == resolution.get('interface_id')]
    errors = []
    seen = set()
    for entry in files:
        if not isinstance(entry, dict):
            errors.append('source-code file entry must be an object')
            continue
        relative = entry.get('path')
        if not isinstance(relative, str) or not relative or Path(relative).is_absolute() or '..' in Path(relative).parts:
            errors.append('source-code path must be repository-relative without traversal')
            continue
        path = (project_root / relative).resolve()
        if not path.is_relative_to(project_root):
            errors.append('source-code path escapes repository')
            continue
        if path in seen:
            errors.append('duplicate source-code file path')
        seen.add(path)
        try:
            raw = path.read_bytes()
            text = raw.decode('utf-8')
            if '\x00' in text:
                raise ValueError('binary source')
        except (OSError, UnicodeError, ValueError):
            errors.append('retained source-code file is missing or not UTF-8 text')
            continue
        if hashlib.sha256(raw).hexdigest() != entry.get('sha256'):
            errors.append('retained source-code file digest mismatch')
        ranges = entry.get('line_ranges')
        count = len(text.splitlines())
        if not isinstance(ranges, list) or not ranges or any(
                not isinstance(pair, list) or len(pair) != 2
                or any(type(value) is not int for value in pair)
                or not 1 <= pair[0] <= pair[1] <= count for pair in ranges):
            errors.append('source-code line ranges must be nonempty valid inclusive integer pairs within the file')
            continue
        supported = any(isinstance(evidence, dict)
                        and evidence.get('path') == relative
                        and evidence.get('sha256') == entry.get('sha256')
                        and evidence.get('line_ranges') == ranges
                        for record in records
                        for evidence in (record.get('evidence') if isinstance(record.get('evidence'), list) else []))
        if not supported:
            errors.append('source-code file/digest/ranges not explicitly supported for this state and interface')
    return errors


def _web_document_errors(project_root, artifact, source, resolution):
    """Bind retained HTML and image bytes; no fetching or image interpretation."""
    errors = [error.replace('source-code', 'web-document') for error in
              _source_code_errors(project_root, artifact, source, resolution)]
    files = source.get('files')
    if isinstance(files, list):
        for entry in files:
            if isinstance(entry, dict) and isinstance(entry.get('path'), str):
                if Path(entry['path']).suffix.lower() not in {'.html', '.htm'}:
                    errors.append('web-document file must be retained HTML (.html or .htm)')
    images = source.get('images')
    if not isinstance(images, list) or not images:
        return errors + ['web-document images must be a nonempty array']
    identity = artifact.get('source_identity', {}) if isinstance(artifact, dict) else {}
    identity = identity if isinstance(identity, dict) else {}
    artifact_interface = artifact.get('interface_id', identity.get('interface_id')) if isinstance(artifact, dict) else None
    if artifact_interface is None and isinstance(identity.get('dataset'), str):
        artifact_interface = Path(identity['dataset']).stem
    records = [node for node in _nodes(artifact) if isinstance(node, dict)
               and node.get('screen_id') == resolution.get('screen_id')
               and node.get('interface_id', artifact_interface) == resolution.get('interface_id')]
    seen = set()
    for entry in images:
        if not isinstance(entry, dict):
            errors.append('web-document image entry must be an object')
            continue
        relative = entry.get('path')
        if not isinstance(relative, str) or not relative or Path(relative).is_absolute() or '..' in Path(relative).parts:
            errors.append('web-document image path must be repository-relative without traversal')
            continue
        path = (project_root / relative).resolve()
        if not path.is_relative_to(project_root):
            errors.append('web-document image path escapes repository')
            continue
        if path in seen:
            errors.append('duplicate web-document image path')
        seen.add(path)
        try:
            raw = path.read_bytes()
        except OSError:
            errors.append('retained web-document image is missing')
            continue
        if not raw or hashlib.sha256(raw).hexdigest() != entry.get('sha256'):
            errors.append('retained web-document image digest mismatch or empty image')
        supported = any(isinstance(image, dict)
                        and image.get('path') == relative
                        and image.get('sha256') == entry.get('sha256')
                        for record in records
                        for image in (record.get('images') if isinstance(record.get('images'), list) else []))
        if not supported:
            errors.append('web-document image/digest not explicitly supported for this state and interface')
    return errors


def _source_errors(folder, resolution):
    source = resolution.get('source')
    if not isinstance(source, dict):
        return ['source must bind a retained evidence artifact']
    artifact_path = source.get('artifact_path')
    project_root = folder.resolve().parents[1]
    if not isinstance(artifact_path, str) or not artifact_path or Path(artifact_path).is_absolute():
        return ['artifact_path must be repository-relative']
    path = (project_root / artifact_path).resolve()
    if not path.is_relative_to(project_root) or '..' in Path(artifact_path).parts:
        return ['artifact_path escapes repository']
    try:
        raw = path.read_bytes()
        artifact = json.loads(raw)
    except (OSError, ValueError):
        return ['retained source artifact is missing or invalid JSON']
    errors = []
    if hashlib.sha256(raw).hexdigest() != source.get('artifact_sha256'):
        errors.append('retained source artifact digest mismatch')
    evidence_kind = source.get('evidence_kind', 'pdf')
    if evidence_kind == 'web_document':
        return errors + _web_document_errors(project_root, artifact, source, resolution)
    if evidence_kind == 'source_code':
        return errors + _source_code_errors(project_root, artifact, source, resolution)
    if evidence_kind != 'pdf':
        return errors + ['unrecognized source evidence_kind']
    pdf_digest = source.get('pdf_sha256')
    nodes = list(_nodes(artifact))
    if not isinstance(pdf_digest, str) or len(pdf_digest) != 64 or not all(c in '0123456789abcdef' for c in pdf_digest) or pdf_digest not in [node for node in nodes if isinstance(node, str)]:
        errors.append('supporting PDF digest absent from retained artifact')
    pages = source.get('pdf_pages')
    if not isinstance(pages, list) or not pages or any(type(page) is not int or page < 1 for page in pages) or len(set(pages)) != len(pages):
        errors.append('source PDF pages must be explicit positive distinct integers')
        return errors
    supported_pages = set()
    for node in nodes:
        if not isinstance(node, dict):
            continue
        state_id = node.get('screen_id', node.get('state_id'))
        if state_id != resolution.get('screen_id'):
            continue
        if node.get('interface_id', resolution.get('interface_id')) != resolution.get('interface_id'):
            continue
        recorded_pages = node.get('pdf_pages_1based', node.get('pdf_pages', []))
        if not isinstance(recorded_pages, list):
            continue
        for page in recorded_pages:
            if type(page) is int and page > 0:
                supported_pages.add(page)
    if not set(pages) <= supported_pages:
        errors.append('source pages not explicitly supported for this state in retained artifact')
    return errors


def evaluate_purpose_reviews(folder, catalog, source_catalog, reviews, resolution_document=None):
    """Return keyed effective decisions and diagnostics; invalid edges erase nothing.

    Historical review types can differ from the authoritative source type because
    multiple semantic corrections may already have happened. Both are separately
    bound; every accepted resolution must target the current catalogue type.
    """
    if resolution_document is None:
        path = folder / 'purpose-review-resolutions.json'
        try:
            resolution_document = json.loads(path.read_text()) if path.exists() else {'schema_version': 1, 'resolutions': []}
        except (OSError, ValueError):
            resolution_document = {'schema_version': None, 'resolutions': []}
    global_errors = []
    if not isinstance(resolution_document, dict) or resolution_document.get('schema_version') != 1:
        global_errors.append('purpose resolution schema_version must be 1')
        resolution_document = {'resolutions': []}
    resolutions = resolution_document.get('resolutions', [])
    if not isinstance(resolutions, list):
        global_errors.append('purpose resolutions must be an array')
        resolutions = []
    malformed = [row for row in resolutions if not isinstance(row, dict)]
    if malformed:
        global_errors.append('each purpose resolution must be an object')
    # Replay of exactly the same accepted record has no new semantic effect.
    # Different payloads sharing an ID remain separate and are rejected below.
    resolutions = list({canonical_sha256(row): row for row in resolutions
                        if isinstance(row, dict)}.values())
    screens = {_identity(screen): screen for screen in catalog['screens']}
    baseline = {_identity(screen): screen for screen in source_catalog['screens']}
    types = {type_row['id']: (category['id'], type_row)
             for category in catalog['categories'] for type_row in category['types']}
    claims = defaultdict(list)
    for group in reviews:
        for row in group['reviewed']:
            claims[_identity(row)].append((group['group'], canonical_sha256(row), row))
    id_counts = Counter(row.get('id') for row in resolutions if isinstance(row.get('id'), str))
    row_errors = defaultdict(list)
    candidates = []
    for index, row in enumerate(resolutions):
        identity = _identity(row)
        resolution_id = row.get('id')
        errors = []
        if not isinstance(resolution_id, str) or not resolution_id.strip() or resolution_id == '*' or id_counts[resolution_id] != 1:
            errors.append('resolution id must be unique, explicit and non-empty')
        if row.get('status') != 'accepted':
            errors.append('resolution status must be accepted')
        if row.get('review_scope') != 'screen_purpose':
            errors.append('resolution scope must explicitly be screen_purpose')
        if identity not in screens or identity not in baseline:
            errors.append('resolution identity is not an exact current and baseline screen')
        if identity in screens and screens[identity].get('entity_kind') == 'physical-reference':
            errors.append('physical references cannot receive screen-purpose resolutions')
        if identity in baseline:
            if row.get('baseline_type_id') != baseline[identity]['type_id']:
                errors.append('baseline source type mismatch')
            if row.get('baseline_screen_sha256') != canonical_sha256(baseline[identity]):
                errors.append('baseline source screen digest mismatch')
        if identity in screens:
            screen = screens[identity]
            if row.get('effective_type_id') != screen['type_id'] or row.get('effective_category_id') != screen['category_id']:
                errors.append('effective type/category mismatch with current catalogue')
        effective_type = row.get('effective_type_id')
        definition = types.get(effective_type) if isinstance(effective_type, str) else None
        if definition is None or definition[0] != row.get('effective_category_id') or canonical_sha256(definition[1]) != row.get('type_definition_sha256'):
            errors.append('effective type definition/category digest mismatch')
        if not isinstance(row.get('reason'), str) or not row['reason'].strip():
            errors.append('resolution reason is required')
        # Only exact retained uncertain rows are legal edge destinations. In
        # particular, resolution-to-resolution references are never implicit.
        if row.get('supersedes_resolution_ids'):
            errors.append('resolution-to-resolution supersession is forbidden (including self/cycles)')
        refs = row.get('supersedes')
        destinations = []
        if not isinstance(refs, list) or not refs:
            errors.append('supersedes must contain exact historical uncertain review references')
            refs = []
        for ref in refs:
            if not isinstance(ref, dict):
                errors.append('historical reference must be an object')
                continue
            if ref.get('review_scope') != 'screen_purpose':
                errors.append('historical claim scope must explicitly be screen_purpose')
            matches = [(group, digest, historical) for group, digest, historical in claims.get(identity, [])
                       if group == ref.get('group') and digest == ref.get('row_sha256')
                       and historical['current_type_id'] == ref.get('type_at_review')
                       and historical['verdict'] == 'uncertain']
            if len(matches) != 1:
                errors.append('historical identity/group/digest/type is not one exact uncertain claim')
            else:
                destinations.append((identity, matches[0][0], matches[0][1]))
        if len(set(destinations)) != len(destinations):
            errors.append('duplicate superseded historical claim')
        errors.extend(_source_errors(folder, row))
        candidates.append((index, row, identity, destinations, errors))
    owners = Counter(destination for _, _, _, destinations, errors in candidates if not errors for destination in destinations)
    valid = defaultdict(list)
    suppressed = set()
    for index, row, identity, destinations, errors in candidates:
        if not errors and any(owners[destination] > 1 for destination in destinations):
            errors.append('conflicting resolutions claim the same historical decision')
        if errors:
            prefix = f"resolution {row.get('id', index)!r}: "
            diagnostics = [prefix + error for error in errors]
            global_errors.extend(diagnostics)
            row_errors[identity].extend(diagnostics)
        else:
            valid[identity].append(row['id'])
            suppressed.update(destinations)
    result = {}
    for identity, screen in screens.items():
        historical = sorted({row['reason'] for _, _, row in claims[identity] if row['verdict'] == 'uncertain'})
        active = sorted({row['reason'] for group, digest, row in claims[identity]
                         if row['verdict'] == 'uncertain' and (identity, group, digest) not in suppressed})
        physical = screen.get('entity_kind') == 'physical-reference'
        errors = sorted(set(row_errors[identity]))
        if physical:
            status = 'not-applicable'
            active = []
        elif active:
            status = 'uncertain'
        elif errors:
            status = 'invalid'
        elif valid[identity]:
            status = 'resolved'
        else:
            status = 'supported' if claims[identity] else 'unreviewed'
        result[identity] = {'status': status, 'active_uncertainty_reasons': active,
                            'historical_uncertainty_reasons': historical,
                            'validated_resolutions': sorted(valid[identity]), 'errors': errors}
    return {'screens': result, 'errors': sorted(set(global_errors))}
