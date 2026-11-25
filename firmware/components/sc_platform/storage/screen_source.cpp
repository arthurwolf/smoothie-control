// ScreenSource (plan Task 4.6): see screen_source.hpp.
#include "sc_platform/screen_source.hpp"
#include <algorithm>
#include <atomic>

namespace smoothie_control::platform {
namespace {
constexpr std::string_view kOverridesDirectory = "data/screens/overrides";
size_t root_index(ContentRoot root) { return std::min<size_t>(size_t(root), 2); }
std::string hex(const std::array<uint8_t, 32>& digest) {
    static const char digits[] = "0123456789abcdef";
    std::string out;
    out.reserve(64);
    for (const auto byte : digest) {
        out.push_back(digits[byte >> 4]);
        out.push_back(digits[byte & 15]);
    }
    return out;
}
// The built-in system screens are bound to screen.*; the host fills it (plan §3.6).
std::shared_ptr<const ScreenDefinition> with_state(const std::shared_ptr<const ScreenDefinition>& screen,
                                                   const smoothie_control::ContentPath& name,
                                                   const std::vector<CompileDiagnostic>* diagnostics) {
    auto copy = std::make_shared<ScreenDefinition>(*screen);
    copy->state_defaults["screen_name"] = JsonValue(std::string(name));
    if (diagnostics && !diagnostics->empty()) {
        const auto& first = diagnostics->front();
        copy->state_defaults["diagnostic_path"] = JsonValue(first.path);
        copy->state_defaults["diagnostic_line"] = JsonValue(double(first.line));
        copy->state_defaults["diagnostic_column"] = JsonValue(double(first.column));
        copy->state_defaults["diagnostic_message"] = JsonValue(first.message.empty() ? first.code : first.message);
    }
    return copy;
}
}  // namespace

ScreenSource::ScreenSource(ContentStore& store, PackLoader& loader, Options options)
    : store_(store), loader_(loader), options_(options) {}
ScreenSource::ScreenSource(ContentStore& store, PackLoader& loader) : ScreenSource(store, loader, Options{}) {}

void ScreenSource::count(uint32_t Counters::*field) {
    std::lock_guard<std::mutex> lock(mutex_);
    ++(counters_.*field);
}
ScreenSource::Counters ScreenSource::counters() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return counters_;
}

void ScreenSource::set_interface(std::string interface_id, std::optional<ContentPath> package_theme) {
    std::lock_guard<std::mutex> lock(mutex_);
    interface_id_ = std::move(interface_id);
    package_theme_ = std::move(package_theme);
    armed_.clear();
    kept_.clear();
    reloading_.clear();
}

bool ScreenSource::has_override(const ContentPath& source) {
    if (source.root == ContentRoot::builtin) return false;
    const auto below = content_layout::source_relative(source.relative);
    if (!below) return false;
    std::optional<bool> any;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        any = overrides_present_[root_index(source.root)];
    }
    if (!any) {
        // One stat per root until something changes below data/screens/overrides/ (on_change forgets the answer).
        FileStamp stamp;
        const auto status = store_.stat(ContentPath{source.root, std::string(kOverridesDirectory)}, stamp);
        any = status.code != "content_not_found";  // unreadable: assume overrides, the YAML route handles them
        std::lock_guard<std::mutex> lock(mutex_);
        overrides_present_[root_index(source.root)] = any;
    }
    if (!*any) return false;
    FileStamp stamp;
    const auto status = store_.stat(ContentPath{source.root, std::string(kOverridesDirectory) + "/" + *below}, stamp);
    return status.code != "content_not_found";
}

