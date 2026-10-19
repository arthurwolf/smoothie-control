#pragma once
#include <sys/stat.h>
namespace smoothie_control::platform {
// FAT's open-file fstat reports length but no timestamp. The path stat supplies
// timestamps on both backends; checking both lengths still detects truncation.
inline bool unchanged_file_metadata(const struct stat& before,const struct stat& descriptor_after,
                                    const struct stat& path_after) {
    return descriptor_after.st_size==before.st_size && path_after.st_size==before.st_size &&
        path_after.st_mtime==before.st_mtime;
}
}
