#include "../src/audio_worker.hpp"
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <mutex>
#include <thread>

using namespace smoothie_control;
using namespace smoothie_control::linux_host;
using namespace std::chrono_literals;

static AudioWorker::Completion completion(AudioWorker& worker) {
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (std::chrono::steady_clock::now() < deadline) {
        if (auto result = worker.take_completion()) return std::move(*result);
        std::this_thread::yield();
    }
    std::abort();
}
int main() {
    std::mutex mutex;
    std::condition_variable changed;
    bool started = false, proceed = false;
    AudioWorker worker([&](const platform::AudioPcm& pcm, double gain, const std::atomic<bool>& cancel) {
        assert(pcm.frames == 2205 && gain == 0.5);
        std::unique_lock<std::mutex> lock(mutex);
        started = true;
        changed.notify_one();
        changed.wait_for(lock, 2s, [&] { return proceed; });
        if (cancel.load()) return Result<void>::failure(sc_error("cancelled", "cancelled"));
        return Result<void>::success();
    });
    const auto loader = [](const std::atomic<bool>&) { return platform::make_tone_pcm(Tone{440, 100}); };
    assert(!worker.pending());
    assert(worker.submit({1,1}, 7, loader, 0.5).ok);
    assert(worker.pending());
    {
        std::unique_lock<std::mutex> lock(mutex);
        assert(changed.wait_for(lock, 2s, [&] { return started; }));
    }
    assert(!worker.submit({1,2}, 7, loader, 0.5).ok);
    worker.cancel({1,1}, 8); // A retired runtime must not cancel a different one.
    {
        std::lock_guard<std::mutex> lock(mutex);
        proceed = true;
    }
    changed.notify_one();
    auto first = completion(worker);
    assert(first.key == (RequestKey{1,1}) && first.runtime == 7 && first.result.ok);
    assert(!worker.pending());
    {
        std::lock_guard<std::mutex> lock(mutex);
        started = false;
        proceed = false;
    }
    assert(worker.submit({1,2}, 8, loader, 0.5).ok);
    {
        std::unique_lock<std::mutex> lock(mutex);
        assert(changed.wait_for(lock, 2s, [&] { return started; }));
    }
    worker.retire_runtime(8);
    {
        std::lock_guard<std::mutex> lock(mutex);
        proceed = true;
    }
    changed.notify_one();
    auto second = completion(worker);
    assert(!second.result.ok && second.result.error.code == "cancelled");
    assert(!worker.pending());
    assert(!worker.submit({1,3}, 8, loader, -1).ok);
}
