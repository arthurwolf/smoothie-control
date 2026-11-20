"""Exercise the production compile gate, using the remote host compiler."""
import subprocess
import unittest


class DiagnosticConfigurationGateTest(unittest.TestCase):
    def compile(self, **configuration):
        command = ['/usr/bin/g++', '-std=c++17', '-x', 'c++', '-fsyntax-only',
                   '-Ifirmware/components/sc_platform/include']
        command.extend(f'-DCONFIG_{key}={value}' for key, value in configuration.items())
        return subprocess.run(command + ['-'], input='#include "sc_platform/diagnostic_configuration.hpp"\n',
                              text=True, capture_output=True)

    def test_supported_confirmed_machine_disabled_profiles(self):
        for profile in ('SC_BOARD_WS_349_BAR', 'SC_BOARD_WS_241_AMOLED', 'SC_BOARD_CROWPANEL_ADVANCE_50'):
            for debug in ('SC_DEBUG_USB', 'SC_DEBUG_UART'):
                with self.subTest(profile=profile, debug=debug):
                    result = self.compile(SC_DIAG_PROVISION_LOCAL_CONFIGURATION=1, IDF_TARGET_ESP32S3=1,
                                          SC_PROFILE_CONFIRMED=1, **{profile: 1, debug: 1})
                    self.assertEqual(result.returncode, 0, result.stderr)

    def test_unqualified_configurations_are_compile_errors(self):
        qualified = dict(SC_DIAG_PROVISION_LOCAL_CONFIGURATION=1, IDF_TARGET_ESP32S3=1,
                         SC_PROFILE_CONFIRMED=1, SC_BOARD_WS_241_AMOLED=1, SC_DEBUG_USB=1)
        changes = ({'IDF_TARGET_ESP32S3': 0}, {'SC_PROFILE_CONFIRMED': 0}, {'SC_DEBUG_USB': 0},
                   {'SC_MACHINE_ENABLED': 1}, {'SC_BOARD_WS_241_AMOLED': 0},
                   {'SC_BOARD_WS_241_AMOLED': 0, 'SC_BOARD_WS_ORIGINAL_TOUCH': 1},
                   {'SC_BOARD_WS_ORIGINAL_TOUCH': 1},
                   {'SC_BOARD_EMULATED': 1})
        for change in changes:
            with self.subTest(change=change):
                result = self.compile(**(qualified | change))
                self.assertNotEqual(result.returncode, 0, 'unsafe diagnostic configuration compiled')
                self.assertIn('Diagnostic provisioning requires', result.stderr)

    def test_default_off_and_explicit_off_allow_ordinary_builds(self):
        for configuration in ({}, {'SC_DIAG_PROVISION_LOCAL_CONFIGURATION': 0, 'SC_MACHINE_ENABLED': 1},
                              {'SC_DIAG_USB_SD_ONLY': 0, 'SC_MACHINE_ENABLED': 1}):
            with self.subTest(configuration=configuration):
                result = self.compile(**configuration)
                self.assertEqual(result.returncode, 0, result.stderr)

    def test_sd_only_accepts_all_four_confirmed_s3_profiles(self):
        for profile in ('SC_BOARD_WS_ORIGINAL_TOUCH', 'SC_BOARD_WS_349_BAR',
                        'SC_BOARD_WS_241_AMOLED', 'SC_BOARD_CROWPANEL_ADVANCE_50'):
            with self.subTest(profile=profile):
                result = self.compile(SC_DIAG_USB_SD_ONLY=1, IDF_TARGET_ESP32S3=1,
                                      SC_PROFILE_CONFIRMED=1, SC_DEBUG_USB=1, SC_USB_COMPOSITE=1,
                                      **{profile: 1})
                self.assertEqual(result.returncode, 0, result.stderr)

    def test_sd_only_requires_confirmed_composite_debug_without_machine_access(self):
        qualified = dict(SC_DIAG_USB_SD_ONLY=1, IDF_TARGET_ESP32S3=1,
                         SC_PROFILE_CONFIRMED=1, SC_BOARD_WS_241_AMOLED=1,
                         SC_DEBUG_USB=1, SC_USB_COMPOSITE=1)
        for change in ({'IDF_TARGET_ESP32S3': 0}, {'SC_PROFILE_CONFIRMED': 0},
                       {'SC_DEBUG_USB': 0}, {'SC_USB_COMPOSITE': 0}, {'SC_MACHINE_ENABLED': 1},
                       {'SC_BOARD_WS_241_AMOLED': 0}, {'SC_BOARD_EMULATED': 1}):
            with self.subTest(change=change):
                result = self.compile(**(qualified | change))
                self.assertNotEqual(result.returncode, 0, 'unqualified SD-only diagnostic image compiled')
                self.assertIn('SD-only diagnostics require', result.stderr)


if __name__ == '__main__':
    unittest.main()
