#pragma once

#include <smoothie_control/contracts.hpp>
#include <set>
#include <tuple>

namespace smoothie_control::linux_host {

// Collect only static captions from a digest-verified definition. Control identity
// comes from the source, typed activation and stable id. A changed presentation
// must match the same operation in an approved responsive variant.
class OperatorPresentations {
    using Signature = std::tuple<std::string, MachineIntent::Kind, std::string, std::string>;
    std::set<Signature> controls_;

    void collect(const NodeDefinition& node) {
        const auto activation = node.events.find("activate");
        if (node.kind == PrimitiveKind::button && node.text && !node.text->empty() &&
            !node.bindings.count("text") && activation != node.events.end() && activation->second.size() == 1) {
            const auto& action = activation->second.front();
            if (action.kind == Action::Kind::machine_request)
                controls_.emplace(node.id, action.intent.kind, *node.text, node.a11y.label.value_or(*node.text));
        }
        for (const auto& child : node.children) collect(child);
    }
public:
    explicit OperatorPresentations(const ScreenDefinition& screen) {
        collect(screen.root);
        for (const auto& variant : screen.variants) collect(variant.root);
    }

    bool matches(const RenderNode& node, MachineIntent::Kind kind) const {
        return node.text && node.a11y.label &&
            controls_.count({node.id, kind, *node.text, *node.a11y.label}) != 0;
    }
};
} // namespace smoothie_control::linux_host
