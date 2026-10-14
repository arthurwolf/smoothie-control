#pragma once
#include <cstdint>
struct esp_app_desc_t {char project_name[32];char version[32];};
struct esp_image_header_t {uint8_t bytes[24];};
struct esp_image_segment_header_t {uint8_t bytes[8];};
