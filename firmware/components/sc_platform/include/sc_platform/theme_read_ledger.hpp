#pragma once
// Remembers which content reads the core asked for while it was loading a
// screen, because only those reads can return a theme.
//
// Why it exists: the scheduler used to run the theme decoder on every loaded
// document, which parsed each 80-100 KB screen twice (once as a theme that it
// is not, once by the core as a screen). The core requests a theme only as a
// consequence of a content or plugin scene load, so the scheduler records the
// request keys of the reads that such a dispatch returned and decodes a theme
// only for those keys.
//
// Invariants:
//   * A key is consumed exactly once, whatever the outcome of the read.
//   * The ledger is a superset filter. A recorded key whose document turns out
//     not to be a theme (for example an `on_enter` navigation requested during
//     the same dispatch) just fails the theme decode, as before. A theme read is
//     never missing from the ledger, because the core can only emit one while
//     dispatching a load.
//   * Bounded: the oldest expectation is dropped at `capacity`, which is far
//     above the number of theme reads one screen load can have in flight.
#include <smoothie_control/contracts.hpp>
#include <deque>
#include <vector>

namespace smoothie_control::platform {

class ThemeReadLedger {
  public:
    static constexpr size_t capacity = 32;

    /** Records that the read identified by `key` may return a theme. */
    void expect(RequestKey key) {
        if (contains(key))
            return;
        if (keys_.size() == capacity)
            keys_.pop_front();
        keys_.push_back(key);
    }

    /** Records every content read among the effects of a load dispatch. */
    void expect_all_reads(const std::vector<CoreEffect> &effects) {
        for (const auto &effect : effects)
            if (const auto *read = std::get_if<ReadContent>(&effect))
                expect(read->key);
    }

    /** True once if `key` was expected; the expectation is then removed. */
    bool consume(RequestKey key) {
        for (auto entry = keys_.begin(); entry != keys_.end(); ++entry) {
            if (!(*entry == key))
                continue;
            keys_.erase(entry);
            return true;
        }
        return false;
    }

    bool contains(RequestKey key) const {
        for (const auto &entry : keys_)
            if (entry == key)
                return true;
        return false;
    }

    size_t size() const { return keys_.size(); }

  private:
    std::deque<RequestKey> keys_;
};

} // namespace smoothie_control::platform
