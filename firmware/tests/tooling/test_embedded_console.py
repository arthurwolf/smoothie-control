"""Compare the actual deflate payload in the firmware header with the authored browser page."""
import os
from pathlib import Path
import sys
import tempfile
import unittest
import zlib

FIRMWARE = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(FIRMWARE / "tools"))
import embed_console  # noqa: E402


class EmbeddedConsole(unittest.TestCase):
    def test_compressed_header_round_trip(self):
        scratch = Path(os.environ["SC_VALIDATION_SCRATCH"])
        self.assertTrue((scratch / ".scratch-reaper").is_file())
        with tempfile.TemporaryDirectory(dir=scratch) as root:
            output = Path(root) / "web_console.generated.hpp"
            source = FIRMWARE / "components/sc_platform/web/console.html"
            length, stored = embed_console.generate(source, output)
            self.assertLess(stored, length)
            header = output.read_text()
            self.assertIn(f"console_html_size = {length};", header)
            array = header.split("console_deflate[] = {", 1)[1].split("};", 1)[0]
            compressed = bytes(int(byte) for byte in array.split(",") if byte.strip())
            self.assertEqual(len(compressed), stored)
            self.assertEqual(zlib.decompress(compressed), source.read_bytes())
            os.utime(output, (1234567890, 1234567890))
            embed_console.generate(source, output)
            self.assertEqual(output.stat().st_mtime, 1234567890)
            invalid = Path(root) / "invalid.html"
            for content in (b"", b"x" * (256 * 1024 + 1)):
                invalid.write_bytes(content)
                with self.assertRaises(ValueError):
                    embed_console.generate(invalid, output)
                self.assertEqual(output.read_text(), header)
