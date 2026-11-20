#pragma once
#include "sd_font_import.hpp"
#include "content_files.hpp"

namespace smoothie_control::platform {
// Font uploads into data/fonts/montserrat-<size>.bin on the SD card, written only through
// ContentFiles (origin fonts). Chunks stream into one private ContentWriteSession; publish
// commits it to a hidden staging file, checks digest and structure, then renames it into place
// (an identical existing font is kept, a different one is a conflict). One transfer at a time.
class SdFontFileStore final : public FontImportStore {
public:
    explicit SdFontFileStore(ContentFiles& files) : files_(files) {}
    Status create(const FontImportDescriptor&,uint64_t&) override;
    Status append(const FontImportDescriptor&,uint64_t,uint64_t,const uint8_t*,size_t) override;
    Status publish(const FontImportDescriptor&,uint64_t,const Cancelled&) override;
    void discard() override { session_.abort(); staging_id_.clear(); }
    static ContentPath staging_path(const FontImportDescriptor&);
    static ContentPath target_path(const FontImportDescriptor&);
private:
    ContentFiles& files_;
    ContentWriteSession session_;
    std::string staging_id_;
    uint64_t token() const { return files_.generation(ContentRoot::sd) + 1; }  // never 0
};
} // namespace smoothie_control::platform
