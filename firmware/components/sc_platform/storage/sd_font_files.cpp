// Font uploads through ContentFiles (plan Task 1.8): no direct file-system writes here.
#include "sc_platform/sd_font_files.hpp"
#include "sc_platform/sd_font_validation.hpp"
#include <array>
#include <mbedtls/sha256.h>
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif

namespace smoothie_control::platform {
namespace {
constexpr const char* kFolder = "data/fonts";

Status mapped(const Status& status) {
    if (status.ok()) return status;
    if (status.code == "content_not_found") return {"storage_io_error", status.message};
    return status;
}
// Digest and structure of a published or staged file, read through ContentFiles.
Status inspect(const ContentFiles& files, const ContentPath& path, const FontImportDescriptor& d) {
    if (d.length < 48 || d.length > 256*1024) return {"font_import_invalid", "Font structure invalid"};
    const auto generation = files.generation(path.root);
    FileStamp stamp;
    bool directory = false;
    if (auto status = files.inspect(path, stamp, directory); !status.ok()) return mapped(status);
    if (directory || stamp.size != d.length) return {"font_import_invalid", "Font length or file type differs"};
    mbedtls_sha256_context hash;
    mbedtls_sha256_init(&hash);
    ScopeExit release([&]{mbedtls_sha256_free(&hash);});
    if (mbedtls_sha256_starts(&hash,0)!=0) return {"storage_io_error", "Font hash initialization"};
    bool hashed = true;
    const auto scan = files.read_blocks(path, stamp, [&](const uint8_t* data, size_t count) {
        if (hashed) hashed = mbedtls_sha256_update(&hash, data, count) == 0;
    });
    if (!scan.ok() || !hashed) return {"storage_io_error", "Font read or hash failed"};
    uint8_t bytes[32]{};
    if (mbedtls_sha256_finish(&hash,bytes)!=0) return {"storage_io_error", "Font hash finalization"};
    const char* digits="0123456789abcdef";
    for (size_t i=0;i<32;++i)
        if (d.sha256[2*i]!=digits[bytes[i]>>4] || d.sha256[2*i+1]!=digits[bytes[i]&15])
            return {"font_import_invalid", "Font digest differs"};
    bool failed=false;
    std::vector<uint8_t> part;
    const auto read=[&](size_t offset,uint8_t* out,size_t count) {
        if (!files.read_range(path,offset,count,part).ok() || part.size()!=count) { failed=true; return false; }
        std::copy(part.begin(),part.end(),out);
        return true;
    };
    const bool valid=sd_fonts::valid_generated_font_stream(size_t(d.length),d.size,read);
    if (failed) return {"storage_io_error", "Font validation read failed"};
    if (!valid) return {"font_import_invalid", "Font structure invalid"};
    FileStamp current;
    if (!files.stat(path, current).ok() || current != stamp || generation != files.generation(path.root))
        return {"storage_io_error", "Font changed during inspection"};
    return {};
}
} // namespace

ContentPath SdFontFileStore::staging_path(const FontImportDescriptor& d) {
    return {ContentRoot::sd, std::string(kFolder) + "/.sc-font-" + d.staging_id + ".tmp"};
}
ContentPath SdFontFileStore::target_path(const FontImportDescriptor& d) {
    return {ContentRoot::sd, std::string(kFolder) + "/montserrat-" + std::to_string(d.size) + ".bin"};
}

Status SdFontFileStore::create(const FontImportDescriptor& d,uint64_t& generation) {
    if (!valid_font_import_descriptor(d)) return {"font_import_invalid", "Invalid font descriptor"};
    discard();
    bool directory=false;
    const ContentPath folder{ContentRoot::sd, kFolder};
    if (files_.is_directory(folder,directory).ok() && !directory)
        return {"font_import_conflict", "Font directory is not a directory"};
    if (auto status=files_.make_directories(folder,ChangeOrigin::fonts); !status.ok()) return status;
    FileStamp stamp;
    if (files_.stat(staging_path(d),stamp).ok()) return {"font_import_conflict", "Font staging file already exists"};
    if (auto status=files_.begin_write(staging_path(d),d.length,ChangeOrigin::fonts,session_); !status.ok()) return status;
    staging_id_=d.staging_id;
    generation=token();
    return {};
}
Status SdFontFileStore::append(const FontImportDescriptor& d,uint64_t generation,uint64_t offset,
                               const uint8_t* bytes,size_t count) {
    if (!valid_font_import_descriptor(d) || !bytes || !count || count>72 ||
        offset>d.length || count>d.length-offset)
        return {"font_import_invalid", "Invalid font chunk"};
    if (generation!=token()) return {"storage_unavailable", "SD mount changed during font transfer"};
    if (!session_.open() || staging_id_!=d.staging_id || session_.written()!=offset)
        return {"font_import_conflict", "Font staging length or transfer differs"};
    return session_.append(bytes,count);
}
Status SdFontFileStore::publish(const FontImportDescriptor& d,uint64_t generation,const Cancelled& cancelled) {
    if (!valid_font_import_descriptor(d)) return {"font_import_invalid", "Invalid font descriptor"};
    if (generation!=token()) return {"storage_unavailable", "SD mount changed during font transfer"};
    if (!session_.open() || staging_id_!=d.staging_id || session_.written()!=d.length)
        return {"font_import_conflict", "Font staging length or transfer differs"};
    if (auto status=session_.commit(); !status.ok()) { discard(); return status; }
    staging_id_.clear();
    const auto staged=staging_path(d), destination=target_path(d);
    // The staged copy is removed on every outcome; only a verified file reaches the target name.
    const auto finish=[&](Status status) { (void)files_.remove(staged,ChangeOrigin::fonts); return status; };
    if (auto status=inspect(files_,staged,d); !status.ok()) return finish(status);
    FileStamp existing;
    if (files_.stat(destination,existing).ok())
        return finish(inspect(files_,destination,d).ok() ? Status{} : Status{"font_import_conflict", "Existing font differs or is unreadable"});
    if (cancelled && cancelled()) return finish({"cancelled", "Font publication cancelled"});
#if defined(ESP_PLATFORM) && defined(CONFIG_SC_BOARD_EMULATED) && CONFIG_SC_BOARD_EMULATED
    // Keep publication disabled until the guest and host no-replace path is qualified together.
    return finish({"unsupported", "Emulated font publication not yet qualified"});
#else
    if (auto status=files_.rename(staged,destination,ChangeOrigin::fonts); !status.ok()) return finish(status);
    return inspect(files_,destination,d);
#endif
}
} // namespace smoothie_control::platform
