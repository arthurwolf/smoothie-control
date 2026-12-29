#pragma once
#include <array>
#include <cstdint>
#include <limits>
#include <utility>
#include <string>

namespace smoothie_control::platform {
// Scheduler-owned retry ledger for one transfer. The transport must keep the
// request fingerprint unambiguous, retain this object until all outcomes are
// acknowledged, and never reuse a transfer identity after restart.
class ImportOperationLedger {
public:
    enum class Admission { accepted, pending, completed, conflict, busy, replay, full, invalid };
    enum class State { unknown, pending, complete };
    struct Lookup { State state = State::unknown; std::string result; };
    Lookup lookup(uint64_t transfer, uint64_t sequence) const {
        if (transfer != transfer_ || !sequence) return {};
        for (const auto& entry : entries_) {
            if (entry.sequence == sequence)
                return entry.pending ? Lookup{State::pending, {}} : Lookup{State::complete, entry.result};
        }
        return {};
    }
    Admission admit(uint64_t transfer, uint64_t sequence, std::string fingerprint) {
        if (!transfer || !sequence || fingerprint.empty() || fingerprint.size() > 256) return Admission::invalid;
        if (transfer_ && transfer_ != transfer) return Admission::busy;
        for (const auto& entry : entries_) {
            if (entry.sequence != sequence) continue;
            if (entry.fingerprint != fingerprint) return Admission::conflict;
            return entry.pending ? Admission::pending : Admission::completed;
        }
        if (sequence <= high_water_) return Admission::replay;
        if (high_water_ == std::numeric_limits<uint64_t>::max() || sequence != high_water_ + 1) return Admission::invalid;
        for (const auto& entry : entries_) if (entry.sequence && entry.pending) return Admission::busy;
        for (auto& entry : entries_) {
            if (entry.sequence) continue;
            entry.fingerprint = std::move(fingerprint);
            entry.sequence = sequence;
            entry.pending = true;
            transfer_ = transfer;
            high_water_ = sequence;
            return Admission::accepted;
        }
        return Admission::full;
    }
    bool complete(uint64_t transfer, uint64_t sequence, const std::string& result) {
        if (transfer != transfer_ || result.size() > 256) return false;
        for (auto& entry : entries_) {
            if (entry.sequence != sequence || !entry.pending || !sequence) continue;
            entry.result = result;
            entry.pending = false;
            return true;
        }
        return false;
    }
    uint64_t active_transfer() const { return transfer_; }
    bool empty() const {
        for (const auto& entry : entries_) if (entry.sequence) return false;
        return true;
    }
    bool acknowledge(uint64_t transfer, uint64_t sequence) {
        if (transfer != transfer_ || !sequence) return false;
        for (auto& entry : entries_) {
            if (entry.sequence != sequence || entry.pending) continue;
            entry = {};
            return true;
        }
        return false;
    }
    std::string outcome(uint64_t transfer, uint64_t sequence) const {
        if (transfer != transfer_ || !sequence) return {};
        for (const auto& entry : entries_)
            if (entry.sequence == sequence && !entry.pending) return entry.result;
        return {};
    }
private:
    struct Entry { uint64_t sequence = 0; bool pending = false; std::string fingerprint, result; };
    std::array<Entry, 4> entries_{};
    uint64_t transfer_ = 0, high_water_ = 0;
};
}
