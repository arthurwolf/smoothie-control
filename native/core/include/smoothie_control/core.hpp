#pragma once
#include <smoothie_control/contracts.hpp>
namespace smoothie_control {
Result<std::unique_ptr<Runtime>> create_runtime(const RuntimeConfig& config);
Result<std::unique_ptr<PackageCoordinator>> create_package_coordinator(const PackageConfig& config);
Result<ContentPath> normalize_content_path(const std::string& path);
Result<JsonValue> read_restricted_yaml(const Bytes& bytes,const Limits& limits,const std::string& path="");
Result<PackageManifest> decode_manifest(const Bytes& bytes,const Limits& limits);
/** Per-size screen files (per-size-screens-v0.1 section 3): the candidate of `candidates` the viewport selects, or `missing_file` when no candidate qualifies. Pure; integer area math, IEEE double aspect delta. */
Result<ContentPath> select_screen_file(const std::vector<ScreenFileCandidate>& candidates,const Viewport& viewport);
/** Resolves a logical screen path to the concrete file to load: selects among its `screens` entry, or returns the path itself when `screens` has no entry for it (it is then its own single fallback file). */
Result<ContentPath> resolve_screen_file(const std::vector<ScreenFileSet>& screens,const ContentPath& logical,const Viewport& viewport);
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
