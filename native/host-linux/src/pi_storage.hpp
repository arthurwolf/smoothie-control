#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace smoothie_control::linux_host {

struct PiStorageObservation {
    enum class State { available, unavailable };
    State state = State::unavailable;
    std::uint64_t total_bytes = 0;
    std::uint64_t available_bytes = 0;
    bool read_only = false;
};

// The Pi image stores operator state and programs on its separate /data mount.
// A missing mount must not be reported as capacity on the root filesystem.
PiStorageObservation observe_pi_storage();
PiStorageObservation storage_capacity(std::uint64_t blocks, std::uint64_t available,
                                      std::uint64_t fragment_bytes, bool read_only);
std::string format_storage_bytes(std::uint64_t bytes);

// One outstanding read at a time; a stuck filesystem cannot block the panel
// or its shutdown. A worker retains only its shared result state after shutdown.
class PiStorageWorker final {
public:
    using Reader = std::function<PiStorageObservation()>;
    explicit PiStorageWorker(Reader reader = observe_pi_storage);
    PiStorageWorker(const PiStorageWorker&) = delete;
    PiStorageWorker& operator=(const PiStorageWorker&) = delete;
    bool refresh();
    std::optional<PiStorageObservation> take();
private:
    struct Shared;
    std::shared_ptr<Shared> shared_;
    Reader reader_;
};

} // namespace smoothie_control::linux_host
