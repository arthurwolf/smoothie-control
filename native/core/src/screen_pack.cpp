// Compiled screen pack "SCPK" v1 codec (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md, Task 3.1).
//
// File layout (little-endian):
//   fixed header, 64 bytes
//     0 "SCPK" | 4 u16 format version | 6 u16 header_bytes | 8 u8 kind | 9 u8 stamp_origin (0 device, 1 pc) | 10 u16 zero
//     12 u32 compiler ABI | 16 u32 target string | 20 u32 source path string | 24 u64 source size | 32 i64 source mtime
//     40 u32 dependency count | 44 u32 link count | 48 u32 body_offset | 52 u32 body_bytes | 56 u32 string_table_offset
//     60 u32 string count
//   variable header: registry sha256, compiler sha256, source sha256, dependencies x {u32 path string, u64 size,
//     i64 mtime, sha256} (52 bytes each), links x u32 string, body sha256. header_bytes = 192 + 52 d + 4 l.
//   string table at header_bytes: count x {u32 offset, u32 length} (offsets relative to the text that follows, strings
//     contiguous in index order), the UTF-8 text, zero padding to a multiple of four.
//   body at body_offset (= aligned end of the string table), body_bytes long, ending the file.
// body sha256 covers [string_table_offset, end): the string table and the body.
//
// Body: one record tag ('S' screen, 'T' theme) and the definition. A struct is written as its fields in declaration
// order (the SC_FIELDS lists below, checked against contracts.hpp by structured bindings: a field count mismatch does not
// compile), preceded by a varint presence mask when it has optional fields. Scalars: bool one byte (0/1); enums and
// unsigned integers varint, range checked; signed integers zigzag varint; doubles as a varint (even: integer n as
// zigzag(n) << 1, exact for |n| <= 2^53; 1: eight raw IEEE bytes follow, finite and not integral, so every value has
// exactly one encoding); strings as string table indices. Vectors and maps: varint count then items; map keys strictly
// increasing. JsonValue: tag 0 null, 1 false, 2 true, 3 number, 4 string, 5 array, 6 object. shared_ptr values (component
// origins, part maps, draw lists): 0 null, 1 a new value inline, k + 2 the k-th value of that type already decoded;
// equal values are shared by content, so the decoder rebuilds the sharing the YAML decoder provides.
#include "internal.hpp"
#include "varint.hpp"
#include <smoothie_control/screen_pack.hpp>
#include <cstring>
#include <map>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>

