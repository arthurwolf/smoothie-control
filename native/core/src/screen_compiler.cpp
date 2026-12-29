#include "internal.hpp"
#include "frame_compose.hpp"
#include <smoothie_control/screen_compiler.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
// Screen compiler library (plan Task 3.3): source YAML -> SCPK v1 pack for one target viewport. See screen_compiler.hpp
// for the dependency rules. Never throws; every failure is a CompileDiagnostic.
namespace smoothie_control {
namespace {
using Digest = std::array<std::uint8_t, 32>;

Digest digest_from_hex(std::string_view hex) {
    Digest out{};
    auto nibble = [](char c) -> int { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0; };
    for (std::size_t k = 0; k < 32 && 2 * k + 1 < hex.size(); k++) out[k] = std::uint8_t(nibble(hex[2 * k]) << 4 | nibble(hex[2 * k + 1]));
    return out;
}
Digest digest_of(const Bytes& bytes) { return digest_from_hex(detail::sha256(bytes.data(), bytes.size())); }

/** Relative path of `/`-separated segments, none empty, `.` or `..`. */
bool valid_relative(std::string_view path) {
    if (path.empty() || path.front() == '/' || path.find('\\') != std::string_view::npos) return false;
    std::size_t start = 0;
    while (start <= path.size()) {
        const auto end = std::min(path.find('/', start), path.size());
        const auto segment = path.substr(start, end - start);
        if (segment.empty() || segment == "." || segment == "..") return false;
        start = end + 1;
    }
    return true;
}
std::string folder_of(std::string_view source) {
    const auto slash = source.find('/');
    return slash == std::string_view::npos ? std::string() : std::string(source.substr(0, slash));
}
bool is_yaml(std::string_view path) {
    auto ends = [&](std::string_view suffix) { return path.size() > suffix.size() && path.substr(path.size() - suffix.size()) == suffix; };
    return ends(".yaml") || ends(".yml");
}
std::string base_name(std::string_view path) {
    const auto slash = path.rfind('/');
    return std::string(slash == std::string_view::npos ? path : path.substr(slash + 1));
}

class Compilation {
public:
    explicit Compilation(const CompileInput& input) : in_(input), registry_(input.registry) {}

    CompileResult run() {
        CompileResult out;
        if (!prepare(out)) return finish(out);
        const auto source = in_.read(in_.source_path);
        if (!source) { fail(in_.source_path, "source_missing", "The source file does not exist"); return finish(out); }
        PackHeader& h = out.header;
        h.pc_stamps = in_.pc_stamps;
        h.registry_sha256 = registry_digest_;
        h.compiler_sha256 = in_.compiler_sha256 ? *in_.compiler_sha256 : compiler_identity_sha256();
        h.target = in_.retain_adaptive_variants ? kAdaptivePackTarget : target_key(in_.target);
        h.source_path = in_.source_path;
        h.source = PackStamp{source->stamp.size, source->stamp.mtime, digest_of(source->bytes)};
        Bytes pack;
        if (is_package_theme()) {
            h.kind = PackKind::theme;
            auto theme = decode_theme(source->bytes, in_.limits, in_.source_path);
            if (!theme.ok) { fail(in_.source_path, theme.error); return finish(out); }
            if (theme.value.extends) check_theme_chain(in_.source_path, *theme.value.extends);
            if (!diagnostics_.empty()) return finish(out);
            h.dependencies = dependency_list();
            pack = encode_pack(h, theme.value);
        } else {
            h.kind = PackKind::screen;
            auto screen = detail::decode_screen_bytes(source->bytes, in_.limits, in_.source_path, registry_, prune_viewport());
            if (!screen.ok) { fail(in_.source_path, screen.error); return finish(out); }
            if (screen.value.theme) {
                const auto path = reference(in_.source_path, *screen.value.theme, "theme");
                if (!path.empty()) check_theme_file(path, 0);
            }
            if (screen.value.frame && *screen.value.frame != "none") {
                const auto path = reference(in_.source_path, *screen.value.frame, "frame");
                if (!path.empty()) check_frame(path);
            }
            if (!diagnostics_.empty()) return finish(out);
            h.dependencies = dependency_list();
            h.links = links_of(screen.value);
            pack = encode_pack(h, screen.value);
            if (prune_viewport() && pack.size() > in_.limits.max_document_bytes &&
                (!screen.value.frame || *screen.value.frame == "none")) {
                // Fixed panels can match both a general layout and a dedicated
                // rail. Drop only roots that can never win on this viewport.
                // Keep indices, validated bindings, defaults and link metadata.
                auto& variants = screen.value.variants;
                bool reduced = false;
                for (auto& candidate : variants) {
                    if (candidate.root.id.empty()) continue;
                    for (const auto& other : variants) {
                        if (other.root.id.empty() || !detail::variant_fits(other, in_.target)) continue;
                        if (other.priority < candidate.priority ||
                            (other.priority == candidate.priority && &other >= &candidate)) continue;
                        if (other.when && other.when != candidate.when) continue;
                        candidate.root = NodeDefinition{};
                        reduced = true;
                        break;
                    }
                }
                if (reduced) pack = encode_pack(h, screen.value);
            }
        }
        if (pack.empty()) { fail(in_.source_path, "internal_encode", "The pack encoder rejected the compiled definition"); return finish(out); }
        out.pack = std::move(pack);
        out.ok = true;
        return finish(out);
    }

private:
    const Viewport* prune_viewport() const {
        return in_.retain_adaptive_variants ? nullptr : &in_.target;
    }

