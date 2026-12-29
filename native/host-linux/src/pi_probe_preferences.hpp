#pragma once

#include "pi_record_write.hpp"
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <tuple>

namespace smoothie_control::linux_host {

// The owner is a full SHA-256 identity supplied by the machine session, never
// an endpoint chosen by the content pack. A missing record is distinct from an
// unreadable or unrecognised record, which must be preserved.
struct ProbePreferenceRecord {
    std::optional<Bytes> bytes;
    std::optional<PiRecordDirectory::Identity> directory;
};
std::optional<Bytes> encode_probe_preferences(const std::string& owner, const JsonValue::Object& values);
std::optional<JsonValue::Object> decode_probe_preferences(const std::string& owner, const Bytes& record);
Result<ProbePreferenceRecord> read_probe_preferences(const std::string& state_dir, const std::string& owner);
Result<Bytes> save_probe_preferences(const std::string& state_dir, const std::string& owner,
                                    const ProbePreferenceRecord& expected, const JsonValue::Object& values);

// The display thread owns this service. Read and Save may run concurrently
// for different owners. All saves run in order, even after an owner change.
class PiProbePreferences {
public:
    using Read = std::function<Result<ProbePreferenceRecord>(const std::string&, const std::string&)>;
    using Save = std::function<Result<Bytes>(const std::string&, const std::string&,
                                             const ProbePreferenceRecord&, const JsonValue::Object&)>;
    explicit PiProbePreferences(std::string state_dir, Read read = read_probe_preferences,
                                Save save = save_probe_preferences);
    ~PiProbePreferences();
    PiProbePreferences(const PiProbePreferences&) = delete;
    PiProbePreferences& operator=(const PiProbePreferences&) = delete;
    void select(std::string owner);
    // Publish a transient owner so a reconnect or tool change also clears
    // session drafts when no controller can qualify for persistent storage.
    bool session_only(std::uint64_t generation, const MachineSnapshot* snapshot);
    Result<void> write(const JsonValue& value);
    struct Review {
        std::string owner, token;
        JsonValue edit;
        DialogDefinition dialog;
        std::optional<std::string> recovery;
    };
    std::optional<Review> prepare(const JsonValue& edit, const std::string& path, unsigned tool);
    Result<void> confirm(const Review& review, const std::string& choice);
    // The host must obtain an explicit operator decision after displaying both
    // the reloaded values and unsaved edits; this never runs on reconnect.
    Result<void> resolve_review(const std::string& owner, const std::string& review_token, bool apply,
                                const std::string& routine = {});
    bool poll();
    struct Activity {
        bool reading, load_queued, saving, completion_waiting;
        std::size_t queued_saves;
        bool pending() const { return reading || load_queued || saving || completion_waiting || queued_saves; }
    };
    Activity activity() const;
    bool pending() const;
    bool has_unsaved() const;
    JsonValue view() const;
private:
    // Only the writer touches the record once the display queues a save.
    // Each new selection starts with the exact bytes reviewed for that owner.
    struct WriteChain {
        std::optional<ProbePreferenceRecord> expected;
    };
    struct Work {
        bool load = false;
        std::string owner;
        std::uint64_t generation = 0, revision = 0;
        JsonValue::Object values;
        std::shared_ptr<WriteChain> chain{};
    };
    struct Completion {
        Work work;
        Result<ProbePreferenceRecord> result;
    };
    struct Shared;
    void reset_selection(std::string owner);
    void request_load();
    bool enqueue_save(std::uint64_t revision, const JsonValue::Object& values);
    std::string review_token() const;
    static void read_loop(std::shared_ptr<Shared> shared);
    static void save_loop(std::shared_ptr<Shared> shared);
    std::string desired_, owner_, status_ = "Session only";
    using Session = std::tuple<std::uint64_t, U32, MachineSnapshot::ConnectionState, std::optional<unsigned>>;
    std::optional<Session> session_;
    std::optional<std::string> recovering_;
    JsonValue::Object values_;
    std::map<std::string, JsonValue::Object> unsaved_;
    std::set<std::string> session_edits_;
    bool view_changed_ = false;
    std::uint64_t generation_ = 0, revision_ = 0;
    bool retry_ = false, requires_reconnect_ = false, review_required_ = false;
    std::shared_ptr<WriteChain> chain_;
    std::shared_ptr<Shared> shared_;
    std::thread reader_, writer_;
};

} // namespace smoothie_control::linux_host
