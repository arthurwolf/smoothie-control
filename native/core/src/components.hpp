#pragma once
#include "internal.hpp"
#include <functional>
// Library component expansion (components-v0.1 section 5). Mirrors packages/core/src/components/{registry,template,expander}.ts.
// The expander turns one authored node of a registry kind into the plain primitive node tree it stands for; the screen
// decoder then validates that tree exactly like hand-written nodes. Registry kinds are looked up lazily, one kind at a time;
// the registry may share decoded kinds across decodes and each ExpansionState pins the ones it uses. No exceptions are used.
namespace smoothie_control::detail {
/** Reserved object key carrying expansion metadata on generated or spliced nodes: [source pointer, level|null, origin index|null]. */
inline constexpr const char* kMetaKey="\x01";
struct ExpansionState;
struct ExpansionDeleter {void operator()(ExpansionState*) const;};
using ExpansionPtr=std::unique_ptr<ExpansionState,ExpansionDeleter>;
ExpansionPtr create_expansion_state(const ComponentRegistry& registry,const Limits& limits);
/** True when the kind is registered (and not a primitive kind). */
bool is_library_kind(ExpansionState& state,const std::string& kind);
struct NodeMeta {std::optional<std::string> pointer;std::size_t level=0;std::shared_ptr<const ComponentOrigin> origin;};
/** Metadata of a node produced by (or spliced through) an expansion; empty for authored nodes. */
NodeMeta node_meta(const ExpansionState& state,const JsonValue& node);
/** Expands one use of a library kind. `level` is 0 for authored nodes. Errors carry details.content_pointer. */
Result<JsonValue> expand_component(const JsonValue& use,const std::string& pointer,std::size_t level,ExpansionState& state);
/** `<id>.<name>` screen-scope state defaults of every instance expanded so far. */
const JsonValue::Object& expansion_state_defaults(const ExpansionState& state);
/** `<id>.<name>` session-scope defaults (seeded into the session store only when the key is absent). */
const JsonValue::Object& expansion_session_defaults(const ExpansionState& state);
/** True when authored content uses the reserved metadata key anywhere. */
bool contains_reserved_key(const JsonValue& value);
// Template language (template.cpp).
/** `{{= expr}}` placeholders (components-v0.1 section 10.7) have `is_expr` set, an empty `path` and the arithmetic text in `expr`. */
struct Placeholder {std::vector<std::string> path;std::string filter;bool is_expr=false;std::string expr;std::size_t start=0,end=0;};
struct ScanResult {bool ok=true;std::vector<Placeholder> refs;std::string message;};
ScanResult scan_placeholders(const std::string& text);
/** Resolution of one placeholder: value, unset, bound (text = bound expression), lookup (text = state lookup expression) or error (text = message). */
struct Resolved {enum class Kind{value,unset,bound,lookup,error};Kind kind=Kind::unset;JsonValue value;std::string text;};
using Resolver=std::function<Resolved(const Placeholder&)>;
/** Expression text for a literal substituted into an "=" expression; nullopt for arrays and objects. */
std::optional<std::string> literal_text(const JsonValue& value);
/** Plain-text form of a scalar substituted into the middle of text. */
std::optional<std::string> plain_text(const JsonValue& value);
struct ConditionResult {bool ok=false,value=false;std::string message;};
ConditionResult evaluate_condition(const std::string& text,const Resolver& resolve);
/** Result of folding `{{= expr}}` to one constant (number, text or boolean). */
struct FoldResult {bool ok=false;JsonValue value;std::string message;};
FoldResult fold_expression(const std::string& text,const Resolver& resolve);
Result<JsonValue> parse_json_text(const std::string& text);
/** True for a well-formed library kind name (lower-case letter, then lower-case letters, digits or underscores). */
bool is_component_kind_name(const std::string& kind);
/** Problem of one decoded registry definition (name, nesting/forbidden keys, required sections), or nullopt when usable. Shared by every registry implementation. */
std::optional<std::string> component_definition_problem(const std::string& kind,const JsonValue& value);
}