    bool prepare(CompileResult&) {
        const auto& path = in_.source_path;
        if (!valid_relative(path) || !is_yaml(path) || folder_of(path).empty()) {
            fail(path, "source_path", "A source path is <interface-folder>/<file>.yaml or shared/<file>.yaml, relative to src/");
            return false;
        }
        const auto name = base_name(path);
        if (name == "package.yaml" || name == "interface.yaml" || name == "config.yaml") {
            fail(path, "not_compiled", "Interface metadata stays YAML and is never compiled");
            return false;
        }
        if (!in_.read) { fail(path, "internal_reader", "No source reader was given"); return false; }
        const auto limits = detail::validate_limits(in_.limits);
        if (!limits.ok) { fail(path, limits.error); return false; }
        // Targets are whole logical pixels (target_key, plan A2); the layout engine's validate_viewport is not linked here.
        const auto& v = in_.target;
        auto whole = [](double n) { return std::isfinite(n) && n >= 1 && n <= 16384 && std::floor(n) == n; };
        if (prune_viewport() && (!whole(v.width) || !whole(v.height) || (v.shape == Viewport::Shape::round && v.width != v.height))) {
            fail(path, "target_invalid", "A target is a whole-pixel viewport; a round one has equal width and height");
            return false;
        }
        if (!registry_ || !in_.registry_sha256) { fail(path, "registry_missing", "A component registry and its SCRG digest are required"); return false; }
        registry_digest_ = *in_.registry_sha256;
        return true;
    }

    /** The interface's package.yaml names this source as its theme. */
    bool is_package_theme() {
        const auto folder = folder_of(in_.source_path);
        if (folder == "shared") return false;
        const auto package_path = folder + "/package.yaml";
        const Bytes* bytes = dependency(package_path);
        if (!bytes) return false;
        auto metadata = decode_package_metadata(*bytes, in_.limits);
        if (!metadata.ok) { fail(package_path, metadata.error); return false; }
        return metadata.value.theme && resolve_source_reference(in_.source_path, *metadata.value.theme) == in_.source_path;
    }

