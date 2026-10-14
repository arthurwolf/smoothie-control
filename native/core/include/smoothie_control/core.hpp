#pragma once
#include <smoothie_control/contracts.hpp>
namespace smoothie_control {
Result<std::unique_ptr<Runtime>> create_runtime(const RuntimeConfig& config);
Result<std::unique_ptr<PackageCoordinator>> create_package_coordinator(const PackageConfig& config);
Result<ContentPath> normalize_content_path(const std::string& path);
Result<JsonValue> read_restricted_yaml(const Bytes& bytes,const Limits& limits,const std::string& path="");
Result<PackageManifest> decode_manifest(const Bytes& bytes,const Limits& limits);
Result<ScreenDefinition> decode_screen(const Bytes& bytes,const Limits& limits,const ContentPath& path="");
Result<ScreenDefinition> decode_screen_value(const JsonValue& value,const Limits& limits);
Result<ThemeTokens> decode_theme(const Bytes& bytes,const Limits& limits,const ContentPath& path="");
struct ThemeResolutionConfig {ThemeTokens base;std::optional<ThemeTokens> package_theme;std::optional<JsonValue::Object> user_override;std::map<ContentPath,ThemeTokens> parents;Limits limits;};
struct ThemeResolution {ThemeTokens tokens;std::vector<ScError> diagnostics;};
ThemeResolution resolve_theme(const ThemeResolutionConfig& config);
Result<BindingExpression> parse_binding(const std::string& text,const Limits& limits);
}