void ScreenSource::load(const Read& requested, Emit emit, Legacy legacy) {
    Read read = requested;
    if (!read.theme) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (reloading_.erase({read.interface_id, read.core_path})) read.no_placeholder = true;
    }
    if (read.theme) {
        bool package = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            package = read.interface_id == interface_id_ && package_theme_ && package_theme_->root == read.source.root &&
                      package_theme_->relative == read.source.relative;
        }
        if (!package) {
            count(&Counters::legacy);
            legacy();
            return;
        }
    } else {
        std::optional<LoadedContent> kept;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const auto found = std::find_if(kept_.begin(), kept_.end(), [&](const Kept& k) {
                return k.source.root == read.source.root && k.source.relative == read.source.relative;
            });
            if (found != kept_.end()) {
                kept = std::move(found->content);
                kept_.erase(found);
                ++counters_.kept_results_used;
            }
        }
        if (kept) {
            deliver(read, std::move(*kept), std::nullopt, emit, legacy);
            return;
        }
        if (has_override(read.source)) {
            count(&Counters::legacy);
            legacy();
            return;
        }
    }
    // PackLoader calls back once, or twice (the placeholder now, the compile's result later on the compile worker).
    // `shown` is set before the placeholder is emitted: a compile finishing meanwhile is then kept for the reload.
    struct Placeholder {
        std::string id;  // written before `shown`
        std::atomic<bool> shown{false};
    };
    auto placeholder = std::make_shared<Placeholder>();
    loader_.load(read.source, [this, read, emit, legacy, placeholder](LoadedContent content) {
        if (content.kind == LoadedContent::Kind::compiling_placeholder) {
            placeholder->id = content.screen ? content.screen->id : std::string();
            placeholder->shown.store(true);
            deliver(read, std::move(content), std::nullopt, emit, legacy);
        } else if (placeholder->shown.load()) {
            deliver(read, std::move(content), placeholder->id, emit, legacy);
        } else {
            deliver(read, std::move(content), std::nullopt, emit, legacy);
        }
    });
}

void ScreenSource::deliver(const Read& read, LoadedContent content, std::optional<std::string> placeholder_id,
                           const Emit& emit, const Legacy& legacy) {
    const bool final_after_placeholder = placeholder_id.has_value();
    using Kind = LoadedContent::Kind;
    if (read.theme) {
        if (final_after_placeholder) return;  // the placeholder already went the YAML route
        if (content.kind == Kind::pack && content.theme) {
            count(&Counters::pack_themes);
            emit(ThemeReady{read.key, read.core_path, std::move(*content.theme)});
            return;
        }
        // Not compiled yet (the compile still writes its pack for the next open), failed, or not a theme pack.
        count(&Counters::legacy);
        legacy();
        return;
    }
    if (content.kind == Kind::not_found || (content.kind == Kind::pack && !content.screen)) {
        // The YAML read reports a missing source with the usual error; a theme pack read as a screen fails decoding there.
        if (!final_after_placeholder) {
            count(&Counters::legacy);
            legacy();
        }
        return;
    }
    if (content.kind == Kind::compiling_placeholder) {
        // A screen with arguments cannot show the parameterless placeholder: it waits for the compile.
        if (read.no_placeholder || !content.screen) return;
        count(&Counters::placeholders);
        emit(ScreenReady{read.key, read.core_path, with_state(content.screen, read.core_path, nullptr), std::nullopt});
        return;
    }
    if (final_after_placeholder && !read.no_placeholder) {
        // The placeholder is displayed (or was): keep the result for the reload's read and ask for that reload now.
        std::lock_guard<std::mutex> lock(mutex_);
        kept_.push_back(Kept{read.source, std::move(content)});
        while (kept_.size() > options_.kept_results) kept_.pop_front();
        Remembered placeholder;
        placeholder.interface_id = read.interface_id;
        placeholder.core_path = read.core_path;
        placeholder.root = read.source.root;
        placeholder.screen_id = std::move(placeholder_id);
        placeholder.due_at = 0;  // immediately
        arm_locked(std::move(placeholder));
        return;
    }
    Remembered entry;
    entry.interface_id = read.interface_id;
    entry.core_path = read.core_path;
    entry.root = read.source.root;
    if (const auto below = content_layout::source_relative(read.source.relative))
        entry.source_key = CheckedSet::key(read.source.root, *below);
    if (content.kind == Kind::compile_error) {
        count(&Counters::compile_errors);
        remember(std::move(entry));  // fixing the source reloads the error screen
        emit(ScreenReady{read.key, read.core_path, with_state(content.screen, read.core_path, &content.diagnostics), std::nullopt});
        return;
    }
    count(&Counters::pack_screens);
    for (const auto& dependency : content.header.dependencies)
        entry.dependency_keys.push_back(CheckedSet::key(read.source.root, dependency.path));
    remember(std::move(entry));
    if (delivered_) delivered_(read.source, content.header);
    emit(ScreenReady{read.key, read.core_path, std::move(content.screen), hex(content.header.source.sha256)});
}

