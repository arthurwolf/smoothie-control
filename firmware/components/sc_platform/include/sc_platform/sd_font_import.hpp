#pragma once
#include "base.hpp"
#include "sd_font_descriptor.hpp"

namespace smoothie_control::platform {
// Each operation must hold the writable SD volume lock for the entire I/O.
// create exclusively owns a fresh staging name and returns its mount generation.
// append and publish must compare that generation inside the same lock. publish
// validates complete bytes, digest and structure, uses no-replace publication,
// and reads the final file back. An error may leave staging or final files.
class FontImportStore {
public:
    virtual ~FontImportStore() = default;
    virtual Status create(const FontImportDescriptor&, uint64_t& generation) = 0;
    virtual Status append(const FontImportDescriptor&, uint64_t generation, uint64_t offset,
                          const uint8_t* bytes, size_t count) = 0;
    using Cancelled = std::function<bool()>;
    virtual Status publish(const FontImportDescriptor&, uint64_t generation, const Cancelled& cancelled) = 0;
    // Drops an unpublished transfer (its private temporary file); never touches published fonts.
    virtual void discard() {}
};

// One worker owns the session. After uncertain I/O, only abort is accepted;
// abort discards the unpublished temporary file and never adopts or removes a published font.
class FontImportSession {
public:
    explicit FontImportSession(FontImportStore& store) : store_(store) {}
    Status begin(unsigned size, uint64_t length, const std::string& digest, const std::string& staging_id) {
        if (state_ != State::idle) return {"content_update_busy", "Font transfer already active"};
        FontImportDescriptor descriptor{size,length,digest,staging_id};
        if (!valid_font_import_descriptor(descriptor))
            return {"font_import_invalid", "Invalid font descriptor"};
        descriptor_=std::move(descriptor);
        offset_=0;
        generation_=0;
        auto status=store_.create(descriptor_,generation_);
        if (!status.ok() || !generation_) {
            state_=State::faulted;
            return status.ok() ? Status{"storage_unavailable", "Invalid SD generation"} : status;
        }
        state_=State::active;
        return {};
    }
    Status append(uint64_t offset, const uint8_t* bytes, size_t count) {
        if (state_ != State::active) return {"font_import_inactive", "No writable font transfer"};
        if (offset!=offset_ || !bytes || !count || count>72 || count>descriptor_.length-offset_)
            return {"font_import_invalid", "Invalid font chunk"};
        auto status=store_.append(descriptor_,generation_,offset,bytes,count);
        if (!status.ok()) { state_=State::faulted; return status; }
        offset_+=count;
        return {};
    }
    Status publish(const FontImportStore::Cancelled& cancelled = {}) {
        if (state_ != State::active || offset_!=descriptor_.length)
            return {"font_import_incomplete", "Complete font bytes required"};
        if (cancelled && cancelled()) return {"cancelled", "Font publication cancelled"};
        auto status=store_.publish(descriptor_,generation_,cancelled);
        state_=status.ok() ? State::idle : State::faulted;
        return status;
    }
    void abort() { store_.discard(); state_=State::idle; descriptor_={}; generation_=offset_=0; }
private:
    enum class State { idle, active, faulted };
    FontImportStore& store_;
    FontImportDescriptor descriptor_{};
    uint64_t generation_=0, offset_=0;
    State state_=State::idle;
};
} // namespace smoothie_control::platform