namespace smoothie_control {
namespace {
using PartMap = std::map<std::string, PartStyle>;
constexpr std::size_t kFixedHeader = 64, kDependencyBytes = 52, kDigestBytes = 32;
constexpr std::uint64_t kMaxExactInteger = std::uint64_t(1) << 53;
constexpr std::uint8_t kScreenTag = 'S', kThemeTag = 'T';

// ---- Field lists (declaration order; structured bindings make a missing or extra field a compile error) ----
#define SC_FIELDS(Type, ...) \
 [[maybe_unused]] auto fields(Type& v) { auto& [__VA_ARGS__] = v; return std::tie(__VA_ARGS__); } \
 [[maybe_unused]] auto fields(const Type& v) { auto& [__VA_ARGS__] = v; return std::tie(__VA_ARGS__); }
SC_FIELDS(Length, kind, value)
SC_FIELDS(Insets, top, right, bottom, left)
SC_FIELDS(Inset, is_percent, value)
SC_FIELDS(LayoutDefinition, direction, width, height, basis, grow, shrink, min_width, min_height, shrink_explicit, max_width, max_height,
          min_width_percent, max_width_percent, min_height_percent, max_height_percent, padding, margin, aspect_ratio, gap, align, justify,
          wrap, overflow, outer_circle, focus_order, position, top, right, bottom, left, z, overlay, gap_token, padding_token, padding_set, margin_token)
SC_FIELDS(EdgeRing, top_left, bottom_right, width)
SC_FIELDS(BoxShadow, x, y, blur, spread, color)
SC_FIELDS(CornerBrackets, size, width, inset, color)
SC_FIELDS(BackdropShape, x, y, radius, color, softness)
SC_FIELDS(BackdropGrid, size, color, width)
SC_FIELDS(ThemeBackdrop, angle, stops, shapes, grid)
SC_FIELDS(NodeStyle, foreground, background, border_color, text_role, border_width, radius, opacity, edges, shadows, backdrop_blur, text_shadows, brackets)
SC_FIELDS(A11y, label, description, disabled_reason, role)
SC_FIELDS(GestureAction, kind, levels, path, macro_id, reorder_id, reorder_operation, value, values)
SC_FIELDS(Tone, frequency_hz, duration_ms)
// Preserve the layout of previously packed intents. Absolute XY appends a variant payload.
SC_FIELDS(AbsoluteMoveTarget, x, y, origin_x, origin_y, session_id, work_offset)
template <class Intent> auto machine_intent_pack_fields(Intent& v) {
 // The existing string slot carries either a console command or a listing prefix.
 // They are mutually exclusive, so older records keep the same field positions.
 auto& text = v.kind == MachineIntent::Kind::job_list ? v.prefix : v.text;
 return std::tie(v.kind, v.query_kind, v.axis, v.output_id, v.unit, v.path, text, v.axes, v.zero_axes, v.delta,
                 v.feed_rate, v.value, v.percent, v.tool, v.index, v.target, v.zero_axes_present);
}
auto fields(MachineIntent& v) { return machine_intent_pack_fields(v); }
auto fields(const MachineIntent& v) { return machine_intent_pack_fields(v); }
SC_FIELDS(DialogChoice, id, label)
SC_FIELDS(DialogInput, kind, max_length, min, max)
SC_FIELDS(DialogDefinition, id, text, choices, cancelable, input)
SC_FIELDS(Action, kind, gesture, target, mode, scope, key, plugin_id, entry, dialog_id, value, payload, result, asset, tone, intent, dialog,
          value_expr, expressions, condition, delay_ms, repeat, then, arguments)
SC_FIELDS(ChangeTrigger, id, watch, initial, then)
SC_FIELDS(PartLength, is_token, value, token)
SC_FIELDS(PartStyle, background, foreground, border_color, text_role, border_width, radius, opacity, edges, shadows, backdrop_blur, text_shadows, brackets)
SC_FIELDS(ComponentOrigin, kind, part, variant, parts)
SC_FIELDS(ListItem, key, text, value)
SC_FIELDS(NodeWidget, outlet, placeholder, value, min, max, step, max_length, secret, charset, animate_fps, items, window_start, window_size,
          selected_key, draw, view_box, fit, extensions)
SC_FIELDS(NodeDefinition, id, kind, layout, style, visible_when, enabled_when, a11y, bindings, events, on_change, children, text, short_text, asset,
          text_wrap, overflow, text_align, max_lines, component, widget, text_rotation, icon_stack)
SC_FIELDS(ScreenVariant, priority, min_width, max_width, min_height, max_height, density, shape, root, when)
SC_FIELDS(SourceLocation, path, byte_offset, source_line, source_column, end_byte_offset, end_line, end_column)
SC_FIELDS(ScreenParameter, values, default_value)
SC_FIELDS(ScreenDefinition, schema_version, id, root, title, title_bind, icon, icon_bind, requires_, theme, frame, variants, initial_focus, state_defaults, session_defaults, animate_fps,
          on_enter, on_leave, on_change, extensions, source_locations, parameters)
SC_FIELDS(TextToken, size, weight, line_height, letter_spacing, uppercase, mono)
SC_FIELDS(ThemeTokens::Focus, color, width)
SC_FIELDS(ThemeTokens::States, disabled_opacity, busy_label, error_label)
SC_FIELDS(ThemeTokens::Sound, enabled, volume)
SC_FIELDS(ThemeSizeClass, min_width, max_width, min_height, max_height, density, shape, spacing, radii, text_roles, short_labels, insets)
SC_FIELDS(ThemeCorners, mode, radius, controls, pill_controls, fields)
SC_FIELDS(ThemeTokens, schema_version, id, extends, colors, text, spacing, radii, borders, sizing, focus, states, sound, components, ramps, size_classes, short_labels,
          primitives, corners, backdrop, insets)
#undef SC_FIELDS
// ThemePartStyle adds `variants` to PartStyle; structured bindings cannot span a base and a derived class.
[[maybe_unused]] auto fields(ThemePartStyle& v) { return std::tuple_cat(fields(static_cast<PartStyle&>(v)), std::tie(v.variants, v.states)); }
[[maybe_unused]] auto fields(const ThemePartStyle& v) { return std::tuple_cat(fields(static_cast<const PartStyle&>(v)), std::tie(v.variants, v.states)); }

/** Number of values of each enum; a decoded value at or above it is corruption. Missing enums do not compile. */
template <class E> struct enum_size;
#define SC_ENUM(E, last) template <> struct enum_size<E> { static constexpr std::uint64_t value = std::uint64_t(E::last) + 1; };
SC_ENUM(PrimitiveKind, svg)
SC_ENUM(LayoutDefinition::Direction, column)
SC_ENUM(LayoutDefinition::Align, stretch)
SC_ENUM(LayoutDefinition::Justify, space_between)
SC_ENUM(LayoutDefinition::Overflow, scroll)
SC_ENUM(LayoutDefinition::Position, absolute)
SC_ENUM(Length::Kind, percent)
SC_ENUM(Viewport::Shape, round)
SC_ENUM(Action::Kind, invoke_entry)
SC_ENUM(Action::NavigationMode, replace)
SC_ENUM(Action::Scope, session)
SC_ENUM(GestureAction::Kind, screen_context_menu)
SC_ENUM(GestureAction::ReorderOperation, cancel)
template <> struct enum_size<MachineIntent::Kind> {
 static constexpr std::size_t value = std::extent_v<decltype(MachineIntent::names)>;
};
SC_ENUM(DialogInput::Kind, number)
SC_ENUM(ThemeCorners::Mode, rounded)
#undef SC_ENUM

// ---- Type traits ----
template <class T> struct is_optional : std::false_type {};
template <class T> struct is_optional<std::optional<T>> : std::true_type {};
template <class T> struct is_out_of_line : std::false_type {};
template <class T> struct is_out_of_line<OutOfLine<T>> : std::true_type {};
template <class T> struct is_vector : std::false_type {};
template <class T> struct is_vector<std::vector<T>> : std::true_type {};
template <class T> struct is_string_map : std::false_type {};
template <class V> struct is_string_map<std::map<std::string, V>> : std::true_type {};
template <class T> struct is_std_array : std::false_type {};
template <class T, std::size_t N> struct is_std_array<std::array<T, N>> : std::true_type {};
template <class T> struct is_shared : std::false_type {};
template <class T> struct is_shared<std::shared_ptr<const T>> : std::true_type {};
template <class T, class = void> struct has_fields : std::false_type {};
template <class T> struct has_fields<T, std::void_t<decltype(fields(std::declval<T&>()))>> : std::true_type {};
template <class T> constexpr bool optional_like = is_optional<T>::value || is_out_of_line<T>::value;
template <class Tuple> struct optional_count;
template <class... E> struct optional_count<std::tuple<E...>> { static constexpr unsigned value = (0u + ... + unsigned(optional_like<std::decay_t<E>>)); };
template <class> constexpr bool dependent_false = false;

// ---- Deep equality ----
template <class T> bool same(const T& a, const T& b);
template <class A, class B, std::size_t... I> bool same_fields(const A& a, const B& b, std::index_sequence<I...>) { return (same(std::get<I>(a), std::get<I>(b)) && ...); }
template <class T> bool same(const T& a, const T& b) {
 if constexpr (is_optional<T>::value) return a.has_value() == b.has_value() && (!a || same(*a, *b));
 else if constexpr (is_out_of_line<T>::value) return same(*a, *b);
 else if constexpr (is_shared<T>::value) return a == b || (a && b && same(*a, *b));
 else if constexpr (is_vector<T>::value || is_std_array<T>::value) {
  if (a.size() != b.size()) return false;
  for (std::size_t k = 0; k < a.size(); k++) if (!same(a[k], b[k])) return false;
  return true;
 } else if constexpr (is_string_map<T>::value) {
  if (a.size() != b.size()) return false;
  for (auto x = a.begin(), y = b.begin(); x != a.end(); ++x, ++y) if (x->first != y->first || !same(x->second, y->second)) return false;
  return true;
 } else if constexpr (has_fields<T>::value) {
  if constexpr (std::is_same_v<T, MachineIntent>)
   if (!same(a.absolute_target,b.absolute_target)) return false;
  const auto fa = fields(a), fb = fields(b);
  return same_fields(fa, fb, std::make_index_sequence<std::tuple_size_v<decltype(fa)>>{});
 } else return a == b;   // scalars, enums, strings, JsonValue
}

// ---- Writer ----
template <class T> struct SharedIndex { std::map<Bytes, std::uint32_t> by_content; std::unordered_map<const T*, std::uint32_t> by_pointer; std::uint32_t next = 0; };
struct WriterState {
 std::vector<std::string> strings; std::unordered_map<std::string, std::uint32_t> ids;
 std::tuple<SharedIndex<ComponentOrigin>, SharedIndex<PartMap>, SharedIndex<JsonValue>> shared;
 std::uint32_t intern(const std::string& text) {
  auto found = ids.find(text); if (found != ids.end()) return found->second;
  const auto id = std::uint32_t(strings.size()); strings.push_back(text); ids.emplace(text, id); return id;
 }
};
/** `key_mode` writes a self-contained canonical form (strings inline, shared values inline) used to find equal shared values. */
struct Writer {
 Bytes out; WriterState* state = nullptr; bool key_mode = false; bool ok = true;
 void varint(std::uint64_t value) { detail::write_varint(out, value); }
 void number(double value) {
  if (!std::isfinite(value)) { ok = false; return; }
  if (value == std::floor(value) && std::fabs(value) <= double(kMaxExactInteger) && !(value == 0 && std::signbit(value))) {
   varint(detail::zigzag_encode(std::int64_t(value)) << 1); return;
  }
  varint(1); std::uint64_t bits = 0; std::memcpy(&bits, &value, sizeof bits);
  for (int k = 0; k < 8; k++) out.push_back(std::uint8_t(bits >> (8 * k)));
 }
 void text(const std::string& value) {
  if (key_mode) { varint(value.size()); out.insert(out.end(), value.begin(), value.end()); return; }
  varint(state->intern(value));
 }
 void json(const JsonValue& value) {
  if (std::holds_alternative<std::nullptr_t>(value.data)) out.push_back(0);
  else if (auto flag = std::get_if<bool>(&value.data)) out.push_back(*flag ? 2 : 1);
  else if (auto n = std::get_if<double>(&value.data)) { out.push_back(3); number(*n); }
  else if (auto s = std::get_if<std::string>(&value.data)) { out.push_back(4); text(*s); }
  else if (auto a = std::get_if<JsonValue::Array>(&value.data)) { out.push_back(5); varint(a->size()); for (const auto& item : *a) json(item); }
  else { const auto& o = std::get<JsonValue::Object>(value.data); out.push_back(6); varint(o.size()); for (const auto& [k, item] : o) { text(k); json(item); } }
 }
 template <class T> void shared(const std::shared_ptr<const T>& value) {
  if (!value) { varint(0); return; }
  if (key_mode) { varint(1); put(*value); return; }
  auto& index = std::get<SharedIndex<T>>(state->shared);
  if (auto known = index.by_pointer.find(value.get()); known != index.by_pointer.end()) { varint(std::uint64_t(known->second) + 2); return; }
  Writer key; key.key_mode = true; key.put(*value);
  if (!key.ok) { ok = false; return; }
  if (auto known = index.by_content.find(key.out); known != index.by_content.end()) {
   index.by_pointer.emplace(value.get(), known->second); varint(std::uint64_t(known->second) + 2); return;
  }
  varint(1); put(*value);
  // Numbered after its content, as the decoder appends it after decoding that content (nested values come first).
  const auto id = index.next++; index.by_content.emplace(std::move(key.out), id); index.by_pointer.emplace(value.get(), id);
 }
 template <class T> void put(const T& value) {
  if constexpr (std::is_same_v<T, bool>) out.push_back(value ? 1 : 0);
  else if constexpr (std::is_enum_v<T>) { static_assert(enum_size<T>::value > 0); varint(std::uint64_t(value)); }
  else if constexpr (std::is_integral_v<T> && std::is_unsigned_v<T>) varint(value);
  else if constexpr (std::is_integral_v<T>) varint(detail::zigzag_encode(value));
  else if constexpr (std::is_same_v<T, double>) number(value);
  else if constexpr (std::is_same_v<T, std::string>) text(value);
  else if constexpr (std::is_same_v<T, JsonValue>) json(value);
  else if constexpr (is_vector<T>::value) { varint(value.size()); for (const auto& item : value) put(item); }
  else if constexpr (is_string_map<T>::value) { varint(value.size()); for (const auto& [k, item] : value) { text(k); put(item); } }
  else if constexpr (is_std_array<T>::value) { for (const auto& item : value) put(item); }
  else if constexpr (is_shared<T>::value) shared(value);
  else if constexpr (std::is_same_v<T, MachineIntent>) {
   record(value);
   if (value.kind == MachineIntent::Kind::move_absolute_xy)
    put(value.absolute_target.value_or(AbsoluteMoveTarget{}));
  }
  else if constexpr (has_fields<T>::value) record(value);
  else static_assert(dependent_false<T>, "no SCPK encoding for this type");
 }
 template <class T> void record(const T& value) {
  const auto all = fields(value);
  constexpr unsigned optionals = optional_count<std::decay_t<decltype(all)>>::value;
  static_assert(optionals < 64, "presence mask is one varint");
  if constexpr (optionals > 0) {
   std::uint64_t mask = 0; unsigned bit = 0;
   std::apply([&](const auto&... field) { (mark(field, mask, bit), ...); }, all);
   varint(mask);
  }
  std::apply([&](const auto&... field) { (put_field(field), ...); }, all);
 }
 template <class F> static void mark(const F& field, std::uint64_t& mask, unsigned& bit) {
  if constexpr (is_optional<F>::value) { if (field) mask |= std::uint64_t(1) << bit; ++bit; }
  else if constexpr (is_out_of_line<F>::value) { if (field.allocated()) mask |= std::uint64_t(1) << bit; ++bit; }
 }
 template <class F> void put_field(const F& field) {
  if constexpr (is_optional<F>::value) { if (field) put(*field); }
  else if constexpr (is_out_of_line<F>::value) { if (field.allocated()) put(*field); }
  else put(field);
 }
};

// ---- Header parsing ----
struct Failure { std::string code, message; std::size_t offset = 0; };
ScError to_error(const Failure& failure) {
 auto error = sc_error(failure.code, failure.message + " at byte " + std::to_string(failure.offset));
 error.details["offset"] = JsonValue(double(failure.offset));
 return error;
}
std::uint16_t u16_at(const std::uint8_t* p) { return std::uint16_t(p[0] | p[1] << 8); }
std::uint64_t u64_at(const std::uint8_t* p) { return std::uint64_t(detail::read_u32_le(p)) | std::uint64_t(detail::read_u32_le(p + 4)) << 32; }
void put_u16(Bytes& out, std::uint16_t v) { out.push_back(std::uint8_t(v)); out.push_back(std::uint8_t(v >> 8)); }
void put_u32(Bytes& out, std::uint32_t v) { for (int k = 0; k < 4; k++) out.push_back(std::uint8_t(v >> (8 * k))); }
void put_u64(Bytes& out, std::uint64_t v) { for (int k = 0; k < 8; k++) out.push_back(std::uint8_t(v >> (8 * k))); }
void put_digest(Bytes& out, const std::array<std::uint8_t, 32>& d) { out.insert(out.end(), d.begin(), d.end()); }
std::array<std::uint8_t, 32> digest(const std::uint8_t* data, std::size_t size) {
 const auto hex = detail::sha256(data, size); std::array<std::uint8_t, 32> out{};
 auto nibble = [](char c) { return std::uint8_t(c <= '9' ? c - '0' : c - 'a' + 10); };
 for (std::size_t k = 0; k < 32; k++) out[k] = std::uint8_t(nibble(hex[2 * k]) << 4 | nibble(hex[2 * k + 1]));
 return out;
}
std::array<std::uint8_t, 32> digest_at(const std::uint8_t* p) { std::array<std::uint8_t, 32> out{}; std::memcpy(out.data(), p, 32); return out; }
std::uint64_t align4(std::uint64_t n) { return (n + 3) & ~std::uint64_t(3); }

/** A validated header and string table over caller-owned bytes. */
struct Layout {
 PackHeader header; std::size_t header_bytes = 0, table = 0, body_offset = 0, body_bytes = 0;
 std::uint32_t target = 0, source = 0; std::vector<std::uint32_t> dependency_paths, links;
 std::vector<std::string_view> strings;
};
bool parse_layout(const std::uint8_t* data, std::size_t size, const Limits& limits, Layout& out, Failure& failure) {
 auto fail = [&](const char* code, const char* message, std::size_t offset) { failure = {code, message, offset}; return false; };
 if (!detail::validate_limits(limits).ok) return fail("pack_limits", "invalid decoder limits", 0);
 if ((!data && size) || size < kFixedHeader) return fail("pack_truncated", "pack shorter than its fixed header", size);
 if (std::memcmp(data, "SCPK", 4) != 0) return fail("pack_magic", "not a compiled screen pack", 0);
 if (u16_at(data + 4) != kPackFormatVersion) return fail("pack_version", "unsupported pack format version", 4);
 const std::uint8_t kind = data[8];
 if (kind != std::uint8_t(PackKind::screen) && kind != std::uint8_t(PackKind::theme) && kind != std::uint8_t(PackKind::library)) return fail("pack_kind", "unknown pack kind", 8);
 if (data[9] > 1) return fail("pack_layout", "unknown stamp origin", 9);
 if (data[10] || data[11]) return fail("pack_layout", "reserved header bytes are not zero", 10);
 if (detail::read_u32_le(data + 12) != kCompilerAbi) return fail("pack_abi", "pack compiled for another compiler ABI", 12);
 const std::uint64_t header_bytes = u16_at(data + 6), dependencies = detail::read_u32_le(data + 40), links = detail::read_u32_le(data + 44);
 const std::uint64_t body_offset = detail::read_u32_le(data + 48), body_bytes = detail::read_u32_le(data + 52), table = detail::read_u32_le(data + 56), count = detail::read_u32_le(data + 60);
 if (header_bytes != kFixedHeader + 3 * kDigestBytes + kDependencyBytes * dependencies + 4 * links + kDigestBytes) return fail("pack_layout", "header size does not match its dependency and link counts", 6);
 if (table != header_bytes) return fail("pack_layout", "string table does not follow the header", 56);
 const std::uint64_t total = body_offset + body_bytes;
 if (total > limits.max_document_bytes) return fail("pack_limits", "pack exceeds the document byte limit", 52);
 if (body_bytes == 0 || table + 8 * count > body_offset) return fail("pack_layout", "string table and body overlap", 48);
 if (size < header_bytes) return fail("pack_truncated", "pack shorter than its header", size);
 if (size < table + 8 * count) return fail("pack_truncated", "pack shorter than its string table", size);
 if (size > total) return fail("pack_layout", "bytes after the body", total);
 const std::uint8_t* entries = data + table; std::uint64_t text_bytes = 0;
 for (std::uint64_t k = 0; k < count; k++) {
  if (detail::read_u32_le(entries + 8 * k) != text_bytes) return fail("pack_string", "string offsets are not contiguous", std::size_t(table + 8 * k));
  text_bytes += detail::read_u32_le(entries + 8 * k + 4);
 }
 const std::uint64_t text_start = table + 8 * count;
 if (align4(text_start + text_bytes) != body_offset) return fail("pack_layout", "body does not follow the string table", 48);
 if (size < body_offset) return fail("pack_truncated", "pack shorter than its string table", size);
 for (std::uint64_t at = text_start + text_bytes; at < body_offset; at++) if (data[at]) return fail("pack_layout", "string table padding is not zero", std::size_t(at));
 out.strings.clear(); out.strings.reserve(std::size_t(count));
 for (std::uint64_t k = 0; k < count; k++) {
  const std::uint64_t at = text_start + detail::read_u32_le(entries + 8 * k), length = detail::read_u32_le(entries + 8 * k + 4);
  const std::string_view text(reinterpret_cast<const char*>(data + at), std::size_t(length));
  if (length > limits.max_string_bytes) return fail("pack_limits", "string exceeds the string byte limit", std::size_t(at));
  if (!detail::valid_utf8(text)) return fail("pack_string", "string is not UTF-8", std::size_t(at));
  out.strings.push_back(text);
 }
 auto index = [&](std::size_t at, std::uint32_t& id) { id = detail::read_u32_le(data + at); return id < count; };
 if (!index(16, out.target) || !index(20, out.source)) return fail("pack_string", "header string index out of range", 16);
 PackHeader& h = out.header;
 h = PackHeader{}; h.kind = PackKind(kind); h.pc_stamps = data[9] == 1;
 h.registry_sha256 = digest_at(data + 64); h.compiler_sha256 = digest_at(data + 96);
 h.target = std::string(out.strings[out.target]); h.source_path = std::string(out.strings[out.source]);
 h.source = {u64_at(data + 24), std::int64_t(u64_at(data + 32)), digest_at(data + 128)};
 out.dependency_paths.assign(std::size_t(dependencies), 0); out.links.assign(std::size_t(links), 0);
 std::size_t at = 160;
 for (std::size_t k = 0; k < dependencies; k++, at += kDependencyBytes) {
  if (!index(at, out.dependency_paths[k])) return fail("pack_string", "dependency path index out of range", at);
  h.dependencies.push_back({std::string(out.strings[out.dependency_paths[k]]), {u64_at(data + at + 4), std::int64_t(u64_at(data + at + 12)), digest_at(data + at + 20)}});
 }
 for (std::size_t k = 0; k < links; k++, at += 4) {
  if (!index(at, out.links[k])) return fail("pack_string", "link index out of range", at);
  h.links.emplace_back(out.strings[out.links[k]]);
 }
 out.header_bytes = std::size_t(header_bytes); out.table = std::size_t(table); out.body_offset = std::size_t(body_offset); out.body_bytes = std::size_t(body_bytes);
 return true;
}
/** Full-pack checks before a body decode: the whole pack present, the expected kind and an intact string table and body. */
bool check_body(const std::uint8_t* data, std::size_t size, const Layout& layout, PackKind kind, Failure& failure) {
 if (size < layout.body_offset + layout.body_bytes) { failure = {"pack_truncated", "pack shorter than its body", size}; return false; }
 if (layout.header.kind != kind) { failure = {"pack_kind", "pack holds another kind of definition", 8}; return false; }
 if (digest(data + layout.table, size - layout.table) != digest_at(data + layout.header_bytes - kDigestBytes)) {
  failure = {"pack_body_digest", "string table or body does not match its digest (torn or modified write)", layout.header_bytes - kDigestBytes};
  return false;
 }
 return true;
}

// ---- Reader ----
struct Reader {
 const std::uint8_t* base; const std::uint8_t* cursor; const std::uint8_t* end;
 const std::vector<std::string_view>& strings; const Limits& limits;
 std::size_t depth = 0, max_depth = 0, node_depth = 0, nodes = 0, max_nodes = 0, json_depth = 0, cost = 0, budget = 0;
 std::tuple<std::vector<std::shared_ptr<const ComponentOrigin>>, std::vector<std::shared_ptr<const PartMap>>, std::vector<std::shared_ptr<const JsonValue>>> shared_values;
 Failure failure;
 Reader(const std::uint8_t* data, const Layout& layout, const Limits& l)
     : base(data), cursor(data + layout.body_offset), end(data + layout.body_offset + layout.body_bytes), strings(layout.strings), limits(l) {
  max_depth = 4 * l.max_depth; max_nodes = l.max_nodes + l.max_expanded_nodes; budget = 16 * l.max_document_bytes;
 }
 bool fail(const char* code, const char* message) { failure = {code, message, std::size_t(cursor - base)}; return false; }
 bool corrupt(const char* message) { return fail("pack_record", message); }
 std::uint64_t left() const { return std::uint64_t(end - cursor); }
 bool charge(std::uint64_t bytes) { cost += std::size_t(std::min<std::uint64_t>(bytes, budget + 1)); return cost <= budget || fail("pack_limits", "decoded definition exceeds the memory budget"); }
 bool varint(std::uint64_t& value) { return detail::read_varint(cursor, end, value) || corrupt("truncated or overlong varint"); }
 bool count(std::uint64_t& value) { return varint(value) && (value <= left() || corrupt("item count exceeds the bytes left")); }
 bool number(double& value) {
  std::uint64_t raw = 0; if (!varint(raw)) return false;
  if ((raw & 1) == 0) {
   const std::int64_t n = detail::zigzag_decode(raw >> 1);
   if (n > std::int64_t(kMaxExactInteger) || n < -std::int64_t(kMaxExactInteger)) return corrupt("integer outside the exact double range");
   value = double(n); return true;
  }
  if (raw != 1 || left() < 8) return corrupt("invalid number encoding");
  std::uint64_t bits = 0; for (int k = 7; k >= 0; k--) bits = bits << 8 | cursor[k]; cursor += 8;
  std::memcpy(&value, &bits, sizeof value);
  if (!std::isfinite(value)) return corrupt("non-finite number");
  if (value == std::floor(value) && std::fabs(value) <= double(kMaxExactInteger) && !(value == 0 && std::signbit(value))) return corrupt("integral number not in integer form");
  return true;
 }
 bool text(std::string& value) {
  std::uint64_t id = 0; if (!varint(id)) return false;
  if (id >= strings.size()) return fail("pack_string", "string index out of range");
  const auto view = strings[std::size_t(id)];
  if (view.size() > 15 && !charge(view.size() + 1)) return false;
  value.assign(view.data(), view.size()); return true;
 }
 bool json(JsonValue& value) {
  if (cursor >= end) return corrupt("truncated value");
  const std::uint8_t tag = *cursor++;
  switch (tag) {
   case 0: value = JsonValue(nullptr); return true;
   case 1: value = JsonValue(false); return true;
   case 2: value = JsonValue(true); return true;
   case 3: { double n = 0; if (!number(n)) return false; value = JsonValue(n); return true; }
   case 4: { std::string s; if (!text(s)) return false; value = JsonValue(std::move(s)); return true; }
   case 5: case 6: break;
   default: return corrupt("unknown value tag");
  }
  if (json_depth >= limits.max_depth || depth >= max_depth) return fail("pack_limits", "value nesting exceeds the depth limit");
  std::uint64_t items = 0; if (!count(items)) return false;
  if (items > (tag == 5 ? limits.max_sequence_items : limits.max_mapping_properties)) return fail("pack_limits", "value exceeds the item limit");
  ++json_depth; ++depth;
  bool ok = true;
  if (tag == 5) {
   JsonValue::Array array; array.reserve(detail::bounded_reserve(items));
   ok = charge(items * sizeof(JsonValue));
   for (std::uint64_t k = 0; ok && k < items; k++) { array.emplace_back(); ok = json(array.back()); }
   if (ok) value = JsonValue(std::move(array));
  } else {
   JsonValue::Object object;
   ok = charge(items * (sizeof(JsonValue::Object::value_type) + 4 * sizeof(void*)));
   for (std::uint64_t k = 0; ok && k < items; k++) {
    std::string key; ok = text(key);
    if (ok && !object.empty() && !(object.rbegin()->first < key)) ok = corrupt("object keys out of order");
    if (ok) ok = json(object.emplace_hint(object.end(), std::move(key), JsonValue())->second);
   }
   if (ok) value = JsonValue(std::move(object));
  }
  --json_depth; --depth;
  return ok;
 }
 template <class T> bool shared(std::shared_ptr<const T>& value) {
  std::uint64_t code = 0; if (!varint(code)) return false;
  auto& table = std::get<std::vector<std::shared_ptr<const T>>>(shared_values);
  if (code == 0) { value = nullptr; return true; }
  if (code == 1) {
   auto fresh = std::make_shared<T>();
   if (!charge(sizeof(T) + 4 * sizeof(void*)) || !get(*fresh)) return false;
   table.push_back(fresh); value = std::move(fresh); return true;
  }
  if (code - 2 >= table.size()) return corrupt("shared value reference out of range");
  value = table[std::size_t(code - 2)]; return true;
 }
 template <class T> bool get(T& value) {
  if constexpr (std::is_same_v<T, bool>) {
   if (cursor >= end || *cursor > 1) return corrupt("invalid boolean");
   value = *cursor++ == 1; return true;
  } else if constexpr (std::is_enum_v<T>) {
   std::uint64_t raw = 0; if (!varint(raw)) return false;
   if (raw >= enum_size<T>::value) return corrupt("enum value out of range");
   value = T(raw); return true;
  } else if constexpr (std::is_integral_v<T> && std::is_unsigned_v<T>) {
   std::uint64_t raw = 0; if (!varint(raw)) return false;
   if (raw > std::uint64_t(std::numeric_limits<T>::max())) return corrupt("integer out of range");
   value = T(raw); return true;
  } else if constexpr (std::is_integral_v<T>) {
   std::uint64_t raw = 0; if (!varint(raw)) return false;
   const std::int64_t n = detail::zigzag_decode(raw);
   if (n < std::int64_t(std::numeric_limits<T>::min()) || n > std::int64_t(std::numeric_limits<T>::max())) return corrupt("integer out of range");
   value = T(n); return true;
  } else if constexpr (std::is_same_v<T, double>) return number(value);
  else if constexpr (std::is_same_v<T, std::string>) return text(value);
  else if constexpr (std::is_same_v<T, JsonValue>) return json(value);
  else if constexpr (is_vector<T>::value) {
   std::uint64_t items = 0; if (!count(items) || !charge(items * sizeof(typename T::value_type))) return false;
   if (!enter()) return false;
   value.reserve(detail::bounded_reserve(items));
   for (std::uint64_t k = 0; k < items; k++) { value.emplace_back(); if (!get(value.back())) return false; }
   --depth; return true;
  } else if constexpr (is_string_map<T>::value) {
   std::uint64_t items = 0; if (!count(items) || !charge(items * (sizeof(typename T::value_type) + 4 * sizeof(void*)))) return false;
   if (!enter()) return false;
   for (std::uint64_t k = 0; k < items; k++) {
    std::string key; if (!text(key)) return false;
    if (!value.empty() && !(value.rbegin()->first < key)) return corrupt("map keys out of order");
    if (!get(value.emplace_hint(value.end(), std::move(key), typename T::mapped_type())->second)) return false;
   }
   --depth; return true;
  } else if constexpr (is_std_array<T>::value) {
   for (auto& item : value) if (!get(item)) return false;
   return true;
  } else if constexpr (is_shared<T>::value) return shared(value);
  else if constexpr (std::is_same_v<T, NodeDefinition>) {
   if (node_depth > limits.max_depth) return fail("pack_limits", "node nesting exceeds the depth limit");
   if (++nodes > max_nodes) return fail("pack_limits", "node count exceeds the node limit");
   ++node_depth; const bool ok = record(value); --node_depth; return ok;
  } else if constexpr (std::is_same_v<T, MachineIntent>) {
   if (!record(value)) return false;
   // record() binds the fields before reading the discriminant.
   if (value.kind == MachineIntent::Kind::job_list) value.prefix.swap(value.text);
   if (value.kind != MachineIntent::Kind::move_absolute_xy) return true;
   return get(value.absolute_target.emplace());
  } else if constexpr (has_fields<T>::value) return record(value);
  else static_assert(dependent_false<T>, "no SCPK decoding for this type");
 }
 bool enter() { return ++depth <= max_depth || fail("pack_limits", "record nesting exceeds the depth limit"); }
 template <class T> bool record(T& value) {
  if (!enter()) return false;
  auto all = fields(value);
  constexpr unsigned optionals = optional_count<std::decay_t<decltype(all)>>::value;
  std::uint64_t mask = 0;
  if constexpr (optionals > 0) {
   if (!varint(mask)) return false;
   if (mask >> optionals) return corrupt("unknown presence bits");
  }
  unsigned bit = 0; bool ok = true;
  std::apply([&](auto&... field) { ((ok = ok && get_field(field, mask, bit)), ...); }, all);
  if (ok) --depth;
  return ok;
 }
 template <class F> bool get_field(F& field, std::uint64_t mask, unsigned& bit) {
  if constexpr (is_optional<F>::value) {
   if (!(mask >> bit++ & 1)) { field.reset(); return true; }
   field.emplace(); return get(*field);
  } else if constexpr (is_out_of_line<F>::value) {
   if (!(mask >> bit++ & 1)) return true;
   return charge(sizeof(*field)) && get(field.edit());
  } else return get(field);
 }
};

template <class T> bool decode_body(const std::uint8_t* data, std::size_t size, const Limits& limits, const Layout& layout,
                                    PackKind kind, std::uint8_t tag, T& out, Failure& failure) {
 if (!check_body(data, size, layout, kind, failure)) return false;
 Reader reader(data, layout, limits);
 if (*reader.cursor != tag) { failure = {"pack_record", "unknown root record tag", layout.body_offset}; return false; }
 ++reader.cursor;
 if (!reader.get(out)) { failure = reader.failure; return false; }
 if (reader.cursor != reader.end) { failure = {"pack_record", "bytes after the root record", std::size_t(reader.cursor - data)}; return false; }
 return true;
}

template <class T> bool decode_body(const std::uint8_t* data, std::size_t size, const Limits& limits,
                                    PackKind kind, std::uint8_t tag, T& out, Failure& failure) {
 Layout layout;
 return parse_layout(data, size, limits, layout, failure) &&
     decode_body(data, size, limits, layout, kind, tag, out, failure);
}

/** Header fields that index the string table. */
struct HeaderStrings { std::uint32_t target = 0, source = 0; std::vector<std::uint32_t> dependency_paths, links; };
/** Writes the header in front of `tail` (string table, padding, body); empty when a count or offset does not fit. */
Bytes assemble(const PackHeader& header, PackKind kind, bool pc_stamps, const HeaderStrings& ids, std::uint64_t string_count, const std::uint8_t* tail,
               std::size_t tail_bytes, std::size_t body_in_tail) {
 const std::uint64_t header_bytes = kFixedHeader + 3 * kDigestBytes + kDependencyBytes * ids.dependency_paths.size() + 4 * ids.links.size() + kDigestBytes;
 const std::uint64_t body_offset = header_bytes + body_in_tail, body_bytes = tail_bytes - body_in_tail;
 if (header_bytes > 0xFFFF || header_bytes + tail_bytes > 0xFFFFFFFFu || string_count > 0xFFFFFFFFu || body_bytes == 0 || body_in_tail % 4) return {};
 Bytes out; out.reserve(std::size_t(header_bytes) + tail_bytes);
 out.insert(out.end(), {'S', 'C', 'P', 'K'}); put_u16(out, kPackFormatVersion); put_u16(out, std::uint16_t(header_bytes));
 out.push_back(std::uint8_t(kind)); out.push_back(pc_stamps ? 1 : 0); put_u16(out, 0); put_u32(out, kCompilerAbi);
 put_u32(out, ids.target); put_u32(out, ids.source); put_u64(out, header.source.size); put_u64(out, std::uint64_t(header.source.mtime));
 put_u32(out, std::uint32_t(ids.dependency_paths.size())); put_u32(out, std::uint32_t(ids.links.size()));
 put_u32(out, std::uint32_t(body_offset)); put_u32(out, std::uint32_t(body_bytes)); put_u32(out, std::uint32_t(header_bytes)); put_u32(out, std::uint32_t(string_count));
 put_digest(out, header.registry_sha256); put_digest(out, header.compiler_sha256); put_digest(out, header.source.sha256);
 for (std::size_t k = 0; k < ids.dependency_paths.size(); k++) {
  const auto& stamp = header.dependencies[k].stamp;
  put_u32(out, ids.dependency_paths[k]); put_u64(out, stamp.size); put_u64(out, std::uint64_t(stamp.mtime)); put_digest(out, stamp.sha256);
 }
 for (auto link : ids.links) put_u32(out, link);
 put_digest(out, digest(tail, tail_bytes));
 out.insert(out.end(), tail, tail + tail_bytes);
 return out;
}

template <class T> Bytes encode(const PackHeader& header, PackKind kind, std::uint8_t tag, const T& definition) {
 if (header.dependencies.size() > 0xFFFF || header.links.size() > 0xFFFF) return {};
 WriterState state; HeaderStrings ids;
 ids.target = state.intern(header.target); ids.source = state.intern(header.source_path);
 for (const auto& dependency : header.dependencies) ids.dependency_paths.push_back(state.intern(dependency.path));
 for (const auto& link : header.links) ids.links.push_back(state.intern(link));
 Writer writer; writer.state = &state;
 writer.out.push_back(tag); writer.put(definition);
 if (!writer.ok) return {};
 Bytes tail; std::uint64_t offset = 0;
 for (const auto& s : state.strings) {
  if (s.size() > 0xFFFFFFFFu || offset > 0xFFFFFFFFu) return {};
  put_u32(tail, std::uint32_t(offset)); put_u32(tail, std::uint32_t(s.size())); offset += s.size();
 }
 for (const auto& s : state.strings) tail.insert(tail.end(), s.begin(), s.end());
 while (tail.size() % 4) tail.push_back(0);
 const std::size_t body_in_tail = tail.size();
 tail.insert(tail.end(), writer.out.begin(), writer.out.end());
 return assemble(header, kind, header.pc_stamps, ids, state.strings.size(), tail.data(), tail.size(), body_in_tail);
}

Limits permissive_limits() { Limits l; l.max_document_bytes = 16777216; l.max_string_bytes = 1048576; return l; }
}

Result<PackHeader> read_pack_header(const std::uint8_t* data, std::size_t size, const Limits& limits) {
 Layout layout; Failure failure;
 if (!parse_layout(data, size, limits, layout, failure)) return Result<PackHeader>::failure(to_error(failure));
 return Result<PackHeader>::success(std::move(layout.header));
}

Result<std::shared_ptr<const ScreenDefinition>> decode_screen_pack(const std::uint8_t* data, std::size_t size, const Limits& limits) {
 auto definition = std::make_shared<ScreenDefinition>(); Failure failure;
 if (!decode_body(data, size, limits, PackKind::screen, kScreenTag, *definition, failure)) return Result<std::shared_ptr<const ScreenDefinition>>::failure(to_error(failure));
 return Result<std::shared_ptr<const ScreenDefinition>>::success(std::move(definition));
}

Result<std::shared_ptr<const ScreenDefinition>> admit_adaptive_screen_pack(
    const Bytes& pack, const Bytes& effective_source, const AdaptiveScreenPackAdmission& admission,
    const Limits& limits) {
 using Output = Result<std::shared_ptr<const ScreenDefinition>>;
 if (pack.size() > limits.max_document_bytes || effective_source.size() > limits.max_document_bytes)
  return Output::failure(sc_error("pack_limits", "Screen pack or source exceeds the document byte limit"));
 if (admission.expected_pack_sha256.size() != 64 || detail::sha256(pack) != admission.expected_pack_sha256)
  return Output::failure(sc_error("pack_identity", "Screen pack did not match the trusted digest"));
 Layout layout;
 Failure failure;
 if (!parse_layout(pack.data(), pack.size(), limits, layout, failure)) return Output::failure(to_error(failure));
 const auto& identity = layout.header;
 if (identity.kind != PackKind::screen || identity.target != kAdaptivePackTarget ||
     identity.source_path != admission.source_path || identity.registry_sha256 != admission.registry_sha256)
  return Output::failure(sc_error("pack_identity", "Screen pack did not match the adaptive target, path or registry"));
 if (identity.source.size != effective_source.size() ||
     identity.source.sha256 != digest(effective_source.data(), effective_source.size()))
  return Output::failure(sc_error("pack_source", "Screen pack did not match the effective source revision"));
 if (identity.dependencies.size() != admission.dependencies.size())
  return Output::failure(sc_error("pack_dependency", "Screen pack dependencies did not match the package revision"));
 auto current = admission.dependencies.begin();
 for (const auto& dependency : identity.dependencies) {
  if (current->first != dependency.path || current->second.size != dependency.stamp.size ||
      current->second.sha256 != dependency.stamp.sha256)
   return Output::failure(sc_error("pack_dependency", "Screen pack dependency changed: " + dependency.path));
  ++current;
 }
 auto definition = std::make_shared<ScreenDefinition>();
 if (!decode_body(pack.data(), pack.size(), limits, layout, PackKind::screen, kScreenTag, *definition, failure))
  return Output::failure(to_error(failure));
 return Output::success(std::move(definition));
}

Result<ThemeDefinition> decode_theme_pack(const std::uint8_t* data, std::size_t size, const Limits& limits) {
 ThemeDefinition definition; Failure failure;
 if (!decode_body(data, size, limits, PackKind::theme, kThemeTag, definition, failure)) return Result<ThemeDefinition>::failure(to_error(failure));
 return Result<ThemeDefinition>::success(std::move(definition));
}

Bytes encode_pack(const PackHeader& header, const ScreenDefinition& definition) { return encode(header, PackKind::screen, kScreenTag, definition); }
Bytes encode_pack(const PackHeader& header, const ThemeDefinition& definition) { return encode(header, PackKind::theme, kThemeTag, definition); }

Bytes restamp_pack(const Bytes& pack, const PackStamp& source, const std::vector<PackDependency>& deps) {
 const Limits limits = permissive_limits(); Layout layout; Failure failure;
 if (!parse_layout(pack.data(), pack.size(), limits, layout, failure) || !check_body(pack.data(), pack.size(), layout, layout.header.kind, failure)) return {};
 if (deps.size() > 0xFFFF) return {};
 std::vector<std::uint32_t> dependency_paths;
 for (const auto& dependency : deps) {
  const auto found = std::find(layout.strings.begin(), layout.strings.end(), std::string_view(dependency.path));
  if (found == layout.strings.end()) return {};
  dependency_paths.push_back(std::uint32_t(found - layout.strings.begin()));
 }
 PackHeader header = layout.header; header.source = source; header.dependencies = deps;
 const HeaderStrings ids{layout.target, layout.source, std::move(dependency_paths), layout.links};
 // The string table and body move with the header unchanged, so their digest is unchanged too.
 return assemble(header, layout.header.kind, false, ids, layout.strings.size(), pack.data() + layout.table, pack.size() - layout.table, layout.body_offset - layout.table);
}

std::string target_key(const Viewport& viewport) {
 if (viewport.shape == Viewport::Shape::round) return "round-" + detail::js_number_text(viewport.width);
 return "rect-" + detail::js_number_text(viewport.width) + "x" + detail::js_number_text(viewport.height);
}

PackError pack_error(const ScError& error) {
 PackError out{error.code, 0};
 auto found = error.details.find("offset");
 if (found != error.details.end())
  if (auto n = std::get_if<double>(&found->second.data); n && *n >= 0 && *n <= 4294967295.0) out.offset = std::uint32_t(*n);
 return out;
}

bool operator==(const ScreenDefinition& a, const ScreenDefinition& b) { return same(a, b); }
bool operator==(const ThemeTokens& a, const ThemeTokens& b) { return same(a, b); }
}