void ScreenSource::remember(Remembered entry) {
    std::lock_guard<std::mutex> lock(mutex_);
    remembered_.erase(std::remove_if(remembered_.begin(), remembered_.end(),
                                     [&](const Remembered& r) {
                                         return r.interface_id == entry.interface_id && r.core_path == entry.core_path;
                                     }),
                      remembered_.end());
    remembered_.push_back(std::move(entry));
    while (remembered_.size() > options_.remembered_screens) remembered_.pop_front();
}

void ScreenSource::arm_locked(Remembered entry) {
    for (auto& armed : armed_)
        if (armed.interface_id == entry.interface_id && armed.core_path == entry.core_path) {
            armed = std::move(entry);  // a later change restarts the debounce
            return;
        }
    armed_.push_back(std::move(entry));
}

void ScreenSource::on_change(const ChangeEvent& event, uint64_t now_ms) {
    switch (event.origin) {
    case ChangeOrigin::compiler:
    case ChangeOrigin::sweeper:
    case ChangeOrigin::editor:
    case ChangeOrigin::llm:
        if (event.kind != ChangeKind::volume_reset) {
            // Overrides are written by the screen editor: forget whether they exist.
            if (content_layout::starts_with(event.path.relative, kOverridesDirectory)) {
                std::lock_guard<std::mutex> lock(mutex_);
                overrides_present_[root_index(event.path.root)].reset();
            }
            return;
        }
        break;
    default:
        break;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (event.kind == ChangeKind::volume_reset || content_layout::starts_with(event.path.relative, kOverridesDirectory) ||
        content_layout::starts_with(kOverridesDirectory, event.path.relative))
        overrides_present_[root_index(event.path.root)].reset();
    if (event.kind == ChangeKind::volume_reset) kept_.clear();
    for (const auto& entry : remembered_) {
        if (entry.root != event.path.root || !CheckedSet::affected_by(event, entry.source_key, entry.dependency_keys)) continue;
        auto armed = entry;
        armed.due_at = now_ms + options_.debounce_ms;
        arm_locked(std::move(armed));
    }
}

void ScreenSource::touch(const ContentPath& source, uint64_t now_ms) {
    const auto below = content_layout::source_relative(source.relative);
    if (!below) return;
    const auto key = CheckedSet::key(source.root, *below);
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& entry : remembered_) {
        if (entry.root != source.root) continue;
        if (entry.source_key != key &&
            std::find(entry.dependency_keys.begin(), entry.dependency_keys.end(), key) == entry.dependency_keys.end())
            continue;
        auto armed = entry;
        armed.due_at = now_ms + options_.debounce_ms;
        arm_locked(std::move(armed));
    }
}

bool ScreenSource::any_due(uint64_t now_ms) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::any_of(armed_.begin(), armed_.end(), [&](const Remembered& entry) { return entry.due_at <= now_ms; });
}

std::optional<ScreenSource::Reload> ScreenSource::due(const RuntimeSnapshot& displayed, uint64_t now_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::optional<Reload> out;
    for (auto it = armed_.begin(); it != armed_.end();) {
        if (it->due_at > now_ms) {
            ++it;
            continue;
        }
        const bool shown = displayed.interface_id == it->interface_id && displayed.screen_path == it->core_path &&
                           displayed.screen_instance_id && (!it->screen_id || displayed.screen_id == it->screen_id);
        if (shown && !out) {
            out = Reload{displayed.session_id, *displayed.screen_instance_id};
            if (!it->screen_id) reloading_.insert({it->interface_id, it->core_path});  // not a placeholder: no new placeholder
            ++counters_.reloads;
        } else if (shown) {
            ++it;  // a reload was already chosen for this call: the next call takes this one
            continue;
        }
        it = armed_.erase(it);  // not displayed: its next open reads the changed files anyway
    }
    return out;
}
}  // namespace smoothie_control::platform
