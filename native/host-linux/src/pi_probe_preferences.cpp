#include "pi_record_write.hpp"
#include "pi_probe_preferences.hpp"
#include "pi_probe_owner.hpp"
#include <smoothie_control/probe_settings.hpp>

#include <algorithm>
#include <iterator>
#include <utility>

namespace smoothie_control::linux_host {
namespace {
using ReadResult = Result<ProbePreferenceRecord>;
using SaveResult = Result<Bytes>;
constexpr std::size_t max_record = 8192;
constexpr std::uint8_t record_header[] = {'S', 'C', 'P', 'B', 1};

std::uint32_t checksum(const Bytes& bytes, std::size_t length) {
    std::uint32_t crc = 0xffffffffu;
    for (std::size_t i = 0; i < length; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}
bool valid_owner(const std::string& owner) {
    if (owner.size() != 64) return false;
    for (char c : owner) if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}
std::string filename(const std::string& owner) { return "probe-" + owner + ".bin"; }
bool requires_reload(const std::string& code) {
    return code == "probe_settings_changed" || code == "probe_settings_durability_unknown" ||
           code == "probe_settings_verify_failed" || code == "probe_settings_invalid" ||
           code == "probe_settings_unreadable" || code == "probe_settings_unavailable" ||
           code == "probe_settings_outcome_unknown";
}

ReadResult read_at(const PiRecordDirectory& directory, const std::string& owner) {
    ProbePreferenceRecord record;
    record.directory = directory.identity();
    if (!record.directory || !directory.read(filename(owner).c_str(), record.bytes, max_record))
        return ReadResult::failure(sc_error("probe_settings_unreadable", "Could not read probe preferences"));
    if (record.bytes && !decode_probe_preferences(owner, *record.bytes))
        return ReadResult::failure(sc_error("probe_settings_invalid", "Preserving unrecognized probe preferences"));
    return ReadResult::success(std::move(record));
}
}

std::optional<Bytes> encode_probe_preferences(const std::string& owner, const JsonValue::Object& values) {
    if (!valid_owner(owner)) return {};
    const auto body = probe_settings::encode(owner, values);
    if (!body || body->size() > max_record - sizeof record_header - 4) return {};
    Bytes record(std::begin(record_header), std::end(record_header));
    record.insert(record.end(), body->begin(), body->end());
    auto crc = checksum(record, record.size());
    for (unsigned i = 0; i < 4; ++i, crc >>= 8) record.push_back(static_cast<std::uint8_t>(crc));
    return record;
}

std::optional<JsonValue::Object> decode_probe_preferences(const std::string& owner, const Bytes& record) {
    constexpr std::size_t header_size = sizeof record_header;
    if (record.size() < header_size + 4 || record.size() > max_record ||
        !std::equal(std::begin(record_header), std::end(record_header), record.begin())) return std::nullopt;
    const auto end = record.size() - 4;
    std::uint32_t expected = 0;
    for (unsigned i = 0; i < 4; ++i) expected |= std::uint32_t(record[end + i]) << (8 * i);
    if (checksum(record, end) != expected) return std::nullopt;
    return probe_settings::decode(owner, Bytes(record.begin() + header_size, record.begin() + end));
}

ReadResult read_probe_preferences(const std::string& state_dir, const std::string& owner) {
    if (!valid_owner(owner)) return ReadResult::failure(sc_error("probe_settings_owner_invalid", "Probe preference owner is invalid"));
    PiRecordDirectory directory(state_dir);
    auto result = read_at(directory, owner);
    if (result.ok && result.value.directory != PiRecordDirectory(state_dir).identity())
        return ReadResult::failure(sc_error("probe_settings_changed", "Probe settings storage changed"));
    return result;
}

SaveResult save_probe_preferences(const std::string& state_dir, const std::string& owner,
                                  const ProbePreferenceRecord& expected, const JsonValue::Object& values) {
    if (!valid_owner(owner)) return SaveResult::failure(sc_error("probe_settings_owner_invalid", "Probe preference owner is invalid"));
    const auto encoded = encode_probe_preferences(owner, values);
    if (!encoded)
        return SaveResult::failure(sc_error("probe_settings_invalid", "Check probe preferences"));
    PiRecordDirectory directory(state_dir);
    if (!expected.directory || directory.identity() != expected.directory)
        return SaveResult::failure(sc_error("probe_settings_changed", "Probe settings storage changed"));
    if (!directory.lock())
        return SaveResult::failure(sc_error("probe_settings_busy", "Probe settings are being saved"));
    const auto existing = read_at(directory, owner);
    if (!existing.ok) return SaveResult::failure(existing.error);
    if (existing.value.bytes != expected.bytes || PiRecordDirectory(state_dir).identity() != expected.directory)
        return SaveResult::failure(sc_error("probe_settings_changed", "Probe preferences changed elsewhere"));
    if (existing.value.bytes == encoded) return SaveResult::success(*encoded);
    const auto publication = publish_pi_record(directory.fd(), filename(owner), *encoded);
    const bool published = publication != Publication::failed;
    const bool durable = publication == Publication::durable;
    const auto verified = durable ? read_at(directory, owner) : ReadResult{};
    if (!published) return SaveResult::failure(sc_error("probe_settings_write_failed", "Could not save probe preferences"));
    if (!durable) return SaveResult::failure(sc_error("probe_settings_durability_unknown", "Probe preferences were written but durability is unknown"));
    if (!verified.ok || verified.value.bytes != encoded ||
        PiRecordDirectory(state_dir).identity() != expected.directory)
        return SaveResult::failure(sc_error("probe_settings_verify_failed", "Probe preferences were written but could not be verified"));
    return SaveResult::success(*encoded);
}

struct PiProbePreferences::Shared {
    Shared(std::string directory, Read reader, Save writer)
        : state_dir(std::move(directory)), read(std::move(reader)), save(std::move(writer)) {}
    std::string state_dir;
    Read read;
    Save save;
    std::mutex mutex;
    std::condition_variable ready;
    std::deque<Work> saves;
    std::optional<Work> load;
    std::optional<Completion> completion;
    std::uint64_t selection = 0;
    std::string saving;
    bool stopping = false, reading = false;

