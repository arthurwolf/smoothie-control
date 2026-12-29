#include "../src/pi_storage.hpp"
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <limits>
#include <memory>
#include <stdexcept>
#include <thread>

using namespace smoothie_control::linux_host;
using namespace std::chrono_literals;

static PiStorageObservation result(PiStorageWorker& worker) {
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (std::chrono::steady_clock::now() < deadline) {
        if (auto value = worker.take()) return *value;
        std::this_thread::sleep_for(1ms);
    }
    throw std::runtime_error("storage worker did not return");
}

int main(int argc, char** argv) {
    const bool absent_mount = argc == 2 && std::string(argv[1]) == "--expect-unmounted";
    assert(argc == 1 || absent_mount);
    using State = PiStorageObservation::State;
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    assert(storage_capacity(0, 0, 4096, false).state == State::unavailable);
    assert(storage_capacity(1, 0, 0, false).state == State::unavailable);
    assert(storage_capacity(2, 3, 512, false).state == State::unavailable);
    assert(storage_capacity(maximum / 4096 + 1, 0, 4096, false).state == State::unavailable);
    const auto full = storage_capacity(maximum / 4096, 0, 4096, true);
    assert(full.state == State::available && full.total_bytes == maximum - 4095 &&
           full.available_bytes == 0 && full.read_only);
    assert(format_storage_bytes(maximum) == "18.4 EB");
    assert(format_storage_bytes(0) == "0 B");
    assert(format_storage_bytes(999) == "999 B");
    assert(format_storage_bytes(10200) == "10.2 kB");
    assert(format_storage_bytes(999999) == "1.0 MB");
    assert(format_storage_bytes(2800000) == "2.8 MB");
    const auto mounted = observe_pi_storage();
    if (absent_mount) {
        assert(mounted.state == State::unavailable && !mounted.available_bytes && !mounted.total_bytes);
    } else {
        assert(mounted.state == State::available);
        assert(mounted.total_bytes >= mounted.available_bytes && mounted.total_bytes > 0);
    }
    std::mutex mutex;
    std::condition_variable wake;
    bool started = false, release = false;
    PiStorageWorker worker([&] {
        std::unique_lock<std::mutex> lock(mutex);
        started = true;
        wake.notify_one();
        wake.wait(lock, [&] { return release; });
        return PiStorageObservation{PiStorageObservation::State::available, 10000, 3000, true};
    });
    assert(worker.refresh());
    {
        std::unique_lock<std::mutex> lock(mutex);
        assert(wake.wait_for(lock, 2s, [&] { return started; }));
        assert(!worker.refresh());
        release = true;
    }
    wake.notify_one();
    const auto observation = result(worker);
    assert(observation.state == PiStorageObservation::State::available);
    assert(observation.total_bytes == 10000 && observation.available_bytes == 3000 && observation.read_only);
    assert(!worker.take());
    assert(worker.refresh());
    assert(result(worker).available_bytes == 3000);
    PiStorageWorker failed([]() -> PiStorageObservation { throw std::runtime_error("fixture error"); });
    assert(failed.refresh());
    assert(result(failed).state == PiStorageObservation::State::unavailable);
    PiStorageWorker absent([] { return PiStorageObservation{}; });
    assert(absent.refresh());
    assert(result(absent).state == PiStorageObservation::State::unavailable);
    PiStorageWorker no_reader(nullptr);
    assert(!no_reader.refresh());
    struct Gate { std::mutex mutex; std::condition_variable wake; bool started = false, release = false, finished = false; };
    auto gate = std::make_shared<Gate>();
    {
        PiStorageWorker delayed([gate] {
            std::unique_lock<std::mutex> lock(gate->mutex);
            gate->started = true;
            gate->wake.notify_all();
            gate->wake.wait(lock, [&] { return gate->release; });
            gate->finished = true;
            gate->wake.notify_all();
            return PiStorageObservation{};
        });
        assert(delayed.refresh());
        std::unique_lock<std::mutex> lock(gate->mutex);
        assert(gate->wake.wait_for(lock, 2s, [&] { return gate->started; }));
    }
    {
        std::unique_lock<std::mutex> lock(gate->mutex);
        gate->release = true;
        gate->wake.notify_all();
        assert(gate->wake.wait_for(lock, 2s, [&] { return gate->finished; }));
    }
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (gate.use_count() != 1 && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(1ms);
    assert(gate.use_count() == 1);
    return 0;
}
