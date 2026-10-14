"""Guard the actual directories consumed by ESP-IDF component discovery."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[3]

class ComponentResolution(unittest.TestCase):
    def test_canonical_components_are_discoverable_inside_repository(self):
        for name, target in {"sc_contracts": "contracts/native", "sc_core": "native/core", "sc_machine": "native/machine", "sc_plugins": "native/plugins"}.items():
            with self.subTest(component=name):
                component = ROOT / "firmware/components" / name
                self.assertTrue(component.is_dir(), f"ESP-IDF component is missing: {component}")
                self.assertEqual(component.resolve(), (ROOT / target).resolve())
                self.assertTrue((component / "CMakeLists.txt").is_file())

if __name__ == "__main__":
    unittest.main()
