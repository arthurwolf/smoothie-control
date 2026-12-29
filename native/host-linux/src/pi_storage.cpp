#include "pi_storage.hpp"

#include <fstream>
#include <exception>
#include <iomanip>
#include <limits>
#include <locale>
#include <mutex>
#include <sstream>
#include <fcntl.h>
#include <sys/statvfs.h>
#include <thread>
#include <unistd.h>
#include <utility>

namespace smoothie_control::linux_host {
namespace {
std::string data_mount_id() {
    std::ifstream mountinfo("/proc/self/mountinfo");
    std::string line;
    while (std::getline(mountinfo, line)) {
        std::istringstream fields(line);
        std::string id, parent, device, root, mountpoint;
        if (fields >> id >> parent >> device >> root >> mountpoint && mountpoint == "/data") return id;
    }
    return {};
}
std::string descriptor_mount_id(int fd) {
    std::ifstream info("/proc/self/fdinfo/" + std::to_string(fd));
    std::string key, value;
    while (info >> key >> value) {
        if (key == "mnt_id:") return value;
        std::string rest;
        std::getline(info, rest);
    }
    return {};
}
}

PiStorageObservation observe_pi_storage() {
    const int fd = open("/data", O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return {};
    const auto id = descriptor_mount_id(fd);
    const auto before = data_mount_id();
    struct statvfs value {};
    const int status = fstatvfs(fd, &value);
    const auto after = data_mount_id();
    close(fd);
    if (id.empty() || id != before || id != after || status != 0) return {};
    return storage_capacity(value.f_blocks, value.f_bavail, value.f_frsize, (value.f_flag & ST_RDONLY) != 0);
}

PiStorageObservation storage_capacity(std::uint64_t blocks, std::uint64_t available,
                                      std::uint64_t fragment_bytes, bool read_only) {
    if (!blocks || !fragment_bytes || available > blocks ||
        blocks > std::numeric_limits<std::uint64_t>::max() / fragment_bytes) return {};
    return {PiStorageObservation::State::available, blocks * fragment_bytes,
            available * fragment_bytes, read_only};
}

std::string format_storage_bytes(std::uint64_t bytes) {
    static constexpr const char* units[] = {"B", "kB", "MB", "GB", "TB", "PB", "EB"};
    long double value = bytes;
    std::size_t unit = 0;
    while (value >= 999.95L && unit + 1 < sizeof(units) / sizeof(units[0])) {
        value /= 1000;
        ++unit;
    }
    std::ostringstream out;
    out.imbue(std::locale::classic());
    if (unit) out << std::fixed << std::setprecision(1);
    out << value << ' ' << units[unit];
    return out.str();
}

struct PiStorageWorker::Shared {
    std::mutex mutex;
    bool busy = false;
    std::optional<PiStorageObservation> result;
};

PiStorageWorker::PiStorageWorker(Reader reader) : shared_(std::make_shared<Shared>()), reader_(std::move(reader)) {}

bool PiStorageWorker::refresh() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    if (shared_->busy || !reader_) return false;
    shared_->busy = true;
    shared_->result.reset();
    try {
        std::thread([state = shared_, reader = reader_] {
            PiStorageObservation result;
            try { result = reader(); } catch (...) {}
            std::lock_guard<std::mutex> guard(state->mutex);
            state->result = result;
            state->busy = false;
        }).detach();
    } catch (const std::exception&) {
        shared_->busy = false;
        return false;
    }
    return true;
}

std::optional<PiStorageObservation> PiStorageWorker::take() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    return std::exchange(shared_->result, std::nullopt);
}

} // namespace smoothie_control::linux_host
