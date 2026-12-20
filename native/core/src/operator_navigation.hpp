#pragma once
#include "short_display.hpp"

namespace smoothie_control::detail::operator_navigation {
// Match the controller's idle-without-file policy. Missing telemetry must
// never remove access to the software stop confirmation.
constexpr auto show_stop = R"expr((machine.connection_state ?? "") != "connected" ||
(machine.timestamp ?? 0) <= 0 || (machine.machine_state ?? "") != "Idle" ||
(machine.job.state ?? "") == "running" || (machine.job.state ?? "") == "starting" ||
(machine.job.state ?? "") == "pause_requested" || (machine.job.state ?? "") == "resume_requested" ||
(machine.job.state ?? "") == "cancelling" || (machine.job.state ?? "") == "suspended" ||
(machine.job.state ?? "") == "paused")expr";

inline void arrange(NodeDefinition& root, const Object& options, bool simulated) {
    if (root.children.empty() || root.id == "short-rail-frame") return;
    if (simulated) {
        auto& tail = root.children.back();
        // Wide demo layouts put the page next to a section menu.
        if (tail.children.size() == 3 && std::all_of(tail.children.begin(),tail.children.end(),
            [](const auto& child){ return child.kind == PrimitiveKind::container; })) {
            arrange(tail, options, true);
            return;
        }
        // The printer dashboard has a status line instead of navigation.
        if (std::none_of(tail.children.begin(),tail.children.end(),
            [](const auto& child){ return child.kind == PrimitiveKind::button; })) {
            auto bar = short_display::named_node("operator-navigation");
            bar.layout.direction = LayoutDefinition::Direction::row;
            bar.layout.gap = 4;
            bar.layout.shrink = 0;
            bar.layout.height = Length::fixed(28);
            auto back = short_display::named_node("operator-Back",PrimitiveKind::button);
            back.text = "Back";
            back.layout.basis = Length::fixed(0);
            back.layout.grow = 1;
            back.style.text_role = "tiny_button";
            back.style.background = "raised";
            back.events["activate"] = {Action{}};
            bar.children.push_back(std::move(back));
            root.children.push_back(std::move(bar));
        }
    }
    auto& last = root.children.back();
    // Compact job reviews already separate Start from their navigation row.
    if (last.children.size() == 2 && last.children.back().kind == PrimitiveKind::container &&
        last.children.back().id.find("-ends") != std::string::npos) {
        arrange(last, options, simulated);
        return;
    }
    const bool single = last.kind == PrimitiveKind::button && (last.text == "Back" || last.text == "Close");
    const bool editor = last.children.size() == 2 && last.children.front().text == "Save" && last.children.back().text == "Cancel";
    if (!simulated && !single && !editor && (last.children.empty() || last.children.back().text != "Stop")) return;
    if (single) {
        auto back = std::move(last);
        last = short_display::named_node("operator-navigation");
        last.layout.direction = LayoutDefinition::Direction::row;
        last.layout.gap = 4;
        last.layout.shrink = 0;
        back.text = "Back";
        back.layout.grow = 1;
        back.layout.basis = Length::fixed(0);
        last.children.push_back(std::move(back));
    }
    auto& buttons = last.children;
    std::optional<NodeDefinition> original_home;
    if (simulated) {
        if (buttons.back().text == "Home") {
            original_home = std::move(buttons.back());
            buttons.pop_back();
        }
        auto back = std::find_if(buttons.begin(),buttons.end(),[](const auto& n){ return n.text=="Back"; });
        if (back != buttons.end()) std::rotate(buttons.begin(),back,back+1);
        else if (original_home) {
            auto exit = short_display::named_node("operator-Back",PrimitiveKind::button);
            exit.text = "Back";
            exit.layout = original_home->layout;
            exit.style = original_home->style;
            exit.asset = "icons/arrow-left.png";
            exit.events["activate"] = {Action{}};
            buttons.insert(buttons.begin(),std::move(exit));
        }
    }
    const auto icons = string(field(options,"icons"));
    auto make = [&](const char* label, const char* icon, Action action) {
        auto node = short_display::named_node(std::string("operator-") + label, PrimitiveKind::button);
        node.layout = buttons.front().layout;
        node.style = buttons.front().style;
        node.style.background = "raised";
        node.style.foreground = "foreground";
        node.icon_stack = buttons.front().icon_stack;
        node.text_wrap = "none";
        node.max_lines = 1;
        node.text = label;
        if (!icons.empty()) node.asset = icons + icon + ".png";
        node.events["activate"] = {std::move(action)};
        return node;
    };
    Action navigate;
    navigate.kind = Action::Kind::navigate;
    if (single || editor || simulated) {
        navigate.target = "stop.yaml";
        auto stop = make("Stop","player-stop",navigate);
        stop.style.background = "danger_surface";
        stop.style.foreground = "error";
        buttons.push_back(std::move(stop));
    }
    if (buttons.size() >= 2 && buttons[buttons.size()-2].id == "operator-Home") return;
    auto& stop = buttons.back();
    stop.visible_when = simulated ? R"((session.demo_print ?? "idle") != "idle")" :
        stop.visible_when ? "(" + *stop.visible_when + ") && (" + show_stop + ")" : std::string(show_stop);
    if (buttons.front().text != "Back")
        buttons.insert(buttons.begin(), make("Back","arrow-left",Action{}));
    navigate.target = string(field(options,"home"));
    navigate.mode = Action::NavigationMode::replace;
    auto home = original_home ? std::move(*original_home) : make("Home","home",navigate);
    // Keep Settings, Start, Refresh and motion commands outside the bar.
    auto tasks = short_display::named_node("operator-tasks");
    tasks.layout.direction = LayoutDefinition::Direction::row;
    tasks.layout.gap = 4;
    tasks.layout.shrink = 0;
    for (auto it = buttons.begin()+1; it != buttons.end()-1; ++it)
        tasks.children.push_back(std::move(*it));
    buttons.erase(buttons.begin()+1, buttons.end()-1);
    buttons.insert(buttons.begin()+1,std::move(home));
    if (tasks.children.empty()) return;
    if (root.layout.direction == LayoutDefinition::Direction::row &&
        last.layout.direction == LayoutDefinition::Direction::column && root.children.size() >= 2 &&
        root.children[root.children.size()-2].kind == PrimitiveKind::container) {
        auto& body = root.children[root.children.size()-2];
        for (auto& task : tasks.children) {
            task.layout.height = Length::fixed(44);
            task.icon_stack = false;
        }
        body.children.push_back(std::move(tasks));
    } else root.children.insert(root.children.end()-1,std::move(tasks));
}

inline void apply(ScreenDefinition& screen) {
    const auto it = screen.extensions.find(std::string(short_display::extension));
    if (it == screen.extensions.end()) return;
    const auto options = object(it->second);
    if (!options || string(field(*options,"home")) != "home.yaml") return;
    const auto flag = field(screen.extensions,"smoothie-control:simulated-print");
    const bool simulated = flag && std::holds_alternative<bool>(flag->data) && std::get<bool>(flag->data);
    arrange(screen.root,*options,simulated);
    for (auto& variant : screen.variants) arrange(variant.root,*options,simulated);
}
}
