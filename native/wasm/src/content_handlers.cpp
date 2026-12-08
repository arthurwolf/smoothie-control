// Content operations of the browser boundary: paths, restricted YAML, package.yaml metadata and SD interface metadata.
#include "handlers.hpp"
#include <smoothie_control/interface_settings.hpp>

namespace smoothie_control::wire {
namespace {
JsonValue strings_json(const std::vector<std::string>& values) {
    Array out;
    for (const auto& value : values) out.emplace_back(value);
    return out;
}

JsonValue package_metadata_json(const PackageMetadata& metadata) {
    Array plugins;
    for (const auto& plugin : metadata.plugins) {
        Object limits;
        for (const auto& [key, value] : plugin.limits) limits[key] = value;
        plugins.emplace_back(Object{{"id", plugin.id}, {"wasm_path", plugin.wasm_path}, {"permissions", strings_json(plugin.permissions)}, {"limits", std::move(limits)}});
    }
    Object out{{"schema_version", metadata.schema_version}, {"package_id", metadata.package_id}, {"package_version", metadata.package_version},
               {"entry_screen", metadata.entry_screen}, {"required_capabilities", strings_json(metadata.required_capabilities)},
               {"plugins", std::move(plugins)}, {"warnings", strings_json(metadata.warnings)}};
    put_optional(out, "theme", metadata.theme);
    put_optional(out, "frame", metadata.frame);
    if (!metadata.required_content.empty()) out["required_content"] = strings_json(metadata.required_content);
    return out;
}

JsonValue interface_metadata_json(const InterfaceMetadata& metadata) {
    return Object{{"schema_version", metadata.schema_version}, {"id", metadata.id}, {"title", metadata.title}, {"description", metadata.description}};
}

JsonValue identity(const JsonValue& value) { return value; }
}

void register_content_handlers(HandlerTable& table) {
    table.add("normalize_content_path", [](const JsonValue& args) {
        return result_json(normalize_content_path(string_member(args, "path")), [](const ContentPath& path) { return JsonValue(path); });
    });
    table.add("read_restricted_yaml", [](const JsonValue& args) {
        const auto* bytes = member(args, "bytes");
        const auto* limits = member(args, "limits");
        return result_json(read_restricted_yaml(bytes ? bytes_value(*bytes) : Bytes{}, limits ? limits_value(*limits) : Limits{}, string_member(args, "path")), identity);
    });
    table.add("decode_package_metadata", [](const JsonValue& args) {
        const auto* bytes = member(args, "bytes");
        const auto* limits = member(args, "limits");
        return result_json(decode_package_metadata(bytes ? bytes_value(*bytes) : Bytes{}, limits ? limits_value(*limits) : Limits{}), package_metadata_json);
    });
    table.add("decode_interface_metadata", [](const JsonValue& args) {
        const auto* bytes = member(args, "bytes");
        const auto* limits = member(args, "limits");
        return result_json(decode_interface_metadata(bytes ? bytes_value(*bytes) : Bytes{}, string_member(args, "folder"), limits ? limits_value(*limits) : Limits{}),
                           interface_metadata_json);
    });
}
}
