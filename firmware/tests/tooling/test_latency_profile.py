"""Guard the latency build profile: it may only override the reviewed keys, and the debug profile stays the base file."""
from pathlib import Path
import re
import unittest

FIRMWARE = Path(__file__).resolve().parents[2]

# Every key the latency profile may set, with the reason it is allowed to differ from the debug profile.
ALLOWED_OVERRIDES = {
    "CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_SILENT",
    "CONFIG_FREERTOS_CHECK_STACKOVERFLOW_PTRVAL",
    "CONFIG_LV_USE_ASSERT_NULL",
    "CONFIG_LOG_DEFAULT_LEVEL_WARN",
    "CONFIG_ESPTOOLPY_FLASHMODE_QIO",
    "CONFIG_ESPTOOLPY_FLASHFREQ_80M",
}

# Keys of the per-target latency overlays (sdkconfig.latency.<target>.defaults).
ALLOWED_TARGET_OVERRIDES = {
    "esp32s3": {
        "CONFIG_ESP32S3_INSTRUCTION_CACHE_32KB",
        "CONFIG_ESP32S3_DATA_CACHE_LINE_64B",
        "CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP",
        "CONFIG_ESP_MAIN_TASK_AFFINITY_CPU1",
        "CONFIG_LWIP_TCPIP_TASK_AFFINITY_CPU0",
        "CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY",
        "CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC",
        "CONFIG_SC_SCHEDULER_PRIORITY_RAISE",
    },
}


def assignments(path):
    found = {}
    for line in path.read_text().splitlines():
        match = re.fullmatch(r"(CONFIG_[A-Z0-9_]+)=(.*)", line.strip())
        if match:
            found[match.group(1)] = match.group(2)
    return found


class LatencyProfile(unittest.TestCase):
    def test_profile_only_sets_reviewed_keys(self):
        profile = assignments(FIRMWARE / "sdkconfig.latency.defaults")
        self.assertEqual(set(profile) - ALLOWED_OVERRIDES, set())

    def test_target_overlays_only_set_reviewed_keys(self):
        for target, allowed in ALLOWED_TARGET_OVERRIDES.items():
            overlay = assignments(FIRMWARE / f"sdkconfig.latency.{target}.defaults")
            self.assertEqual(set(overlay) - allowed, set())

    def test_profile_keeps_the_stack_overflow_check_and_the_uart_console(self):
        profile = assignments(FIRMWARE / "sdkconfig.latency.defaults")
        self.assertNotIn("CONFIG_FREERTOS_CHECK_STACKOVERFLOW_NONE", profile)
        self.assertFalse([key for key in profile if key.startswith("CONFIG_ESP_CONSOLE")])

    def test_base_defaults_stay_the_debug_profile(self):
        base = assignments(FIRMWARE / "sdkconfig.defaults")
        self.assertEqual(set(base) & ALLOWED_OVERRIDES, set())
        self.assertEqual(assignments(FIRMWARE / "sdkconfig.esp32s3.defaults")["CONFIG_SC_DEBUG_USB"], "y")

    def test_cmake_selects_the_profile_with_a_debug_escape(self):
        cmake = (FIRMWARE / "CMakeLists.txt").read_text()
        self.assertIn('set(SC_BUILD_PROFILE "latency" CACHE STRING', cmake)
        self.assertIn("sdkconfig.latency.defaults", cmake)
        self.assertLess(cmake.index("sdkconfig.latency.defaults"), cmake.index("include($ENV{IDF_PATH}/tools/cmake/project.cmake)"))

    def test_lvgl_allocator_is_custom_and_implemented(self):
        base = assignments(FIRMWARE / "sdkconfig.defaults")
        self.assertEqual(base["CONFIG_LV_USE_CUSTOM_MALLOC"], "y")
        self.assertEqual(base["CONFIG_LV_USE_CLIB_MALLOC"], "n")
        allocator = (FIRMWARE / "components/sc_platform/system/lvgl_allocator.cpp").read_text()
        for symbol in ("lv_malloc_core", "lv_free_core", "lv_realloc_core", "lv_mem_init", "lv_mem_deinit",
                       "lv_mem_add_pool", "lv_mem_remove_pool", "lv_mem_monitor_core", "lv_mem_test_core"):
            self.assertIn(symbol, allocator)


if __name__ == "__main__":
    unittest.main()
