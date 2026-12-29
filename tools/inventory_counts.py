"""Plan count-only edits before replacing either inventory document."""
from dataclasses import dataclass
import json
import os
from pathlib import Path
import re
import stat
import tempfile

from screen_packages import FAMILY_ROOT
from content_tree import read_snapshot


def unique_fields(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f'Duplicate catalogue field: {key}')
        result[key] = value
    return result


def catalogue_counts(text, counts):
    data = json.loads(text, object_pairs_hook=unique_fields)
    entries = data.get('interfaces') if isinstance(data, dict) else None
    if not isinstance(entries, list):
        raise ValueError('Missing catalogue interfaces')
    ids = []
    for entry in entries:
        if not isinstance(entry, dict) or not isinstance(entry.get('id'), str):
            raise ValueError('Missing catalogue interface id')
        if type(entry.get('screen_count')) is not int:
            raise ValueError(f"Invalid screen_count for {entry['id']}")
        ids.append(entry['id'])
    if sorted(counts) != sorted(ids):
        raise ValueError('Interface folders and catalogue disagree')
    if all(entry['screen_count'] == counts[entry['id']] for entry in entries):
        return text

    # Confirm that only the intended integer fields changed before writing.
    for entry in entries:
        entry['screen_count'] = counts[entry['id']]
    tokens = re.compile(r'("screen_count"\s*:\s*)-?[0-9]+(?=\s*[,}])')
    if len(tokens.findall(text)) != len(entries):
        raise ValueError('Ambiguous catalogue count fields')
    values = iter(str(counts[key]) for key in ids)
    updated = tokens.sub(lambda match: match[1] + next(values), text)
    if json.loads(updated, object_pairs_hook=unique_fields) != data:
        raise ValueError('Count update would change unrelated catalogue fields')
    return updated


def readme_counts(text, counts, aliases, shared):
    for family, count in counts.items():
        pattern = r'^(\| `' + re.escape(family) + r'` \| )[0-9]+(?= \|)'
        text, changes = re.subn(pattern, lambda m: m[1] + str(count), text, flags=re.M)
        if changes != 1:
            raise ValueError(f'Missing or duplicate table row for {family}')
    pattern = (r'^Inventory includes \*\*[0-9]+ family screens\*\*, '
               r'\*\*[0-9]+ forwarding files\*\* and \*\*[0-9]+ shared screens\*\*\.')
    summary = (f'Inventory includes **{sum(counts.values())} family screens**, '
               f'**{aliases} forwarding files** and **{shared} shared screens**.')
    text, changes = re.subn(pattern, summary, text, flags=re.M)
    if changes != 1:
        raise ValueError('Missing or duplicate inventory summary')
    return text


@dataclass(frozen=True)
class Document:
    path: Path
    info: os.stat_result
    text: str

    @classmethod
    def read(cls, path):
        info = path.lstat()
        return cls(path, info, read_snapshot(path, info).decode('utf-8'))

    def require_unchanged(self):
        if read_snapshot(self.path, self.info) != self.text.encode('utf-8'):
            raise ValueError(f'Document changed during inventory: {self.path}')

    def replace(self, content):
        stream = tempfile.NamedTemporaryFile(dir=self.path.parent, prefix='.inventory-', delete=False)
        staged = Path(stream.name)
        try:
            with stream:
                stream.write(content.encode('utf-8'))
                stream.flush()
                os.fchmod(stream.fileno(), stat.S_IMODE(self.info.st_mode))
                os.fsync(stream.fileno())
            self.require_unchanged()
            os.replace(staged, self.path)
        finally:
            staged.unlink(missing_ok=True)


def check_documents(counts, aliases, shared, update, *, root=FAMILY_ROOT):
    catalogue = Document.read(root / 'catalogue.json')
    page = Document.read(root / 'README.md')
    planned = [
        (catalogue, catalogue_counts(catalogue.text, counts)),
        (page, readme_counts(page.text, counts, aliases, shared)),
    ]
    changes = [(doc, content) for doc, content in planned if doc.text != content]
    if changes and not update:
        names = ', '.join(doc.path.name for doc, _ in changes)
        raise ValueError(f'Stale counts in {names}. Use --update-counts.')
    for doc, _ in planned:
        doc.require_unchanged()
    for doc, content in changes:
        doc.replace(content)
