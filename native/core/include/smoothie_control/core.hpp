#pragma once
#include <smoothie_control/contracts.hpp>
namespace smoothie_control {
Result<std::unique_ptr<Runtime>> create_runtime(const RuntimeConfig& config);
/** Lays out a compiled screen with a resolved theme and an inert machine snapshot. No runtime or input dispatcher is created. */
Result<RenderFrame> render_screen_edit_preview(const Bytes& pack, const RuntimeConfig& config,
                                              const std::map<std::string,std::string>& arguments,
                                              const MachineSnapshot& machine,
                                              bool preserve_visual_interaction = false);
Result<ContentPath> normalize_content_path(const std::string& path);
/** Revision of the source bytes used by the screen context menu. */
std::string screen_source_sha256(const Bytes& source);
/** Pure optimistic source edit; storage adapters must reread and atomically publish the returned bytes. */
Result<ScreenCustomizationResult> customize_screen_yaml(const Bytes& base,const Bytes& current,const ScreenCustomization& customization,const Limits& limits,const ComponentRegistry* registry=nullptr);
Result<JsonValue> read_restricted_yaml(const Bytes& bytes,const Limits& limits,const std::string& path="");
Result<GestureAction> decode_gesture_action(const JsonValue& value);
JsonValue encode_gesture_action(const GestureAction& action);
Result<GestureConfiguration> decode_gesture_configuration(const JsonValue& value);
Result<FavoriteConfiguration> decode_favorite_configuration(const JsonValue& value);
/** Validate typed settings drafts and encode bounded, inert JSON (also valid YAML). */
Result<Bytes> encode_gesture_configuration(const GestureConfiguration& value);
Result<Bytes> encode_favorite_configuration(const FavoriteConfiguration& value);
GestureBindings default_gesture_bindings(bool has_back);
/** Inert rows shared by authored help and host settings; never execute their values. */
Result<JsonValue::Array> describe_gesture_bindings(const GestureConfiguration&,bool has_back);
std::string gesture_binding_key(PressButton,PressGesture);
/** Stable action identifiers and shared display titles, without executable descriptors. */
JsonValue::Array gesture_action_catalogue();
/** Inert identifiers of macros accepted by the same decoder used at execution. */
JsonValue::Array describe_gesture_macros(const ScreenDefinition&,const Limits&);
Result<PackageMetadata> decode_package_metadata(const Bytes& bytes,const Limits& limits);
/** `registry` (optional) enables library component kinds; without it only primitive kinds decode. */
Result<ScreenDefinition> decode_screen(const Bytes& bytes,const Limits& limits,const ContentPath& path="",const ComponentRegistry* registry=nullptr);
Result<ScreenDefinition> decode_screen_value(const JsonValue& value,const Limits& limits,const ComponentRegistry* registry=nullptr);
/** Resolve omitted arguments from the validated declaration and reject unknown names or values. */
Result<std::map<std::string,std::string>> resolve_screen_arguments(
    const ScreenDefinition& screen, const std::map<std::string,std::string>& arguments);
struct ScreenParameterIdentity {
 std::string canonical_tuple;
 std::string tuple_sha256;
 std::string schema_sha256;
};
/** Stable override identity for a validated screen and supplied arguments. Retain the full tuple to check digest matches. */
Result<ScreenParameterIdentity> identify_screen_parameters(
    const ScreenDefinition& screen, const std::map<std::string,std::string>& arguments);
/** The generated registry compiled into the core (binary SCRG, component_registry.bin.inc); kinds are decoded on first use and cached. */
const ComponentRegistry& generated_component_registry();
/** SHA-256 of the canonical registry (contracts/components/registry.json) the compiled registry was generated from; parity fixtures and the TypeScript bundle pin it. */
std::string_view generated_component_registry_sha256();
/** SHA-256 of the compiled SCRG bytes (contracts/components/out/component-registry.screg); the registry digest compiled packs record (plan section 3.4). */
std::string_view generated_component_registry_binary_sha256();
Result<ThemeTokens> decode_theme(const Bytes& bytes,const Limits& limits,const ContentPath& path="");
/** A catalogue file: {language, direction: ltr|rtl, strings: {English: translation}}; extra keys such as test_data are allowed. */
Result<Locale> decode_locale(const Bytes& bytes,const Limits& limits,const ContentPath& path="");
struct ThemeResolutionConfig {ThemeTokens base;std::optional<ThemeTokens> package_theme;std::optional<JsonValue::Object> user_override;std::map<ContentPath,ThemeTokens> parents;Limits limits;};
struct ThemeResolution {ThemeTokens tokens;std::vector<ScError> diagnostics;};
ThemeResolution resolve_theme(const ThemeResolutionConfig& config);
/** First matching `size_classes` entry overrides spacing/radii tokens and remaps text roles; the result has no size_classes. */
ThemeTokens apply_size_class(ThemeTokens tokens,const Viewport& viewport);
/** data = bindings and state conditions; draw adds identifiers, theme/pointer/component roots and color functions; event adds pointer plus w/h/delta (components-v0.1 section 2). */
enum class BindingScope {data,draw,event};
Result<BindingExpression> parse_binding(const std::string& text,const Limits& limits,BindingScope scope=BindingScope::data);
}