    bool can_read() const {
        if (!load || saving == load->owner) return false;
        // A reconnect must observe all earlier writes for this owner, even
        // those queued behind a different controller's slow publication.
        return std::none_of(saves.begin(), saves.end(), [&](const Work& save) {
            return save.owner == load->owner;
        });
    }

    void complete(Work work, ReadResult result) {
        if (!stopping && work.generation == selection)
            completion = Completion{std::move(work), std::move(result)};
    }
};

PiProbePreferences::PiProbePreferences(std::string state_dir, Read read, Save save)
    : shared_(std::make_shared<Shared>(std::move(state_dir), std::move(read), std::move(save))),
      reader_(&PiProbePreferences::read_loop, shared_) {
    try {
        writer_ = std::thread(&PiProbePreferences::save_loop, shared_);
    } catch (...) {
        { std::lock_guard<std::mutex> lock(shared_->mutex); shared_->stopping = true; }
        shared_->ready.notify_all();
        reader_.join(); // No work can have been submitted before construction.
        throw;
    }
}

PiProbePreferences::~PiProbePreferences() {
    { std::lock_guard<std::mutex> lock(shared_->mutex); shared_->stopping = true; }
    shared_->ready.notify_all();
    // An unresponsive filesystem must not hold shutdown. The writer drains
    // accepted saves while the process lives. No queued reads are needed.
    reader_.detach();
    writer_.detach();
}

void PiProbePreferences::request_load() {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    shared_->selection = generation_;
    shared_->completion.reset();
    shared_->load.reset();
    if (!desired_.empty()) {
        shared_->load = Work{true, desired_, generation_, ++revision_, {}};
        shared_->ready.notify_all();
    }
}

bool PiProbePreferences::enqueue_save(std::uint64_t revision, const JsonValue::Object& values) {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    if (shared_->stopping || !chain_) return false;
    auto& queue = shared_->saves;
    const bool replace = !queue.empty() && queue.back().generation == generation_;
    if (!replace && queue.size() >= 64) return false;
    Work work{false, owner_, generation_, revision, values, chain_};
    if (replace) queue.back() = std::move(work);
    else queue.push_back(std::move(work));
    shared_->ready.notify_all();
    return true;
}

void PiProbePreferences::select(std::string owner) {
    if (!session_ && owner == desired_) return;
    reset_selection(std::move(owner));
}

bool PiProbePreferences::session_only(std::uint64_t generation, const MachineSnapshot* snapshot) {
    using Connection = MachineSnapshot::ConnectionState;
    const auto connection = snapshot ? snapshot->connection_state : Connection::disconnected;
    const auto tool = connection == Connection::connected ? probe_tool_index(*snapshot) : std::nullopt;
    const Session next{generation, snapshot ? snapshot->session_id : 0, connection, tool};
    const bool changed = !session_ || *session_ != next;
    if (changed) {
        reset_selection({});
        session_ = next;
    }
    const char* status = connection != Connection::connected ? "Session only · no connection" :
        !generation ? "Session only · controller unverified" :
        !probe_feedback_available(*snapshot) ? "Session only · probing unavailable" :
        !tool ? "Session only · no current tool reading" : "Session only · tool binding unverified";
    if (!changed && status_ == status) return false;
    status_ = status;
    return true;
}

void PiProbePreferences::reset_selection(std::string owner) {
    ++generation_;
    session_.reset();
    recovering_.reset();
    desired_ = std::move(owner);
    owner_.clear(); values_.clear(); chain_.reset();
    session_edits_.clear();
    view_changed_ = false;
    retry_ = false; requires_reconnect_ = false; review_required_ = false;
    status_ = desired_.empty() ? "Session only" : "Loading preferences";
    request_load();
}

Result<void> PiProbePreferences::write(const JsonValue& value) {
    const auto* fields = std::get_if<JsonValue::Object>(&value.data);
    if (!fields) return Result<void>::failure(sc_error("probe_settings_invalid", "Check probe preferences"));
    const auto owner = fields->find("owner"), routine = fields->find("routine"), values = fields->find("values"), numeric = fields->find("numeric");
    if (owner == fields->end() || routine == fields->end() || values == fields->end() || numeric == fields->end())
        return Result<void>::failure(sc_error("probe_settings_invalid", "Check probe preferences"));
    const auto* submitted_owner = std::get_if<std::string>(&owner->second.data);
    const auto* key = std::get_if<std::string>(&routine->second.data);
    const auto* preferences = std::get_if<JsonValue::Object>(&values->second.data);
    if (!submitted_owner || !key || !preferences || !std::holds_alternative<bool>(numeric->second.data) ||
        !probe_settings::routine_key(*key) || !probe_settings::allowed(*preferences))
        return Result<void>::failure(sc_error("probe_settings_invalid", "Check probe preferences"));
    if (owner_.empty() && retry_ && *submitted_owner == "retry:" + desired_) {
        retry_ = false; status_ = "Loading preferences"; request_load();
        return Result<void>::success();
    }
    if (owner_.empty() || *submitted_owner != owner_)
        return Result<void>::failure(sc_error("probe_settings_unavailable", "Session only"));
    if (requires_reconnect_)
        return Result<void>::failure(sc_error("probe_settings_reload_required", "Reconnect to reload probe preferences"));
    if (review_required_ || recovering_)
        return Result<void>::failure(sc_error("probe_settings_review_required", "Review unsaved probe preferences first"));
    if (!unsaved_.count(owner_) && unsaved_.size() >= 8)
        return Result<void>::failure(sc_error("probe_settings_busy", "Review unsaved preferences for another controller first"));
    auto next = values_;
    if (preferences->empty()) next.erase(*key); else next[*key] = *preferences;
    if (!probe_settings::encode(owner_, next))
        return Result<void>::failure(sc_error("probe_settings_invalid", "Check probe preferences"));
    const auto revision = revision_ + 1;
    if (!enqueue_save(revision, next))
        return Result<void>::failure(sc_error("probe_settings_busy", "Probe settings are busy"));
    unsaved_[owner_][*key] = *preferences;
    session_edits_.erase(*key);
    revision_ = revision; values_ = std::move(next); retry_ = false; status_ = "Saving";
    return Result<void>::success();
}

std::string PiProbePreferences::review_token() const {
    return std::to_string(generation_) + ":" + std::to_string(revision_);
}

namespace {
std::string describe_fields(const probe::Descriptor& routine, const JsonValue::Object& fields) {
    if (fields.empty()) return "defaults";
    static const std::map<std::string, std::string> labels{
        {"double", "Double touch"}, {"progressive", "Progressive search"},
        {"protected", "Protected positioning"}, {"measure", "Measure only"},
        {"check", "Tolerance check"}, {"history", "Keep history"}, {"uncertainty", "Show uncertainty"},
        {"reads", "Readings"}, {"slow", "Slow feed"}, {"spread", "Maximum spread"},
        {"tolerance", "Tolerance ±"}};
    const auto quantity = probe::primary_quantity(routine.routine);
    std::string text;
    for (const auto& [key, value] : fields) {
        if (!text.empty()) text += "\n";
        text += key == "target" ? std::string(quantity.name) + " target " : labels.at(key) + " ";
        if (const auto* flag = std::get_if<bool>(&value.data)) text += *flag ? "on" : "off";
        else {
            auto number = std::to_string(std::get<double>(value.data));
            while (number.back() == '0') number.pop_back();
            if (number.back() == '.') number.pop_back();
            text += number;
            if (key == "slow") text += " mm/min";
            else if (key == "spread") text += " mm";
            else if (key == "tolerance" || key == "target") text += quantity.degrees ? "°" : " mm";
        }
    }
    return text;
}
}

std::optional<PiProbePreferences::Review> PiProbePreferences::prepare(
        const JsonValue& edit, const std::string& path, unsigned tool) {
    const auto* request = std::get_if<JsonValue::Object>(&edit.data);
    if (!request || desired_.empty() || requires_reconnect_ || recovering_ || tool > 255 ||
        !request->count("owner") || !request->count("routine") || !request->count("values") ||
        !request->count("numeric") || !std::holds_alternative<bool>(request->at("numeric").data)) return {};
    const auto* id = std::get_if<std::string>(&request->at("owner").data);
    const auto* routine = std::get_if<std::string>(&request->at("routine").data);
    const auto* fields = std::get_if<JsonValue::Object>(&request->at("values").data);
    const bool reload = owner_.empty() && retry_;
    if (!id || *id != (reload ? "retry:" + desired_ : owner_) ||
        (!reload && owner_.empty()) || !routine || !probe_settings::routine_key(*routine) ||
        path != "shared/machine-v1/probing/" + routine->substr(2) + "_extra.yaml" ||
        !fields || !probe_settings::allowed(*fields)) return {};
    DialogDefinition dialog{"pi_probe_save", "Probe settings for tool " + std::to_string(tool),
                            {{"cancel", "Cancel"}}, true, {}};
    std::optional<std::string> recovery;
    if (reload) {
        dialog.text += "\nReload preferences from storage?";
        dialog.choices.push_back({"save", "Reload"});
    } else if (review_required_) {
        // A full catalogue of drafts can exceed the renderer's text bound.
        // Each choice affects only the routine whose two records are shown.
        const auto& drafts = unsaved_.at(owner_);
        if (drafts.empty()) return {};
        recovery = drafts.count(*routine) ? *routine : drafts.begin()->first;
        const auto* descriptor = probe::find(recovery->substr(2));
        if (!descriptor) return {};
        const auto prior = values_.find(*recovery);
        dialog.text += "\n" + std::string(descriptor->title) + " · earlier edits";
        if (drafts.size() > 1) dialog.text += "\nOther routines awaiting review · " + std::to_string(drafts.size() - 1);
        dialog.text += "\nStored\n" + (prior == values_.end() ? std::string("defaults") :
            describe_fields(*descriptor, std::get<JsonValue::Object>(prior->second.data))) +
            "\nUnsaved\n" + describe_fields(*descriptor, std::get<JsonValue::Object>(drafts.at(*recovery).data));
        dialog.choices.push_back({"discard", "Keep stored"});
        dialog.choices.push_back({"save", "Apply edits"});
    } else {
        // The core has already changed the on-screen draft. A previously
        // acknowledged save no longer describes it, even if the dialog closes.
        if (session_edits_.insert(*routine).second) view_changed_ = true;
        const auto* descriptor = probe::find(routine->substr(2));
        dialog.text += "\n" + std::string(descriptor->title) + "\n" + describe_fields(*descriptor, *fields);
        dialog.choices.push_back({"save", "Save"});
    }
    if (dialog.text.size() > 4096) return {};
    return Review{desired_, review_token(), edit, std::move(dialog), std::move(recovery)};
}

Result<void> PiProbePreferences::confirm(const Review& review, const std::string& choice) {
    if (desired_ == review.owner && review.token == review_token() && review.recovery.has_value() == review_required_) {
        if (review_required_ && (choice == "save" || choice == "discard"))
            return resolve_review(review.owner, review.token, choice == "save", *review.recovery);
        if (choice == "save") return write(review.edit);
    }
    return Result<void>::failure(sc_error("probe_settings_review_unavailable", "Review probe settings again"));
}

Result<void> PiProbePreferences::resolve_review(const std::string& owner, const std::string& token, bool apply,
                                               const std::string& routine) {
    const auto drafts = unsaved_.find(owner);
    if (owner.empty() || owner != owner_ || !review_required_ || requires_reconnect_ || drafts == unsaved_.end() ||
        recovering_ || token != review_token() || (routine.empty() && drafts->second.size() != 1) ||
        (!routine.empty() && !drafts->second.count(routine)))
        return Result<void>::failure(sc_error("probe_settings_review_unavailable", "Probe preference review is no longer available"));
    const auto key = routine.empty() ? drafts->second.begin()->first : routine;
    if (!apply) {
        ++revision_;
        drafts->second.erase(key);
        review_required_ = !drafts->second.empty();
        if (!review_required_) unsaved_.erase(drafts);
        status_ = review_required_ ? "Review unsaved preferences" : "Ready";
        retry_ = false;
        return Result<void>::success();
    }
    auto next = values_;
    const auto* value = std::get_if<JsonValue::Object>(&drafts->second.at(key).data);
    if (!value) return Result<void>::failure(sc_error("probe_settings_invalid", "Check unsaved probe preferences"));
    if (value->empty()) next.erase(key); else next[key] = *value;
    if (!probe_settings::encode(owner_, next))
        return Result<void>::failure(sc_error("probe_settings_invalid", "Check unsaved probe preferences"));
    const auto revision = revision_ + 1;
    if (!enqueue_save(revision, next))
        return Result<void>::failure(sc_error("probe_settings_busy", "Probe settings are busy"));
    revision_ = revision; recovering_ = key; review_required_ = false; retry_ = false; status_ = "Saving";
    return Result<void>::success();
}

bool PiProbePreferences::poll() {
    const bool changed = std::exchange(view_changed_, false);
    std::optional<Completion> done;
    { std::lock_guard<std::mutex> lock(shared_->mutex); done.swap(shared_->completion); }
    if (!done || done->work.generation != generation_) return changed;
    if (done->work.load) {
        if (!done->result.ok) { owner_.clear(); status_ = "Load failed"; retry_ = true; }
        else {
            JsonValue::Object loaded;
            if (done->result.value.bytes) {
                auto decoded = decode_probe_preferences(desired_, *done->result.value.bytes);
                if (!decoded) { owner_.clear(); status_ = "Load failed"; retry_ = true; return true; }
                loaded = std::move(*decoded);
            }
            chain_ = std::make_shared<WriteChain>();
            chain_->expected = std::move(done->result.value);
            owner_ = desired_; values_ = std::move(loaded);
            review_required_ = unsaved_.count(owner_) != 0;
            status_ = review_required_ ? "Review unsaved preferences" : "Ready"; retry_ = false;
        }
        return true;
    }
    if (done->work.revision != revision_) return changed;
    if (!done->result.ok) requires_reconnect_ = requires_reload(done->result.error.code);
    if (recovering_) {
        auto& drafts = unsaved_.at(owner_);
        if (done->result.ok) {
            drafts.erase(*recovering_);
            values_ = std::move(done->work.values);
        }
        recovering_.reset();
        review_required_ = !drafts.empty() && !requires_reconnect_;
    }
    if (done->result.ok) {
        if (!review_required_) unsaved_.erase(owner_);
        status_ = review_required_ ? "Review unsaved preferences" : "Saved";
    }
    else if (done->result.error.code == "probe_settings_changed")
        status_ = "Storage changed. Reconnect to review unsaved edits";
    else if (requires_reconnect_) status_ = "Save outcome unknown. Reconnect to review unsaved edits";
    else status_ = "Save failed; changes remain in session";
    retry_ = !done->result.ok && !requires_reconnect_;
    return true;
}

PiProbePreferences::Activity PiProbePreferences::activity() const {
    std::lock_guard<std::mutex> lock(shared_->mutex);
    return {shared_->reading, shared_->load.has_value(), !shared_->saving.empty(),
            shared_->completion.has_value(), shared_->saves.size()};
}

bool PiProbePreferences::pending() const { return activity().pending(); }

bool PiProbePreferences::has_unsaved() const { return !unsaved_.empty() || !session_edits_.empty(); }

JsonValue PiProbePreferences::view() const {
    const auto drafts = unsaved_.find(owner_);
    // Only the presentation gets this token. It is never a filename or an
    // accepted edit owner, and it cannot collide with a SHA-256 identity.
    const auto displayed = recovering_ ? std::string{} : session_ ? "session:" + std::to_string(generation_) :
        owner_.empty() && retry_ ? "retry:" + desired_ : owner_;
    const bool local_edits = !session_edits_.empty() && !requires_reconnect_ && !retry_ && !review_required_;
    return JsonValue::Object{{"owner", displayed},
                             {"status", local_edits ? "Session edits not saved" : status_},
                             {"retry", retry_ || review_required_ || local_edits}, {"values", values_}, {"pending", pending()},
                             {"unsaved_present", has_unsaved()},
                             {"review_required", review_required_},
                             {"review_token", review_required_ ? review_token() : std::string{}},
                             {"unsaved", drafts == unsaved_.end() ? JsonValue::Object{} : drafts->second}};
}

void PiProbePreferences::read_loop(std::shared_ptr<Shared> shared) {
    for (;;) {
        Work work;
        {
            std::unique_lock<std::mutex> lock(shared->mutex);
            shared->ready.wait(lock, [&] { return shared->stopping || shared->can_read(); });
            if (shared->stopping) return;
            work = std::move(*shared->load);
            shared->load.reset();
            shared->reading = true;
        }
        ReadResult result;
        try {
            result = shared->read(shared->state_dir, work.owner);
        } catch (...) {
            result = ReadResult::failure(sc_error("probe_settings_outcome_unknown", "Probe storage outcome is unknown"));
        }
        std::lock_guard<std::mutex> lock(shared->mutex);
        shared->reading = false;
        shared->complete(std::move(work), std::move(result));
    }
}

void PiProbePreferences::save_loop(std::shared_ptr<Shared> shared) {
    for (;;) {
        Work work;
        {
            std::unique_lock<std::mutex> lock(shared->mutex);
            shared->ready.wait(lock, [&] { return shared->stopping || !shared->saves.empty(); });
            if (shared->saves.empty()) return;
            work = std::move(shared->saves.front());
            shared->saves.pop_front();
            shared->saving = work.owner;
        }
        auto& expected = work.chain->expected;
        ReadResult result;
        try {
            if (!expected) {
                result = ReadResult::failure(sc_error("probe_settings_unavailable", "Probe preferences must be reloaded"));
            } else {
                auto saved = shared->save(shared->state_dir, work.owner, *expected, work.values);
                if (saved.ok) {
                    expected->bytes = std::move(saved.value);
                    result = ReadResult::success(*expected);
                } else {
                    if (requires_reload(saved.error.code)) expected.reset();
                    result = ReadResult::failure(std::move(saved.error));
                }
            }
        } catch (...) {
            expected.reset();
            result = ReadResult::failure(sc_error("probe_settings_outcome_unknown", "Probe storage outcome is unknown"));
        }
        {
            std::lock_guard<std::mutex> lock(shared->mutex);
            shared->saving.clear();
            shared->complete(std::move(work), std::move(result));
        }
        shared->ready.notify_all();
    }
}
} // namespace smoothie_control::linux_host