    /** Reads a dependency once and records its stamp; null when it does not exist. */
    const Bytes* dependency(const std::string& path) {
        if (const auto at = deps_.find(path); at != deps_.end()) return &at->second.second;
        auto file = in_.read(path);
        if (!file) return nullptr;
        PackDependency dep{path, PackStamp{file->stamp.size, file->stamp.mtime, digest_of(file->bytes)}};
        return &deps_.emplace(path, std::make_pair(std::move(dep), std::move(file->bytes))).first->second.second;
    }
    std::vector<PackDependency> dependency_list() const {
        std::vector<PackDependency> out;
        for (const auto& [path, entry] : deps_) out.push_back(entry.first);
        return out;
    }

    /** Resolved path of a reference written in `from`; empty when it is invalid (diagnosed) or depends on the displaying
     *  interface (a relative reference inside shared/, not checked). */
    std::string reference(const std::string& from, const std::string& ref, const char* what) {
        if (!valid_relative(ref)) { fail(from, "reference_invalid", std::string("The ") + what + " reference '" + ref + "' leaves the source tree"); return {}; }
        return resolve_source_reference(from, ref);
    }
    void check_theme_chain(const std::string& from, const std::string& extends) {
        const auto path = reference(from, extends, "theme extends");
        if (!path.empty()) check_theme_file(path, 1);
    }
    void check_theme_file(const std::string& path, std::size_t depth) {
        if (depth > 8 || !theme_seen_.insert(path).second) { fail(path, "theme_extends_cycle", "Theme extends chain is cyclic or deeper than 8"); return; }
        const Bytes* bytes = dependency(path);
        if (!bytes) { fail(path, "dependency_missing", "Referenced theme does not exist"); return; }
        auto theme = decode_theme(*bytes, in_.limits, path);
        if (!theme.ok) { fail(path, theme.error); return; }
        if (theme.value.extends) {
            const auto parent = reference(path, *theme.value.extends, "theme extends");
            if (!parent.empty()) check_theme_file(parent, depth + 1);
        }
    }
    void check_frame(const std::string& path) {
        const Bytes* bytes = dependency(path);
        if (!bytes) { fail(path, "dependency_missing", "Referenced frame does not exist"); return; }
        auto frame = detail::decode_screen_bytes(*bytes, in_.limits, path, registry_, prune_viewport());
        if (!frame.ok) { fail(path, frame.error); return; }
        const auto valid = detail::validate_frame_document(frame.value);
        if (!valid.ok) fail(path, valid.error);
    }

    std::vector<std::string> links_of(const ScreenDefinition& screen) const {
        std::set<std::string> links;
        const std::function<void(const std::vector<Action>&)> actions = [&](const std::vector<Action>& list) {
            for (const auto& action : list) {
                if (action.kind == Action::Kind::navigate && valid_relative(action.target)) {
                    auto path = resolve_source_reference(in_.source_path, action.target);
                    if (!path.empty()) links.insert(std::move(path));
                }
                actions(action.then);
            }
        };
        const std::function<void(const NodeDefinition&)> node = [&](const NodeDefinition& n) {
            for (const auto& [event, list] : n.events) actions(list);
            for (const auto& trigger : n.on_change) actions(trigger.then);
            for (const auto& child : n.children) node(child);
        };
        const auto alias=detail::screen_route_alias(screen,in_.limits);
        if(alias.ok&&alias.value)actions({*alias.value});
        node(screen.root);
        for (const auto& variant : screen.variants) node(variant.root);
        actions(screen.on_enter);
        actions(screen.on_leave);
        for (const auto& trigger : screen.on_change) actions(trigger.then);
        return {links.begin(), links.end()};
    }

    void fail(const std::string& path, std::string code, std::string message) {
        diagnostics_.push_back(CompileDiagnostic{path, 0, 0, std::move(code), std::move(message)});
    }
    void fail(const std::string& path, const ScError& error) {
        diagnostics_.push_back(CompileDiagnostic{path, error.source_line.value_or(0), error.source_column.value_or(0), error.code, error.message});
    }
    CompileResult& finish(CompileResult& out) {
        out.diagnostics = std::move(diagnostics_);
        if (!out.diagnostics.empty()) { out.ok = false; out.pack.clear(); }
        return out;
    }

