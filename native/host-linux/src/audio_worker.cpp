#include "audio_worker.hpp"
#include <cmath>
#include <exception>
#include <utility>

namespace smoothie_control::linux_host {

AudioWorker::AudioWorker(Sink sink) : sink_(std::move(sink)), thread_(&AudioWorker::run, this) {}

AudioWorker::~AudioWorker() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        cancelled_.store(true);
    }
    wake_.notify_one();
    thread_.join();
}

Result<void> AudioWorker::submit(RequestKey key, U32 runtime, Loader loader, double gain) {
    if (!loader || !sink_ || !std::isfinite(gain) || gain < 0 || gain > 1)
        return Result<void>::failure(sc_error("sound_request_invalid", "Invalid audio loader, sink or gain"));
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopping_ || busy_) return Result<void>::failure(sc_error("audio_busy", "One bounded voice supported"));
        cancelled_.store(false);
        request_ = Request{key, runtime, std::move(loader), gain};
        current_ = std::make_pair(key, runtime);
        busy_ = true;
    }
    wake_.notify_one();
    return Result<void>::success();
}

void AudioWorker::cancel(RequestKey key, U32 runtime) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_ && current_->first == key && current_->second == runtime) cancelled_.store(true);
}

void AudioWorker::retire_runtime(U32 runtime) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (current_ && current_->second == runtime) cancelled_.store(true);
}

bool AudioWorker::pending() {
    std::lock_guard<std::mutex> lock(mutex_);
    return busy_;
}

std::optional<AudioWorker::Completion> AudioWorker::take_completion() {
    std::lock_guard<std::mutex> lock(mutex_);
    auto result = std::move(completion_);
    if (result) {
        completion_.reset();
        current_.reset();
        busy_ = false;
    }
    return result;
}

void AudioWorker::run() {
    for (;;) {
        std::optional<Request> request;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [&] { return stopping_ || request_.has_value(); });
            if (stopping_) return;
            request = std::move(request_);
            request_.reset();
        }
        auto result = Result<JsonValue>::failure(sc_error("cancelled", "Sound cancelled"));
        try {
            if (!cancelled_.load()) {
                auto pcm = request->loader(cancelled_);
                if (!pcm.ok) result = Result<JsonValue>::failure(std::move(pcm.error));
                else if (!cancelled_.load()) {
                    auto played = sink_(pcm.value, request->gain, cancelled_);
                    if (!played.ok) result = Result<JsonValue>::failure(std::move(played.error));
                    else if (!cancelled_.load()) result = Result<JsonValue>::success(JsonValue{});
                }
            }
        } catch (const std::exception&) {
            result = Result<JsonValue>::failure(sc_error("resource_limit", "Audio operation failed"));
        } catch (...) {
            result = Result<JsonValue>::failure(sc_error("audio_failed", "Audio operation failed"));
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopping_) return;
        if (cancelled_.load()) result = Result<JsonValue>::failure(sc_error("cancelled", "Sound cancelled"));
        completion_ = Completion{request->key, request->runtime, std::move(result)};
    }
}

} // namespace smoothie_control::linux_host
