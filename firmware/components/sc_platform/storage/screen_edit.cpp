#include "sc_platform/screen_edit.hpp"

namespace smoothie_control::platform {
namespace {

ScError content_error(const Status& status) {
    return sc_error(status.code, status.message);
}

bool is_yaml_file(const FileRecord& file) {
    return file.media_type.find("yaml") != std::string::npos ||
           (file.path.size() >= 5 && file.path.compare(file.path.size() - 5, 5, ".yaml") == 0) ||
           (file.path.size() >= 4 && file.path.compare(file.path.size() - 4, 4, ".yml") == 0);
}

Result<ScreenEditTransaction> failure(const Status& status) {
    return Result<ScreenEditTransaction>::failure(content_error(status));
}

Result<ScreenEditTransaction> failure(std::string code, std::string message) {
    return Result<ScreenEditTransaction>::failure(sc_error(std::move(code), std::move(message)));
}

} // namespace

Result<ScreenEditTransaction> apply_screen_edit_transaction(
    RevisionStore& store,
    const std::string& base_revision,
    const std::string& path,
    const ScreenCustomization& customization,
    const std::string& new_revision,
    const Limits& limits,
    const ComponentRegistry* registry,
    Operation& operation) {
    if (operation.cancelled() || operation.expired())
        return failure("cancelled", "Screen edit was cancelled or expired before it started");
    const auto current_revision = store.selected();
    if (current_revision.empty())
        return failure("edit_conflict", "The selected interface revision changed; reopen customization");

    const auto normalized_path = normalize_content_path(path);
    if (!normalized_path.ok)
        return Result<ScreenEditTransaction>::failure(normalized_path.error);
    if (normalized_path.value == "package.yaml")
        return failure("edit_invalid", "Customize a screen rather than the package manifest");

    Bytes manifest_source;
    auto status = store.read(current_revision, "package.yaml", limits.max_document_bytes, manifest_source, &operation);
    if (!status.ok()) return failure(status);
    auto decoded = decode_manifest(manifest_source, limits);
    if (!decoded.ok) return Result<ScreenEditTransaction>::failure(decoded.error);
    auto manifest = std::move(decoded.value);
    Bytes base_manifest_source;
    PackageManifest base_manifest_value;
    if (current_revision != base_revision) {
        status = store.read(base_revision, "package.yaml", limits.max_document_bytes, base_manifest_source, &operation);
        if (!status.ok()) return failure(status);
        auto base_manifest = decode_manifest(base_manifest_source, limits);
        if (!base_manifest.ok) return Result<ScreenEditTransaction>::failure(base_manifest.error);
        if (base_manifest.value.package_id != manifest.package_id)
            return failure("edit_conflict", "The selected interface changed; reopen customization");
        base_manifest_value = std::move(base_manifest.value);
    }
    auto target = std::find_if(manifest.files.begin(), manifest.files.end(), [&](const FileRecord& file) {
        return file.path == normalized_path.value;
    });
    if (target == manifest.files.end() || !is_yaml_file(*target))
        return failure("edit_unavailable", "The selected screen is not a declared YAML file");

    Bytes original;
    status = store.read(current_revision, target->path, limits.max_asset_bytes, original, &operation);
    if (!status.ok()) return failure(status);
    if (original.size() != target->byte_length || sha256_hex(original.data(), original.size()) != target->sha256)
        return failure("content_digest_mismatch", "The source screen failed package integrity verification");

    Bytes base_screen = original;
    if (current_revision != base_revision) {
        const auto base_target = std::find_if(base_manifest_value.files.begin(), base_manifest_value.files.end(), [&](const FileRecord& file) {
            return file.path == normalized_path.value;
        });
        if (base_target == base_manifest_value.files.end() || !is_yaml_file(*base_target))
            return failure("edit_conflict", "The edited screen changed in the selected interface");
        status = store.read(base_revision, base_target->path, limits.max_asset_bytes, base_screen, &operation);
        if (!status.ok()) return failure(status);
        if (base_screen.size() != base_target->byte_length || sha256_hex(base_screen.data(), base_screen.size()) != base_target->sha256)
            return failure("content_digest_mismatch", "The base screen failed package integrity verification");
    }

    const auto transformed = customize_screen_yaml(base_screen, original, customization, limits, registry);
    if (!transformed.ok) return Result<ScreenEditTransaction>::failure(transformed.error);
    if (!transformed.value.changed) {
        ScreenEditTransaction unchanged;
        unchanged.commit = {current_revision, base_revision, current_revision, target->path, transformed.value.bytes, false};
        return Result<ScreenEditTransaction>::success(std::move(unchanged));
    }
    if (operation.cancelled() || operation.expired())
        return failure("cancelled", "Screen edit was cancelled before package staging");

    target->byte_length = transformed.value.bytes.size();
    target->sha256 = sha256_hex(transformed.value.bytes.data(), transformed.value.bytes.size());
    auto encoded_manifest = encode_manifest(manifest, limits);
    if (!encoded_manifest.ok) return Result<ScreenEditTransaction>::failure(encoded_manifest.error);

    uint64_t file_total = 0;
    uint64_t staged_total = encoded_manifest.value.size();
    for (const auto& file : manifest.files) {
        if (file_total > limits.max_package_bytes || file.byte_length > limits.max_package_bytes - file_total)
            return failure("limit_exceeded", "Edited package exceeds its byte budget");
        file_total += file.byte_length;
        if (staged_total > UINT64_MAX - file.byte_length)
            return failure("limit_exceeded", "Edited package exceeds its staged byte budget");
        staged_total += file.byte_length;
    }
    if (file_total > limits.max_package_bytes || staged_total > limits.max_package_bytes + limits.max_document_bytes)
        return failure("limit_exceeded", "Edited package exceeds its byte budget");
    status = store.begin_stage(new_revision, staged_total);
    if (!status.ok()) return failure(status);

    const auto write_file = [&](const std::string& file_path, const Bytes& bytes) -> Status {
        if (bytes.empty()) return store.write_chunk(new_revision, file_path, 0, nullptr, 0, true);
        for (size_t offset = 0; offset < bytes.size();) {
            if (operation.cancelled() || operation.expired())
                return {"cancelled", "Screen edit staging was retired"};
            const auto count = std::min<size_t>(4096, bytes.size() - offset);
            auto written = store.write_chunk(new_revision, file_path, offset, bytes.data() + offset,
                                             count, offset + count == bytes.size());
            if (!written.ok()) return written;
            offset += count;
        }
        return {};
    };

    status = write_file("package.yaml", encoded_manifest.value);
    if (!status.ok()) return failure(status);
    for (const auto& file : manifest.files) {
        Bytes bytes;
        if (file.path == target->path) {
            bytes = transformed.value.bytes;
        } else {
            status = store.read(current_revision, file.path, limits.max_asset_bytes, bytes, &operation);
            if (!status.ok()) return failure(status);
        }
        if (bytes.size() != file.byte_length || sha256_hex(bytes.data(), bytes.size()) != file.sha256)
            return failure("content_digest_mismatch", "A source package file changed during customization");
        status = write_file(file.path, bytes);
        if (!status.ok()) return failure(status);
    }
    status = store.seal(new_revision);
    if (!status.ok()) return failure(status);

    for (const auto& file : manifest.files) {
        FileInfo readback;
        status = store.inspect(new_revision, file.path, limits.max_asset_bytes,
                               file.path == target->path, readback, &operation);
        if (!status.ok()) return failure(status);
        if (readback.bytes != file.byte_length || readback.sha256 != file.sha256 ||
            (file.path == target->path && readback.document != transformed.value.bytes))
            return failure("edit_readback", "Staged package file failed readback verification");
    }
    if (store.selected() != current_revision)
        return failure("edit_conflict", "The active interface changed while customization was staged");

    const auto manifest_digest = sha256_hex(encoded_manifest.value.data(), encoded_manifest.value.size());
    Selection selection;
    status = store.publication(new_revision, manifest_digest, selection, operation);
    if (!status.ok()) return failure(status);
    status = store.select_verified(selection);
    if (!status.ok()) return failure(status);

    ScreenEditTransaction changed;
    changed.commit = {new_revision, base_revision, current_revision, target->path, transformed.value.bytes, true};
    changed.manifest = std::move(manifest);
    return Result<ScreenEditTransaction>::success(std::move(changed));
}

} // namespace smoothie_control::platform
