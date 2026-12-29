#include "sc_platform/screen_edit.hpp"
#include <smoothie_control/screen_compiler.hpp>

namespace smoothie_control::platform {
namespace {
constexpr std::string_view kOverridePrefix = "data/screens/overrides/";
constexpr std::string_view kOverrideMagic = "SCO1";
constexpr std::string_view kBaseUndoMagic = "SCU1";
// A tuple contains at most 16 entries of at most 64 bytes per name and value.
constexpr size_t kOverrideMetadataLimit = 4096;

std::optional<std::string> override_directory(const ContentPath& path) {
    const auto source = content_layout::source_relative(path.relative);
    if (!source) return std::nullopt;
    return std::string(kOverridePrefix) + *source;
}

std::optional<std::string_view> read_override_field(std::string_view& record) {
    if (record.size() < 4) return std::nullopt;
    size_t size = 0;
    for (size_t i = 0; i < 4; ++i) size = (size << 8) | static_cast<uint8_t>(record[i]);
    record.remove_prefix(4);
    if (size > record.size()) return std::nullopt;
    const auto field = record.substr(0, size);
    record.remove_prefix(size);
    return field;
}

void write_override_field(Bytes& record, std::string_view field) {
    const auto size = static_cast<uint32_t>(field.size());
    for (const unsigned shift : {24u, 16u, 8u, 0u}) record.push_back(static_cast<uint8_t>(size >> shift));
    record.insert(record.end(), field.begin(), field.end());
}

bool ends_with(const std::string& text, std::string_view suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}
template <class T> Result<T> fail(const Status& status) { return Result<T>::failure(sc_error(status.code, status.message)); }
template <class T> Result<T> fail(std::string code, std::string message) {
    return Result<T>::failure(sc_error(std::move(code), std::move(message)));
}
}  // namespace

Result<ContentPath> ContentEditService::base_undo_path(const ContentPath& path, std::string_view edit_id) const {
    if (auto status = check_target(path); !status.ok()) return fail<ContentPath>(status);
    if (edit_id.size() != 32 || edit_id.find_first_not_of("0123456789abcdef") != std::string_view::npos)
        return fail<ContentPath>("edit_invalid", "Screen edit identity is invalid");
    const auto source = content_layout::source_relative(path.relative);
    if (!source) return fail<ContentPath>("edit_invalid", "Screen edit has no source directory");
    ContentPath record{path.root, "data/screens/edit-undo/" + *source + "/" + std::string(edit_id) + ".scu"};
    if (auto status = check_content_relative(record.relative); !status.ok()) return fail<ContentPath>(status);
    return Result<ContentPath>::success(std::move(record));
}

Status ContentEditService::publish_base(const ContentPath& path, const Bytes& previous, const Bytes& candidate,
                                      std::string_view edit_id, std::vector<ContentWriteExpectation> dependencies,
                                      Operation& operation) {
    auto journal = base_undo_path(path, edit_id);
    if (!journal.ok) return Status::failure(journal.error.code, journal.error.message);
    if (previous.empty() || candidate.empty() || previous.size() > limits_.max_document_bytes ||
        candidate.size() > limits_.max_document_bytes)
        return Status::failure("limit_exceeded", "Screen edit exceeds the document limit");
    if (previous == candidate) return Status::failure("edit_unchanged", "Candidate matches the base screen");
    if (operation.cancelled() || operation.expired()) return Status::failure("cancelled", "Screen edit cancelled before publication");
    const auto& record_path = journal.value;
    const auto directory = record_path.relative.substr(0, record_path.relative.rfind('/'));
    if (auto status = files_.make_directories({path.root, directory}, ChangeOrigin::llm); !status.ok()) return status;
    Bytes record(kBaseUndoMagic.begin(), kBaseUndoMagic.end());
    record.reserve(kBaseUndoMagic.size() + 4 + previous.size() + candidate.size());
    write_override_field(record, {reinterpret_cast<const char*>(previous.data()), previous.size()});
    record.insert(record.end(), candidate.begin(), candidate.end());
    dependencies.push_back({path, &previous});
    // Each edit has its own record. Preparing a later save cannot destroy an earlier undo.
    dependencies.push_back({record_path, nullptr});
    if (auto status = files_.write_atomic_if(record_path, record, ChangeOrigin::llm, dependencies); !status.ok()) return status;
    if (!operation.begin_commit()) return Status::failure("cancelled", "Screen edit cancelled before publication");
    dependencies.back().bytes = &record;
    // A reset before this atomic replacement leaves the old source authoritative.
    return files_.write_atomic_if(path, candidate, ChangeOrigin::llm, dependencies);
}

Status ContentEditService::undo_base(const ContentPath& path, std::string_view edit_id, Operation& operation) {
    auto journal = base_undo_path(path, edit_id);
    if (!journal.ok) return Status::failure(journal.error.code, journal.error.message);
    Bytes stored;
    if (auto status = files_.read(journal.value, 2 * limits_.max_document_bytes + kBaseUndoMagic.size() + 4, stored); !status.ok())
        return status;
    const std::string_view record(stored.empty() ? "" : reinterpret_cast<const char*>(stored.data()), stored.size());
    auto fields = record;
    if (fields.substr(0, kBaseUndoMagic.size()) != kBaseUndoMagic)
        return Status::failure("edit_undo_invalid", "Screen edit undo record is invalid");
    fields.remove_prefix(kBaseUndoMagic.size());
    const auto previous = read_override_field(fields);
    if (!previous || previous->empty() || fields.empty() || *previous == fields ||
        previous->size() > limits_.max_document_bytes || fields.size() > limits_.max_document_bytes)
        return Status::failure("edit_undo_invalid", "Screen edit undo record has invalid source revisions");
    if (!operation.begin_commit()) return Status::failure("cancelled", "Screen edit undo cancelled");
    // Both views are backed by stored through the synchronous publication.
    const size_t candidate_offset = stored.size() - fields.size();
    return files_.write_atomic_if(path, reinterpret_cast<const uint8_t*>(previous->data()), previous->size(),
                                  ChangeOrigin::llm, {{path, &stored, candidate_offset}, {journal.value, &stored}});
}

Result<std::optional<ScreenParameterIdentity>> ContentEditService::override_identity(
    const ContentPath& path, const Bytes& base, const std::map<std::string,std::string>& arguments) const {
    // Drop the decoded tree before allocating or reading a record that can
    // contain two entire documents.
    using Identity = Result<std::optional<ScreenParameterIdentity>>;
    auto definition = decode_screen(base, limits_, path.relative, registry_);
    if (!definition.ok) return Identity::failure(std::move(definition.error));
    if (definition.value.parameters.empty()) return Identity::success(std::nullopt);
    auto identity = identify_screen_parameters(definition.value, arguments);
    if (!identity.ok) return Identity::failure(std::move(identity.error));
    return Identity::success(std::move(identity.value));
}

Result<ScreenOverrideRead> ContentEditService::read_override(const ContentPath& path, const Bytes& base,
                                                             const std::map<std::string,std::string>& arguments,
                                                             bool capture_stale_record) {
    using Output = Result<ScreenOverrideRead>;
    const auto directory = override_directory(path);
    if (!directory || path.root == ContentRoot::builtin) return Output::success({});
    bool present = false;
    auto status = files_.is_directory({path.root, *directory}, present);
    if (status.code == "content_not_found") return Output::success({});
    if (!status.ok()) return fail<ScreenOverrideRead>(status);
    if (!present) return fail<ScreenOverrideRead>("edit_override_invalid", "Override directory is not a directory");
    auto identity = override_identity(path, base, arguments);
    if (!identity.ok) return Output::failure(identity.error);
    if (!identity.value) return Output::success({});
    Bytes stored;
    const auto record_path = ContentPath{path.root, *directory + "/" + identity.value->tuple_sha256 + ".sco"};
    status = files_.read(record_path, 2 * limits_.max_document_bytes + kOverrideMetadataLimit, stored);
    if (status.code == "content_not_found") return Output::success({});
    if (!status.ok()) return fail<ScreenOverrideRead>(status);
    if (stored.size() < kOverrideMagic.size()) return fail<ScreenOverrideRead>("edit_override_invalid", "Override record is truncated");
    std::string_view record(reinterpret_cast<const char*>(stored.data()), stored.size());
    if (record.substr(0, kOverrideMagic.size()) != kOverrideMagic)
        return fail<ScreenOverrideRead>("edit_override_invalid", "Override record version is unsupported");
    record.remove_prefix(kOverrideMagic.size());
    const auto tuple = read_override_field(record);
    const auto schema = read_override_field(record);
    const auto captured_base = read_override_field(record);
    if (!tuple || !schema || !captured_base || record.empty() || record.size() > limits_.max_document_bytes ||
        *tuple != identity.value->canonical_tuple)
        return fail<ScreenOverrideRead>("edit_override_invalid", "Override record does not match its parameter key");
    const std::string_view current_base(reinterpret_cast<const char*>(base.data()), base.size());
    if (*schema != identity.value->schema_sha256 || *captured_base != current_base) {
        ScreenOverrideRead stale{std::nullopt, true, std::nullopt};
        if (capture_stale_record) stale.stale_record.emplace(std::move(stored));
        return Output::success(std::move(stale));
    }
    return Output::success({Bytes(record.begin(), record.end()), false, std::nullopt});
}

Result<CapturedScreenEdit> ContentEditService::capture(const ContentPath& path, const OpenScreenAiEditor& origin) {
    using Captured = Result<CapturedScreenEdit>;
    if (auto status = check_target(path); !status.ok()) return fail<CapturedScreenEdit>(status);
    CapturedScreenEdit captured;
    for (const auto& [name, value] : origin.parameters) {
        const auto* text = std::get_if<std::string>(&value.data);
        if (!text) return fail<CapturedScreenEdit>("edit_scope", "Screen parameter type is unsupported");
        captured.arguments.emplace(name, *text);
    }
    if (auto status = files_.read(path, limits_.max_document_bytes, captured.base); !status.ok())
        return fail<CapturedScreenEdit>(status);
    if (!captured.arguments.empty()) {
        auto effective_override = read_override(path, captured.base, captured.arguments, true);
        if (!effective_override.ok) return Captured::failure(effective_override.error);
        captured.effective_override = std::move(effective_override.value);
    }
    const auto& effective = captured.effective_override.source ? *captured.effective_override.source : captured.base;
    if (screen_source_sha256(effective) != origin.content_sha256)
        return fail<CapturedScreenEdit>("edit_stale", "The screen source changed. Reopen the screen and try again.");
    return Captured::success(std::move(captured));
}

Result<ScreenEditPreview> ContentEditService::preview(const ContentPath& path, const Bytes& original,
    const Bytes& candidate, const Viewport& viewport, const Operation& operation, bool include_baseline) {
    using Preview = Result<ScreenEditPreview>;
    if (auto status = check_target(path); !status.ok()) return fail<ScreenEditPreview>(status);
    const auto source = content_layout::source_relative(path.relative);
    if (!source || !registry_) return fail<ScreenEditPreview>("edit_unavailable", "Screen preview requires the component registry");
    if (registry_ != &generated_component_registry())
        return fail<ScreenEditPreview>("edit_unavailable", "Screen preview requires the installed component registry");

    std::map<std::string, Bytes, std::less<>> snapshots;
    Status read_failure;
    size_t bytes_read = 0;
    CompileInput input;
    input.source_path = *source;
    input.target = viewport;
    input.registry = registry_;
    input.registry_sha256 = generated_registry_sha256_bytes();
    input.limits = limits_;
    input.read = [&](std::string_view relative) -> std::optional<SourceFile> {
        if (!read_failure.ok() || operation.cancelled() || operation.expired()) return std::nullopt;
        auto entry = snapshots.find(relative);
        if (entry == snapshots.end()) {
            const std::string key(relative);
            if (snapshots.size() >= limits_.max_package_files) {
                read_failure = Status::failure("limit_exceeded", "Preview dependencies exceed the file limit");
                return std::nullopt;
            }
            Bytes bytes;
            const ContentPath dependency{path.root, std::string(content_layout::kSourcePrefix) + key};
            auto status = files_.read(dependency, limits_.max_document_bytes, bytes);
            if (!status.ok()) { read_failure = std::move(status); return std::nullopt; }
            if (bytes.size() > limits_.max_package_bytes - bytes_read) {
                read_failure = Status::failure("limit_exceeded", "Preview dependencies exceed the content limit");
                return std::nullopt;
            }
            bytes_read += bytes.size();
            entry = snapshots.emplace(key, std::move(bytes)).first;
        }
        return SourceFile{entry->first, entry->second, {entry->second.size(), 0}};
    };
    auto compiled = compile_screen_edit_preview(input, original, candidate);
    Bytes baseline_pack;
    if (compiled.ok && include_baseline && !operation.cancelled() && !operation.expired()) {
        auto baseline_input = input;
        baseline_input.read = [&](std::string_view relative) -> std::optional<SourceFile> {
            if (relative == *source) return SourceFile{*source, original, {original.size(), 0}};
            return input.read(relative);
        };
        auto baseline = compile_source(baseline_input);
        if (!baseline.ok) compiled = std::move(baseline);
        else baseline_pack = std::move(baseline.pack);
    }
    if (operation.cancelled() || operation.expired())
        return fail<ScreenEditPreview>("cancelled", "Screen preview did not finish before cancellation");
    if (!read_failure.ok()) return fail<ScreenEditPreview>(read_failure);
    if (!compiled.ok) {
        if (compiled.diagnostics.empty()) return fail<ScreenEditPreview>("edit_preview", "Screen preview compilation failed");
        return fail<ScreenEditPreview>(compiled.diagnostics.front().code, compiled.diagnostics.front().message);
    }
    ScreenEditPreview preview{std::move(compiled.pack), {}, std::move(baseline_pack)};
    preview.dependencies.reserve(snapshots.size());
    for (auto& [relative, bytes] : snapshots)
        preview.dependencies.emplace_back(ContentPath{path.root, std::string(content_layout::kSourcePrefix) + relative}, std::move(bytes));
    return Preview::success(std::move(preview));
}

Result<std::pair<ContentPath,Bytes>> ContentEditService::prepare_override(
    const ContentPath& path, const Bytes& base, const Bytes& candidate,
    const std::map<std::string,std::string>& arguments) const {
    using Prepared = std::pair<ContentPath,Bytes>;
    if (auto status = check_target(path); !status.ok()) return fail<Prepared>(status);
    if (base.empty() || candidate.empty() || base.size() > limits_.max_document_bytes ||
        candidate.size() > limits_.max_document_bytes)
        return fail<Prepared>("limit_exceeded", "Screen override exceeds the document limit");
    auto identity = override_identity(path, base, arguments);
    if (!identity.ok) return Result<Prepared>::failure(identity.error);
    if (!identity.value) return fail<Prepared>("edit_scope", "The screen has no parameter versions");
    const auto directory = override_directory(path);
    if (!directory) return fail<Prepared>("edit_invalid", "Override target has no source directory");
    ContentPath target{path.root, *directory + "/" + identity.value->tuple_sha256 + ".sco"};
    if (auto status = check_content_relative(target.relative); !status.ok()) return fail<Prepared>(status);
    const size_t metadata = kOverrideMagic.size() + 3 * sizeof(uint32_t) +
                            identity.value->canonical_tuple.size() + identity.value->schema_sha256.size();
    if (metadata > kOverrideMetadataLimit) return fail<Prepared>("limit_exceeded", "Override metadata exceeds the limit");
    Bytes record;
    record.reserve(metadata + base.size() + candidate.size());
    record.insert(record.end(), kOverrideMagic.begin(), kOverrideMagic.end());
    write_override_field(record, identity.value->canonical_tuple);
    write_override_field(record, identity.value->schema_sha256);
    write_override_field(record, {reinterpret_cast<const char*>(base.data()), base.size()});
    record.insert(record.end(), candidate.begin(), candidate.end());
    return Result<Prepared>::success({std::move(target), std::move(record)});
}

Status ContentEditService::create_override(const ContentPath& path, const Bytes& base, const Bytes& candidate,
                                           const std::map<std::string,std::string>& arguments,
                                           std::vector<ContentWriteExpectation> dependencies, Operation& operation) {
    if (candidate == base) return Status::failure("edit_unchanged", "Candidate matches the base screen");
    auto prepared = prepare_override(path, base, candidate, arguments);
    if (!prepared.ok) return Status::failure(prepared.error.code, prepared.error.message);
    if (operation.cancelled() || operation.expired()) return Status::failure("cancelled", "Screen edit cancelled before publication");
    const auto& [target, record] = prepared.value;
    const auto directory = target.relative.substr(0, target.relative.rfind('/'));
    if (auto status = files_.make_directories({path.root, directory}, ChangeOrigin::llm); !status.ok()) return status;
    dependencies.push_back({path, &base});
    dependencies.push_back({target, nullptr});
    return files_.write_atomic_if(target, record, ChangeOrigin::llm, dependencies);
}

Status ContentEditService::replace_override(const ContentPath& path, const Bytes& base, const Bytes& previous,
                                            const Bytes& candidate, const std::map<std::string,std::string>& arguments,
                                            std::vector<ContentWriteExpectation> dependencies, Operation& operation) {
    if (candidate == previous) return Status::failure("edit_unchanged", "Candidate matches the current override");
    if (previous.empty() || previous.size() > limits_.max_document_bytes)
        return Status::failure("limit_exceeded", "Previous screen override exceeds the document limit");
    auto replacement = prepare_override(path, base, candidate, arguments);
    if (!replacement.ok) return Status::failure(replacement.error.code, replacement.error.message);
    if (operation.cancelled() || operation.expired()) return Status::failure("cancelled", "Screen edit cancelled before publication");
    const auto& [target, record] = replacement.value;
    dependencies.push_back({path, &base});
    // SCO1 stores the override body as the last unframed field. The tuple,
    // schema and base are identical for both versions. Decode the base once.
    const auto prefix = record.size() - candidate.size();
    Bytes expected;
    expected.reserve(prefix + previous.size());
    expected.insert(expected.end(), record.begin(), record.begin() + prefix);
    expected.insert(expected.end(), previous.begin(), previous.end());
    dependencies.push_back({target, &expected});
    return files_.write_atomic_if(target, record, ChangeOrigin::llm, dependencies);
}

Status ContentEditService::swap_stale_override(const ContentPath& path, const Bytes& base, const Bytes& stale_record,
    const Bytes& candidate, const std::map<std::string,std::string>& arguments, bool undo,
    std::vector<ContentWriteExpectation> dependencies, Operation& operation) {
    auto prepared = prepare_override(path, base, candidate, arguments);
    if (!prepared.ok) return Status::failure(prepared.error.code, prepared.error.message);
    if (stale_record.size() <= kOverrideMagic.size() || stale_record.size() > 2 * limits_.max_document_bytes + kOverrideMetadataLimit)
        return Status::failure("edit_override_invalid", "The captured override record has an invalid length");
    const auto& [target, record] = prepared.value;
    const std::string_view captured(reinterpret_cast<const char*>(stale_record.data()), stale_record.size());
    if (captured.substr(0, kOverrideMagic.size()) != kOverrideMagic)
        return Status::failure("edit_override_invalid", "The captured override record has an invalid version");
    auto previous = captured.substr(kOverrideMagic.size());
    std::string_view replacement(reinterpret_cast<const char*>(record.data() + kOverrideMagic.size()), record.size() - kOverrideMagic.size());
    if (read_override_field(previous) != read_override_field(replacement))
        return Status::failure("edit_override_invalid", "The captured override belongs to a different parameter version");
    if (!operation.begin_commit()) return Status::failure("cancelled", "Screen override update cancelled");
    dependencies.push_back({path, &base});
    dependencies.push_back({target, undo ? &record : &stale_record});
    return files_.write_atomic_if(target, undo ? stale_record : record, ChangeOrigin::llm, dependencies);
}

Status ContentEditService::undo_created_override(const ContentPath& path, const Bytes& base, const Bytes& published,
                                                 const std::map<std::string,std::string>& arguments, Operation& operation) {
    auto prepared = prepare_override(path, base, published, arguments);
    if (!prepared.ok) return Status::failure(prepared.error.code, prepared.error.message);
    if (operation.cancelled() || operation.expired()) return Status::failure("cancelled", "Screen edit undo cancelled");
    const auto& [target, record] = prepared.value;
    return files_.remove_if(target, ChangeOrigin::llm, {{path, &base}, {target, &record}});
}

Status ContentEditService::check_target(const ContentPath& path) const {
    if (path.root == ContentRoot::builtin) return Status::failure("edit_unavailable", "Built-in screens are read-only");
    if (auto valid = check_content_relative(path.relative); !valid.ok()) return valid;
    const std::string_view src = content_layout::kSourcePrefix;
    if (path.relative.compare(0, src.size(), src) != 0)
        return Status::failure("edit_unavailable", "Only screens under data/screens/src/ can be edited");
    if (!ends_with(path.relative, ".yaml") && !ends_with(path.relative, ".yml"))
        return Status::failure("edit_unavailable", "Only YAML screens can be edited");
    if (ends_with(path.relative, "/package.yaml") || ends_with(path.relative, "/interface.yaml"))
        return Status::failure("edit_invalid", "Customize a screen rather than the interface metadata");
    return {};
}

Result<EditOutcome> ContentEditService::write(const ContentPath& path, const Bytes& previous, Bytes next, ChangeOrigin origin,
                                              bool restore_on_failure, Operation& operation) {
    if (operation.cancelled() || operation.expired()) return fail<EditOutcome>("cancelled", "Screen edit was cancelled before writing");
    // Backup first: if power fails between the two writes, the source is still the old one.
    const ContentPath backup{path.root, backup_relative(path.relative)};
    // Validate the input under the writer lock for BOTH renames. Another
    // writer may have edited the source even after the backup was published.
    auto status = files_.write_atomic_if(backup, previous, origin, {{path, &previous}});
    if (!status.ok()) return fail<EditOutcome>(status);
    if (!operation.begin_commit()) return fail<EditOutcome>("cancelled", "Screen edit cancelled before publication");
    status = files_.write_atomic_if(path, next, origin, {{path, &previous}, {backup, &previous}});
    if (!status.ok()) return fail<EditOutcome>(status);
    EditOutcome outcome;
    outcome.changed = true;
    outcome.bytes = std::move(next);
    if (compile_) {
        outcome.compile = compile_(path, operation);
        if (!outcome.compile->ok() && restore_on_failure) {
            const auto compile_error = *outcome.compile;
            status = files_.write_atomic_if(path, previous, origin, {{path, &outcome.bytes}});
            if (!status.ok()) return fail<EditOutcome>(status);
            return fail<EditOutcome>(compile_error);
        }
    }
    return Result<EditOutcome>::success(std::move(outcome));
}

Result<EditOutcome> ContentEditService::customize(const ContentPath& path, const ScreenCustomization& customization, Operation& operation) {
    if (operation.cancelled() || operation.expired()) return fail<EditOutcome>("cancelled", "Screen edit was cancelled before it started");
    if (auto status = check_target(path); !status.ok()) return fail<EditOutcome>(status);
    Bytes original;
    auto status = files_.read(path, limits_.max_document_bytes, original);
    if (!status.ok()) return fail<EditOutcome>(status);
    // No revisions: the file on disk is both the base and the current document.
    auto transformed = customize_ ? customize_(original, original, customization, limits_)
                                  : customize_screen_yaml(original, original, customization, limits_, registry_);
    if (!transformed.ok) return Result<EditOutcome>::failure(transformed.error);
    if (!transformed.value.changed) {
        EditOutcome unchanged;
        unchanged.bytes = std::move(original);
        return Result<EditOutcome>::success(std::move(unchanged));
    }
    return publish_customization(path, original, std::move(transformed.value.bytes), operation);
}

Result<EditOutcome> ContentEditService::publish_customization(const ContentPath& path, const Bytes& previous,
                                                              Bytes next, Operation& operation) {
    if (auto status = check_target(path); !status.ok()) return fail<EditOutcome>(status);
    if (previous.size() > limits_.max_document_bytes || next.size() > limits_.max_document_bytes)
        return fail<EditOutcome>("limit_exceeded", "Screen edit exceeds the document limit");
    return write(path, previous, std::move(next), ChangeOrigin::editor, false, operation);
}

Result<EditOutcome> ContentEditService::replace_source(const ContentPath& path, Bytes yaml, ChangeOrigin origin, bool restore_on_failure,
                                                       Operation& operation) {
    if (auto status = check_target(path); !status.ok()) return fail<EditOutcome>(status);
    if (yaml.size() > limits_.max_asset_bytes) return fail<EditOutcome>("limit_exceeded", "Screen source exceeds the asset limit");
    Bytes original;
    auto status = files_.read(path, limits_.max_asset_bytes, original);
    if (!status.ok()) return fail<EditOutcome>(status);
    if (original == yaml) {
        EditOutcome unchanged;
        unchanged.bytes = std::move(original);
        return Result<EditOutcome>::success(std::move(unchanged));
    }
    return write(path, original, std::move(yaml), origin, restore_on_failure, operation);
}

} // namespace smoothie_control::platform
