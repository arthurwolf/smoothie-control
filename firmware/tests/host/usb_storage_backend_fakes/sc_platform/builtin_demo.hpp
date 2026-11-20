#pragma once
#include <cstddef>
#include <cstdint>
namespace smoothie_control::platform {
struct BuiltinFile {const char* path; const uint8_t* data; size_t bytes;};
inline unsigned builtin_file_queries=0,builtin_theme_queries=0;
inline const BuiltinFile* builtin_files(size_t& count){++builtin_file_queries;count=0;return nullptr;}
inline const BuiltinFile* builtin_default_theme(){++builtin_theme_queries;return nullptr;}
}
