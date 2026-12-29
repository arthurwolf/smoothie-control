"""Index the private panel evidence separately from screen authoring."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import tempfile


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f'Duplicate JSON key {key!r}')
        result[key] = value
    return result


def invalid_constant(token):
    raise ValueError(f'Invalid JSON number {token}')


def graph_records(raw, path):
    try:
        source = json.loads(raw, object_pairs_hook=unique_object, parse_constant=invalid_constant)
    except (ValueError, RecursionError) as exc:
        raise ValueError(f'{path}: {exc}') from exc
    batch = isinstance(source, list)
    for index, record in enumerate(source if batch else [source]):
        where = f'{path}[{index}]' if batch else str(path)
        if not isinstance(record, dict):
            raise ValueError(f'{where}: expected a panel or metadata object')
        # Metadata can identify a panel without supplying its graph.
        if not any(field in record for field in ('screens', 'initial_screen', 'transitions')):
            continue
        yield where, record, index if batch else None


def identifier(value, where):
    if not isinstance(value, str) or not value.strip() or value != value.strip():
        raise ValueError(f'{where}: expected a nonempty identifier without surrounding whitespace')
    return value


def check_reference(value, screens, where):
    key = identifier(value, where)
    if key not in screens:
        raise ValueError(f'{where}: unknown screen {key!r}')


def validate_graph(record, where):
    panel = identifier(record.get('id'), f'{where}.id')
    context = f'{where} ({panel})'
    screens = record.get('screens')
    transitions = record.get('transitions', [])
    for field, collection in [('screens', screens), ('transitions', transitions)]:
        if not isinstance(collection, list):
            raise ValueError(f'{context}: expected a list for {field}')

    positions = {}
    for index, screen in enumerate(screens):
        location = f'{context}.screens[{index}]'
        if not isinstance(screen, dict):
            raise ValueError(f'{location}: expected a screen object')
        key = identifier(screen.get('id'), f'{location}.id')
        if key in positions:
            raise ValueError(f'{location}: duplicate screen {key!r}, first at screens[{positions[key]}]')
        positions[key] = index

    # The viewer starts at initial_screen and iterates transitions even on a
    # single-screen graph. Empty research placeholders have no entry point.
    if screens and 'initial_screen' not in record:
        raise ValueError(f'{context}: missing initial_screen')
    if screens and 'transitions' not in record:
        raise ValueError(f'{context}: missing transitions list')
    if 'initial_screen' in record:
        check_reference(record['initial_screen'], positions, f'{context}.initial_screen')
    for index, edge in enumerate(transitions):
        location = f'{context}.transitions[{index}]'
        if not isinstance(edge, dict):
            raise ValueError(f'{location}: expected a transition object')
        for endpoint in ('from', 'to'):
            check_reference(edge.get(endpoint), positions, f'{location}.{endpoint}')
    return panel


def build_index(root, output):
    corpus = root / 'docs/research/panel-research'
    inputs = corpus / 'data'
    if inputs.resolve() in output.resolve().parents:
        raise ValueError('Choose an output outside the panel input directory')
    seen = {}
    records = []
    for path in sorted(inputs.glob('*.json')):
        if path.name == 'index.json':
            continue  # Reserved projection written by the research viewer's merge tool.
        raw = path.read_bytes()
        digest = hashlib.sha256(raw).hexdigest()
        relative = str(path.relative_to(root))
        for where, record, index in graph_records(raw, path):
            key = validate_graph(record, where)
            if key in seen:
                raise ValueError(f'{where}: duplicate panel {key!r}, first in {seen[key]}')
            seen[key] = where
            row = dict(id=key, record=relative, sha256=digest, screens=len(record['screens']),
                       transitions=len(record.get('transitions', [])))
            if index is not None:
                # Zero-based position in the hashed source, including skipped metadata.
                row['record_index'] = index
            records.append(row)
    if not records:
        raise ValueError('No panel records found. Existing research index preserved.')
    basis = corpus / 'comparative-synthesis.md'
    return dict(basis=str(basis.relative_to(root)) if basis.is_file() else None, records=records)


def publish_index(destination, data):
    """Commit a complete sibling file without replacing a concurrent writer."""
    # A same-directory link claims the name atomically, even for dangling symlinks.
    # An interrupted staging file cannot match the research input glob.
    staged = tempfile.NamedTemporaryFile(mode='w', encoding='utf-8', dir=destination.parent,
                                         prefix='.panel-index-', suffix='.tmp', delete=False)
    temporary = Path(staged.name)
    try:
        with staged:
            json.dump(data, staged, indent=2, allow_nan=False)
            staged.write('\n')
            staged.flush()
            os.fsync(staged.fileno())
        os.link(temporary, destination)
    except BaseException as failure:
        try:
            temporary.unlink(missing_ok=True)
        except OSError as cleanup:
            failure.add_note(f'Could not remove {temporary}: {cleanup}')
        raise
    try:
        temporary.unlink(missing_ok=True)
    except OSError as cleanup:
        # The complete destination is already visible. Retrying would collide.
        return dict(type='warning', path=str(temporary), operation='cleanup', error=str(cleanup))
    return None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True, help='New index file. Existing files are never replaced.')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    try:
        data = build_index(root, args.output)
        warning = publish_index(args.output, data)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    if warning:
        print(json.dumps(warning))
    print(json.dumps(dict(type='artifact', path=str(args.output), records=len(data['records']))))


if __name__ == '__main__':
    main()