    const CompileInput& in_;
    const ComponentRegistry* registry_;
    Digest registry_digest_{};
    std::vector<CompileDiagnostic> diagnostics_;
    std::map<std::string, std::pair<PackDependency, Bytes>> deps_;
    std::set<std::string> theme_seen_;
};
}

CompileResult compile_source(const CompileInput& input) { return Compilation(input).run(); }

namespace {
bool axis_parameter(const BindingExpression& expression) {
    return expression.kind == BindingExpression::Kind::lookup && expression.path.size() == 2 &&
           expression.path[0] == "parameters" && expression.path[1] == "axis";
}

char position_axis(const BindingExpression& expression) {
    const auto& path = expression.path;
    if (expression.kind != BindingExpression::Kind::lookup || path.size() != 4 ||
        path[0] != "machine" || path[1] != "axes" || path[2].size() != 1 || path[3] != "value" ||
        std::string_view("xyzabcuvw").find(path[2][0]) == std::string_view::npos) return '\0';
    return path[2][0];
}

bool axis_position_selector(const BindingExpression& expression) {
    if (position_axis(expression)) return true;
    if (expression.kind != BindingExpression::Kind::ternary ||
        !expression.left || !expression.right || !expression.third) return false;
    const auto& condition = *expression.left;
    if (condition.kind != BindingExpression::Kind::binary || condition.operation != "==" ||
        !condition.left || !axis_parameter(*condition.left) || !condition.right ||
        condition.right->kind != BindingExpression::Kind::literal) return false;
    const auto* axis = std::get_if<std::string>(&condition.right->value.data);
    const char selected = position_axis(*expression.right);
    return axis && axis->size() == 1 && selected &&
           ((*axis)[0] == selected || (*axis)[0] == selected - 'a' + 'A') &&
           axis_position_selector(*expression.third);
}

char selected_position_axis(const BindingExpression& expression, const std::string& axis) {
    if (const char direct = position_axis(expression)) return direct;
    const auto& test = *expression.left;
    const auto& value = std::get<std::string>(test.right->value.data);
    return selected_position_axis(axis == value ? *expression.right : *expression.third, axis);
}

bool preview_readout_binding(const std::string& expression, const Limits& limits, const ScreenParameter* axis) {
    auto parsed = parse_binding(expression, limits);
    if (!parsed.ok) return false;
    if (axis_parameter(parsed.value)) return axis != nullptr;
    if (position_axis(parsed.value)) return true;
    if (!axis || !axis_position_selector(parsed.value)) return false;
    return std::all_of(axis->values.begin(), axis->values.end(), [&](const std::string& value) {
        if (value.size() != 1) return false;
        const char selected = selected_position_axis(parsed.value, value);
        return value.front() == selected || value.front() == selected - 'a' + 'A';
    });
}

bool presentation_readout(const NodeDefinition& node, const Limits& limits, const ScreenParameter* axis) {
    if (node.kind != PrimitiveKind::text && node.kind != PrimitiveKind::value) return false;
    if (!node.children.empty() || !node.events.empty() || !node.on_change.empty() ||
        node.asset || node.widget->outlet || node.widget->draw || node.widget->secret.value_or(false) ||
        !node.widget->extensions.empty()) return false;
    return std::all_of(node.bindings.begin(), node.bindings.end(), [&](const auto& binding) {
        return (binding.first == "text" || binding.first == "value") && preview_readout_binding(binding.second, limits, axis);
    });
}

void remove_readouts(NodeDefinition& node, const Limits& limits, const ScreenParameter* axis) {
    auto& children = node.children;
    children.erase(std::remove_if(children.begin(), children.end(), [&](const auto& child) { return presentation_readout(child, limits, axis); }), children.end());
    for (auto& child : children) remove_readouts(child, limits, axis);
}

void normalize_preview_policy(ScreenDefinition& definition, const Limits& limits) {
    definition.source_locations.clear();
    definition.title.reset();
    const auto parameter = definition.parameters.find("axis");
    const auto* axis = parameter == definition.parameters.end() ? nullptr : &parameter->second;
    remove_readouts(definition.root, limits, axis);
    for (auto& variant : definition.variants) remove_readouts(variant.root, limits, axis);
}

CompileResult preview_error(const ContentPath& path, const ScError& error) {
    CompileResult result;
    result.diagnostics.push_back({path, error.source_line.value_or(0), error.source_column.value_or(0),
                                  error.code, error.message});
    return result;
}
}

bool screen_edit_preserves_behavior(ScreenDefinition original, ScreenDefinition candidate, const Limits& limits) {
    normalize_preview_policy(original, limits);
    normalize_preview_policy(candidate, limits);
    return original == candidate;
}

CompileResult compile_screen_edit_preview(const CompileInput& input, const Bytes& original, const Bytes& candidate) {
    auto baseline = detail::decode_screen_bytes(original, input.limits, input.source_path, input.registry);
    if (!baseline.ok) return preview_error(input.source_path, baseline.error);
    auto replacement = detail::decode_screen_bytes(candidate, input.limits, input.source_path, input.registry);
    if (!replacement.ok) return preview_error(input.source_path, replacement.error);

    if (!screen_edit_preserves_behavior(std::move(baseline.value), std::move(replacement.value), input.limits)) {
        return preview_error(input.source_path, sc_error("screen_edit_policy",
            "The edit changes screen structure or behavior outside the permitted readouts"));
    }

    auto overlay = input;
    overlay.read = [&](std::string_view path) -> std::optional<SourceFile> {
        if (path == input.source_path) return SourceFile{input.source_path, candidate, {candidate.size(), 0}};
        return input.read ? input.read(path) : std::nullopt;
    };
    auto result = compile_source(overlay);
    if (result.ok && result.header.kind != PackKind::screen) {
        return preview_error(input.source_path, sc_error("screen_edit_policy", "The edit target is not a screen"));
    }
    if (!result.ok) return result;
    for (const auto& path : result.header.links) {
        if (path == input.source_path) continue;
        const auto linked = overlay.read(path);
        if (!linked)
            return preview_error(path, sc_error("dependency_missing", "Linked screen is unavailable"));
        const auto definition = detail::decode_screen_bytes(linked->bytes, input.limits, path, input.registry);
        if (!definition.ok)
            return preview_error(path, sc_error("edit_link_invalid", "Linked source is not a valid screen"));
    }
    return result;
}

Result<Bytes> customize_source(const Bytes& base, const Bytes& current, const ScreenCustomization& customization, const Limits& limits, const ComponentRegistry* registry) {
    auto result = customize_screen_yaml(base, current, customization, limits, registry);
    if (!result.ok) return Result<Bytes>::failure(result.error);
    return Result<Bytes>::success(std::move(result.value.bytes));
}

std::array<std::uint8_t, 32> compiler_identity_sha256() {
    const std::string identity = "smoothie-control screen compiler scpk " + std::to_string(kPackFormatVersion) + " abi " + std::to_string(kCompilerAbi);
    return digest_of(Bytes(identity.begin(), identity.end()));
}

std::string resolve_source_reference(std::string_view source_path, std::string_view reference) {
    if (!valid_relative(reference)) return {};
    if (reference.substr(0, 7) == "shared/") return std::string(reference);
    const auto folder = folder_of(source_path);
    if (folder.empty() || folder == "shared") return {};
    return folder + "/" + std::string(reference);
}

std::string compiled_format_line(const std::array<std::uint8_t, 32>& registry_sha256) {
    static const char* hex = "0123456789abcdef";
    std::string digest;
    for (auto byte : registry_sha256) { digest += hex[byte >> 4]; digest += hex[byte & 15]; }
    return "scpk " + std::to_string(kPackFormatVersion) + " abi " + std::to_string(kCompilerAbi) + " registry " + digest;
}
}
