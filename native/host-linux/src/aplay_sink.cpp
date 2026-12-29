#include "aplay_sink.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
namespace smoothie_control::linux_host {
namespace {
using Clock = std::chrono::steady_clock;
Result<void> failure(const char* code, const char* message) {
    return Result<void>::failure(sc_error(code, message));
}
// Only the child created by this request is signalled and reaped.
void stop_child(pid_t child) {
    int status;
    auto reaped = [&] {
        pid_t result;
        do { result = ::waitpid(child, &status, WNOHANG); } while (result < 0 && errno == EINTR);
        return result != 0;
    };
    if (reaped()) return;
    ::kill(child, SIGTERM);
    const auto deadline = Clock::now() + std::chrono::milliseconds(300);
    while (Clock::now() < deadline) {
        if (reaped()) return;
        ::poll(nullptr, 0, 20);
    }
    ::kill(child, SIGKILL);
    while (::waitpid(child, &status, 0) < 0 && errno == EINTR) {}
}
}

Result<void> play_with_aplay(const platform::AudioPcm& pcm, double gain,
                             const std::atomic<bool>& cancelled, const std::string& executable,
                             const std::string& device) {
    if (pcm.channels < 1 || pcm.channels > 2 || pcm.rate < 8000 || pcm.rate > 48000 ||
        !pcm.frames || pcm.frames > std::uint64_t(pcm.rate) * 10 ||
        pcm.samples.size() != pcm.frames * pcm.channels || !std::isfinite(gain) || gain < 0 || gain > 1 ||
        executable.empty() || executable.front() != '/' || device.empty() || device.size() > 128)
        return failure("sound_request_invalid", "Invalid bounded PCM request");
    if (cancelled.load()) return failure("cancelled", "Sound cancelled");
    int sockets[2];
    if (::socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sockets) != 0)
        return failure("audio_unavailable", "Cannot create audio connection");
    const int flags = ::fcntl(sockets[0], F_GETFL);
    if (flags < 0 || ::fcntl(sockets[0], F_SETFL, flags | O_NONBLOCK) < 0 || sockets[1] < 3) {
        ::close(sockets[0]); ::close(sockets[1]);
        return failure("audio_unavailable", "Cannot configure audio connection");
    }
    const auto rate = std::to_string(pcm.rate), channels = std::to_string(pcm.channels);
    const char* arguments[] = {executable.c_str(), "-q", "-N", "-t", "raw", "-f", "S16_LE", "-r", rate.c_str(),
                               "-c", channels.c_str(), "-D", device.c_str(), nullptr};
    posix_spawn_file_actions_t actions;
    int rc = posix_spawn_file_actions_init(&actions);
    const bool actions_ready = rc == 0;
    if (actions_ready) {
        rc = posix_spawn_file_actions_adddup2(&actions, sockets[1], STDIN_FILENO);
        if (!rc) rc = posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
        if (!rc) rc = posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
        if (!rc) rc = posix_spawn_file_actions_addclosefrom_np(&actions, 3);
    }
    pid_t child = -1;
    if (!rc) rc = ::posix_spawn(&child, executable.c_str(), &actions, nullptr,
                                 const_cast<char* const*>(arguments), environ);
    if (actions_ready) posix_spawn_file_actions_destroy(&actions);
    ::close(sockets[1]);
    if (rc) { ::close(sockets[0]); return failure("audio_unavailable", "Cannot start audio player"); }
    const auto deadline = Clock::now() + std::chrono::milliseconds(3000 + (1000 * pcm.frames / pcm.rate));
    std::size_t sample = 0;
    bool sent = true;
    std::array<unsigned char, 2048> bytes{};
    while (sample < pcm.samples.size() && !cancelled.load() && Clock::now() < deadline) {
        const auto count = std::min(bytes.size() / 2, pcm.samples.size() - sample);
        for (std::size_t i = 0; i < count; ++i) {
            const auto value = static_cast<std::uint16_t>(static_cast<std::int16_t>(pcm.samples[sample + i] * gain));
            bytes[i * 2] = value & 0xff;
            bytes[i * 2 + 1] = value >> 8;
        }
        std::size_t offset = 0;
        while (offset < count * 2 && !cancelled.load() && Clock::now() < deadline) {
            const auto written = ::send(sockets[0], bytes.data() + offset, count * 2 - offset, MSG_NOSIGNAL);
            if (written > 0) { offset += static_cast<std::size_t>(written); continue; }
            if (written < 0 && errno == EINTR) continue;
            if (written < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
                pollfd fd{sockets[0], POLLOUT, 0};
                if (::poll(&fd, 1, 50) >= 0 || errno == EINTR) continue;
            }
            sent = false; break;
        }
        if (!sent || offset != count * 2) break;
        sample += count;
    }
    ::shutdown(sockets[0], SHUT_WR);
    ::close(sockets[0]);
    if (cancelled.load() || !sent || sample != pcm.samples.size()) {
        stop_child(child);
        return cancelled.load() ? failure("cancelled", "Sound cancelled") :
            failure("audio_write_failed", "Audio player did not accept the sound");
    }
    int status = 0;
    while (!cancelled.load() && Clock::now() < deadline) {
        const auto result = ::waitpid(child, &status, WNOHANG);
        if (result == child)
            return WIFEXITED(status) && WEXITSTATUS(status) == 0 ? Result<void>::success() :
                failure("audio_unavailable", "Audio player could not play the sound");
        if (result < 0 && errno != EINTR) return failure("audio_failed", "Cannot collect audio player result");
        ::poll(nullptr, 0, 20);
    }
    stop_child(child);
    return cancelled.load() ? failure("cancelled", "Sound cancelled") :
        failure("audio_timeout", "Audio output did not finish in time");
}
}
