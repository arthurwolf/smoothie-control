#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace smoothie_control::platform::sd_fonts {
// Validate the uncompressed, class-kerned binary format emitted by
// generate_sd_fonts.py before any file-controlled count reaches LVGL.
// This does not make LVGL's allocation-failure handling safe.
template<class Bytes>
inline bool validate_generated_font_bytes(Bytes& p, size_t size, unsigned expected_size) {
    if (size < 48 || size > 256 * 1024) return false;
    auto u16 = [&p](size_t at) -> uint16_t {
        const uint16_t a=p[at], b=p[at+1];
        return a | b << 8;
    };
    auto u32 = [&p](size_t at) -> uint32_t {
        const uint32_t a=p[at], b=p[at+1], c=p[at+2], d=p[at+3];
        return a | b << 8 | c << 16 | d << 24;
    };
    auto table = [&](size_t at, const char* label, size_t& length) {
        if (at > size || size - at < 8) return false;
        length = u32(at);
        return length >= 8 && length <= size - at && p[at+4] == label[0] && p[at+5] == label[1] &&
               p[at+6] == label[2] && p[at+7] == label[3];
    };
    size_t head, cmap_len, loca_len, glyf_len, kern_len;
    if (!table(0, "head", head) || head != 48 || u32(8) != 1 || u16(12) != 4 || u16(14) != expected_size ||
        p[34] != 1 || p[35] != 1 || p[36] != 1 || p[37] != 4 || p[38] != 8 || p[39] != 8 ||
        p[40] != 16 || p[41] != 0 || p[42] != 0) return false;
    const size_t cmap = head;
    if (!table(cmap, "cmap", cmap_len) || cmap_len < 44 || u32(cmap+8) != 2) return false;
    const size_t loca = cmap + cmap_len;
    if (!table(loca, "loca", loca_len) || loca_len < 12) return false;
    const size_t count = u32(loca+8);
    if (count < 2 || count > 2048 || loca_len != 12 + count * 4) return false;
    const size_t glyf = loca + loca_len;
    if (!table(glyf, "glyf", glyf_len)) return false;
    const size_t kern = glyf + glyf_len;
    if (!table(kern, "kern", kern_len) || kern + kern_len != size || kern_len < 16 || p[kern+8] != 3 ||
        u16(kern+12) != count) return false;
    const size_t rows = p[kern+14], cols = p[kern+15];
    if (!rows || !cols || kern_len != 16 + 2 * count + rows * cols) return false;
    for (size_t i=0; i<count; ++i)
        if (p[kern+16+i] > rows || p[kern+16+count+i] > cols) return false;
    for (size_t i=0; i<count; ++i) {
        const size_t start = u32(loca+12+i*4);
        const size_t end = i+1<count ? u32(loca+16+i*4) : glyf_len;
        if (start < 8 || end < start || end > glyf_len || end-start < 6) return false;
        const size_t at = glyf+start;
        const unsigned high=p[at], low=p[at+1];
        const unsigned advance = high * 256 + low;
        const size_t width=p[at+4], height=p[at+5];
        const size_t bitmap = (width * height + 1) / 2;
        if (advance > 4095 || end-start != 6+bitmap) return false;
        if (i == 0 && (advance || p[at+2] || p[at+3] || bitmap)) return false;
    }
    uint32_t previous_end = 0;
    for (size_t i=0; i<2; ++i) {
        const size_t at = cmap+12+i*16;
        const size_t offset = u32(at), first = u16(at+10), entries = u16(at+12);
        const uint32_t start = u32(at+4), length = u16(at+8);
        const unsigned format = p[at+14];
        if (!length || start > 0x10ffff || length > 0x110000-start || (i && start < previous_end)) return false;
        previous_end = start+length;
        if (i == 0) {
            if (format != 2 || entries != 0 || first+length > count) return false;
        } else {
            if (format != 1 || !entries || offset < 44 || offset > cmap_len || entries > (cmap_len-offset)/4) return false;
            uint16_t previous = 0;
            for (size_t j=0; j<entries; ++j) {
                const uint16_t code = u16(cmap+offset+j*2);
                const uint16_t glyph = u16(cmap+offset+entries*2+j*2);
                if (code >= length || (j && code <= previous) || first+glyph >= count) return false;
                previous = code;
            }
        }
    }
    return true;
}

inline bool valid_generated_font(const uint8_t* p, size_t size, unsigned expected_size) {
    return p && validate_generated_font_bytes(p,size,expected_size);
}

// Read callback must fill exactly count bytes or return false. A failed read is
// always rejected, even if subsequent structure checks happen to accept zeroes.
template<class Read>
inline bool valid_generated_font_stream(size_t size, unsigned expected_size, Read read) {
    // Glyph checks alternate between the offset table and raster data.
    // Keep both sectors resident rather than fetching both for each glyph.
    struct Sector {
        std::array<uint8_t, 512> bytes;
        size_t start = 0, count = 0;
        bool contains(size_t at) const { return at >= start && at - start < count; }
    };
    struct Window {
        Read& read;
        size_t size;
        Sector sectors[2]{};
        unsigned recent = 0;
        bool ok = true;

        uint8_t operator[](size_t at) {
            if (!ok || at >= size) { ok = false; return 0; }
            if (!sectors[recent].contains(at)) {
                recent ^= 1;
                auto& page = sectors[recent];
                if (!page.contains(at)) {
                    const auto length = page.bytes.size();
                    page.start = (at / length) * length;
                    page.count = size - page.start < length ? size - page.start : length;
                    if (!read(page.start, page.bytes.data(), page.count)) { ok = false; return 0; }
                }
            }
            const auto& page = sectors[recent];
            return page.bytes[at - page.start];
        }
    } window{read, size};
    return validate_generated_font_bytes(window,size,expected_size) && window.ok;
}

enum class FontFileValidation { valid, invalid, io_error };

// The caller owns and serializes the file. Its final position is unspecified.
inline FontFileValidation validate_generated_font_file(std::FILE* file, unsigned expected_size) {
    if (!file || std::ferror(file) || std::fseek(file,0,SEEK_END)!=0) return FontFileValidation::io_error;
    const long end=std::ftell(file);
    if (end<0) return FontFileValidation::io_error;
    if (end<48 || end>256*1024) return FontFileValidation::invalid;
    bool failed=false;
    size_t position = static_cast<size_t>(end);
    const auto read=[&](size_t offset,uint8_t* out,size_t count) {
        if ((offset != position && std::fseek(file,static_cast<long>(offset),SEEK_SET)!=0) ||
            std::fread(out,1,count,file)!=count || std::ferror(file)) { failed=true; return false; }
        position = offset + count;
        return true;
    };
    const bool valid=valid_generated_font_stream(static_cast<size_t>(end),expected_size,read);
    return failed ? FontFileValidation::io_error : valid ? FontFileValidation::valid : FontFileValidation::invalid;
}
} // namespace smoothie_control::platform::sd_fonts
