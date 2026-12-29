// Screen decoding at the browser boundary. The native decoder validates; screen_wire shapes accepted content
// into the TypeScript ScreenDefinition.
#include "handlers.hpp"
#include "screen_wire.hpp"
#include "../../core/src/internal.hpp"
#include "../../core/src/registry_json.hpp"

namespace smoothie_control::wire {
/** Registry supplied by the caller as `{kind: definition}`; each kind is validated once and kept decoded. */
using JsonRegistry = detail::JsonComponentRegistry;

/** Custom registries registered once by JS (register_registry) and shared by every decode and runtime that names their id. */
std::map<int, std::shared_ptr<ComponentRegistry>>& registered_registries() {
    static std::map<int, std::shared_ptr<ComponentRegistry>> table;
    return table;
}

const ComponentRegistry* registry_argument(const JsonValue& args, std::shared_ptr<ComponentRegistry>& owned) {
    const auto* value = member(args, "registry");
    if (!value) return nullptr;
    if (const auto* components = std::get_if<Object>(&value->data)) {
        owned = std::make_shared<JsonRegistry>(*components);
        return owned.get();
    }
    if (const auto* id = std::get_if<double>(&value->data)) {
        const auto found = registered_registries().find(int(*id));
        if (found == registered_registries().end()) return nullptr;
        owned = found->second;  // the holder keeps it alive after release_registry
        return owned.get();
    }
    return nullptr;
}

namespace {
Limits limits_argument(const JsonValue& args) {
    const auto* limits = member(args, "limits");
    return limits ? limits_value(*limits) : Limits{};
}
}

void register_screen_handlers(HandlerTable& table) {
    // args: {components}. Returns an id that registry arguments may name instead of resending the components.
    table.add("register_registry", [](const JsonValue& args) {
        static int next_id = 1;
        const auto* components = member(args, "components");
        if (!components || !std::holds_alternative<Object>(components->data)) return failure_json(sc_error("engine_protocol", "register_registry needs components"));
        const int id = next_id++;
        registered_registries()[id] = std::make_shared<JsonRegistry>(std::get<Object>(components->data));
        return success_json(double(id));
    });
    table.add("release_registry", [](const JsonValue& args) {
        registered_registries().erase(int(number_member(args, "id").value_or(0)));
        return success_json(nullptr);
    });
    table.add("decode_screen", [](const JsonValue& args) {
        const auto* bytes_argument = member(args, "bytes");
        const Bytes bytes = bytes_argument ? bytes_value(*bytes_argument) : Bytes{};
        const Limits limits = limits_argument(args);
        const std::string path = string_member(args, "path");
        std::shared_ptr<ComponentRegistry> owned;
        const auto* registry = registry_argument(args, owned);
        // Inspection also needs the source locations. Validate the same parsed document we return.
        auto document = detail::read_yaml_document(bytes, limits, path);
        if (!document.ok) return failure_json(document.error);
        const auto decoded = detail::screen_from_document(document.value.value, document.value.locations, limits, path, registry);
        if (!decoded.ok) return failure_json(decoded.error);
        auto screen = screen_wire(document.value.value, limits, registry);
        std::get<Object>(screen.data)["source_locations"] = source_locations_json(document.value.locations);
        return success_json(std::move(screen));
    });
    table.add("decode_screen_value", [](const JsonValue& args) {
        const auto* value = member(args, "value");
        const JsonValue authored = value ? *value : JsonValue();
        const Limits limits = limits_argument(args);
        std::shared_ptr<ComponentRegistry> owned;
        const auto* registry = registry_argument(args, owned);
        const auto decoded = decode_screen_value(authored, limits, registry);
        if (!decoded.ok) return failure_json(decoded.error);
        return success_json(screen_wire(authored, limits, registry));
    });
}
}
