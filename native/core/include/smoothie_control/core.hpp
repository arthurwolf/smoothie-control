#pragma once
#include <smoothie_control/contracts.hpp>
namespace smoothie_control {
Result<std::unique_ptr<Runtime>> create_runtime(const RuntimeConfig& config);
Result<std::unique_ptr<PackageCoordinator>> create_package_coordinator(const PackageConfig& config);
Result<ContentPath> normalize_content_path(const std::string& path);
Result<JsonValue> read_restricted_yaml(const Bytes& bytes,const Limits& limits,const std::string& path="");
Result<GestureAction> decode_gesture_action(const JsonValue& value);
JsonValue encode_gesture_action(const GestureAction& action);
Result<GestureConfiguration> decode_gesture_configuration(const JsonValue& value);
Result<FavoriteConfiguration> decode_favorite_configuration(const JsonValue& value);
GestureBindings default_gesture_bindings(bool has_back);
Result<PackageManifest> decode_manifest(const Bytes& bytes,const Limits& limits);
/** `registry` (optional) enables library component kinds; without it only primitive kinds decode. */
Result<ScreenDefinition> decode_screen(const Bytes& bytes,const Limits& limits,const ContentPath& path="",const ComponentRegistry* registry=nullptr);
Result<ScreenDefinition> decode_screen_value(const JsonValue& value,const Limits& limits,const ComponentRegistry* registry=nullptr);
/** The generated registry compiled into the core (component_registry.inc); lazily parsed per kind. */
const ComponentRegistry& generated_component_registry();
/** SHA-256 of the registry projection compiled into the core; parity fixtures pin it. */
std::string_view generated_component_registry_sha256();
Result<ThemeTokens> decode_theme(const Bytes& bytes,const Limits& limits,const ContentPath& path="");
struct ThemeResolutionConfig {ThemeTokens base;std::optional<ThemeTokens> package_theme;std::optional<JsonValue::Object> user_override;std::map<ContentPath,ThemeTokens> parents;Limits limits;};
struct ThemeResolution {ThemeTokens tokens;std::vector<ScError> diagnostics;};
ThemeResolution resolve_theme(const ThemeResolutionConfig& config);
/** data = bindings and state conditions; draw adds identifiers, theme/pointer/component roots and color functions; event adds pointer plus w/h/delta (components-v0.1 section 2). */
enum class BindingScope {data,draw,event};
Result<BindingExpression> parse_binding(const std::string& text,const Limits& limits,BindingScope scope=BindingScope::data);
}
