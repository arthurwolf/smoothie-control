"""Dependency-direction check (plan 2026-11-21, step 2)."""
import datetime
import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'tools/targets'))
import check_dependencies as check


CREATED = []


def tree(files, allow=None):
    base = Path(tempfile.mkdtemp(dir='/media/arthur/tmp'))
    CREATED.append(base)
    for name, text in files.items():
        (base / name).parent.mkdir(parents=True, exist_ok=True)
        (base / name).write_text(text)
    if allow is not None:
        (base / check.ALLOWLIST).parent.mkdir(parents=True, exist_ok=True)
        (base / check.ALLOWLIST).write_text(json.dumps({'entries': allow}))
    return base


class Dependencies(unittest.TestCase):
    today = datetime.date(2026, 11, 21)

    def tearDown(self):
        while CREATED:
            shutil.rmtree(CREATED.pop(), ignore_errors=True)

    def test_repository_is_clean_apart_from_allowlist(self):
        self.assertEqual([p for p in check.check(ROOT, self.today) if p['type'] == 'error'], [])

    def test_include_and_macro_are_found(self):
        base = tree({'native/core/src/a.cpp': '#include <freertos/task.h>\n#include <vector>\n#ifdef ESP_PLATFORM\n#endif\n// ESP_PLATFORM in a comment\n'})
        found = check.check(base, self.today)
        self.assertEqual([(p['line']) for p in found], [1, 3])

    def test_qualification_and_other_folders_are_not_scanned(self):
        base = tree({'native/core/qualification/t.cpp': '#include <termios.h>\n', 'platforms/x.cpp': '#include <termios.h>\n'})
        self.assertEqual(check.check(base, self.today), [])

    def test_allowlist_covers_then_expires(self):
        entry = {'file': 'native/core/src/a.cpp', 'contains': ['ESP_PLATFORM'], 'reason': 'r', 'expires': '2026-12-01'}
        base = tree({'native/core/src/a.cpp': '#ifdef ESP_PLATFORM\n#endif\n'}, [entry])
        self.assertEqual(check.check(base, self.today), [])
        late = check.check(base, datetime.date(2026, 12, 2))
        self.assertEqual({p['kind'] for p in late if p['type'] == 'error'}, {'expired', 'dependency'})


if __name__ == '__main__':
    unittest.main()
