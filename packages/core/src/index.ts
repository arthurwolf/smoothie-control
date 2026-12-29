// Public API of @smoothie-control/core: the one C++ engine (native/core) compiled to WebAssembly. The module is
// instantiated by a top-level await when this package is first imported, so every function below is synchronous and
// ready before a host's first layout. Only browser-side readers of engine output (frame_reader, gesture_tester) are
// TypeScript.
export { create_probing_machine, type ProbeFacts, type ProbeQualification } from "./engine/machine_operations.ts";
export { create_runtime, render_screen_edit_preview } from "./engine/runtime_operations.ts";
export { decode_interface_metadata, decode_package_metadata, normalize_content_path, read_restricted_yaml } from "./engine/content_operations.ts";
export { decode_screen, decode_screen_value, type DecodeOptions } from "./engine/screen_operations.ts";
export {
    entry_operation, compile_screen_edit_preview, customize_screen_yaml, decode_locale, decode_theme, default_gesture_bindings, DEFAULT_ROUND_LAYOUT, effective_gesture_bindings,
    effective_round_layout, GESTURE_ACTION_CATALOGUE, gesture_action_label, INTERFACE_SELECTOR_PATH, PressRecognizer, resolve_theme, round_geometry,
    select_root, valid_interface_settings, validate_favorite_configuration, validate_gesture_action, validate_gesture_configuration,
    identify_screen_parameters, type ScreenParameterIdentity, type RoundGeometry, type VariantSnapshot,
    theme_color,
    resolve_color,
    part_style,
} from "./engine/host_operations.ts";
export { is_interactive } from "./frame_reader.ts";
export { GestureTester, type GesturePreview } from "./gesture_tester.ts";
export { ScreenAiEditSession, type ScreenAiEditAttempt, type ScreenAiEditScope, type ScreenAiEditTarget } from "./engine/screen_ai_edit_session.ts";
