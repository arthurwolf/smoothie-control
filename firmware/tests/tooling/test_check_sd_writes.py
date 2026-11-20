"""Tests for check_sd_writes.py (plan Task 1.2)."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).with_name("check_sd_writes.py")


def run(repo: Path, allowlist: Path):
    done = subprocess.run([sys.executable, str(SCRIPT), "--repo", str(repo), "--allowlist", str(allowlist)],
                          capture_output=True, text=True)
    lines = [json.loads(line) for line in done.stdout.splitlines()]
    return done.returncode, [line for line in lines if line["type"] == "violation"]


class CheckSdWritesTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.repo = Path(self.temp.name)
        self.source = self.repo / "firmware/components/x"
        self.source.mkdir(parents=True)
        self.allow = self.repo / "allow.txt"
        self.allow.write_text("")

    def tearDown(self):
        self.temp.cleanup()

    def test_planted_write_is_reported(self):
        (self.source / "a.cpp").write_text('void f(const char* p){ FILE* f = fopen(p, "wb"); }\n')
        code, violations = run(self.repo, self.allow)
        self.assertEqual(code, 1)
        self.assertEqual([(v["file"], v["line"]) for v in violations], [("firmware/components/x/a.cpp", 1)])

    def test_allowlisted_write_is_not_reported(self):
        (self.source / "a.cpp").write_text('void f(const char* p){ FILE* f = fopen(p, "wb"); }\n')
        self.allow.write_text("firmware/components/x/a.cpp  # Task 9.9\n")
        self.assertEqual(run(self.repo, self.allow), (0, []))

    def test_reads_declarations_and_comments_are_not_writes(self):
        (self.source / "b.hpp").write_text(
            'Status remove(const Path& p);\n'
            'Result<Item> rename(const Item&);\n'
            'FILE* f = fopen("/flash/a", "rb");\n'
            '// unlink(p) in a comment\n'
            'x.remove(p); y->rename(a, b);\n')
        self.assertEqual(run(self.repo, self.allow), (0, []))

    def test_each_write_call_is_reported(self):
        lines = ['if (unlink(p)) {}', 'return rename(a, b);', '::mkdir(p, 0);', 'int fd = open(p, O_WRONLY | O_CREAT);',
                 'f_write(&f, b, n, &w);', 'sdmmc_write_sectors(c, d, 0, 1);', 'FILE* f = fopen(p, "a+");', 'ftruncate(fd, 0);']
        (self.source / "c.cpp").write_text("\n".join(lines) + "\n")
        code, violations = run(self.repo, self.allow)
        self.assertEqual(code, 1)
        self.assertEqual([v["line"] for v in violations], list(range(1, len(lines) + 1)))

    def test_tests_directory_is_skipped(self):
        tests = self.repo / "firmware/tests/host"
        tests.mkdir(parents=True)
        (tests / "fake.cpp").write_text('FILE* f = fopen(p, "wb");\n')
        self.assertEqual(run(self.repo, self.allow), (0, []))

    def test_repository_is_clean_with_the_shipped_allowlist(self):
        code, violations = run(SCRIPT.resolve().parents[3], SCRIPT.with_name("sd_write_allowlist.txt"))
        self.assertEqual(violations, [])
        self.assertEqual(code, 0)


if __name__ == "__main__":
    unittest.main()
