#pragma once

#include "sc_platform/audio_pcm.hpp"
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>

namespace smoothie_control::linux_host {

// The sink must check cancellation and return within a bounded time. Neither
// file reads nor audio output may call back into the panel's runtime thread.
class AudioWorker final {
public:
    using Loader = std::function<Result<platform::AudioPcm>(const std::atomic<bool>&)>;
    using Sink = std::function<Result<void>(const platform::AudioPcm&, double, const std::atomic<bool>&)>;
    struct Completion {
        RequestKey key;
        U32 runtime;
        Result<JsonValue> result;
    };

    explicit AudioWorker(Sink sink);
    ~AudioWorker();
    AudioWorker(const AudioWorker&) = delete;
    AudioWorker& operator=(const AudioWorker&) = delete;

    // At most one request, including an uncollected completion, owns the voice.
    Result<void> submit(RequestKey key, U32 runtime, Loader loader, double gain);
    void cancel(RequestKey key, U32 runtime);
    void retire_runtime(U32 runtime);
    bool pending();
    std::optional<Completion> take_completion();

private:
    struct Request {
        RequestKey key;
        U32 runtime;
        Loader loader;
        double gain;
    };
    void run();
    Sink sink_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stopping_ = false;
    bool busy_ = false;
    std::atomic<bool> cancelled_{false};
    std::optional<Request> request_;
    std::optional<std::pair<RequestKey, U32>> current_;
    std::optional<Completion> completion_;
    std::thread thread_;
};

} // namespace smoothie_control::linux_host
