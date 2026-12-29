#pragma once
// Named operations the browser wrapper can invoke. Each domain module registers its handlers; the C entry
// point (api.cpp) only parses the request envelope and routes by name.
#include "wire.hpp"
#include <functional>
#include <memory>
#include <map>
#include <string>

namespace smoothie_control::wire {
/** A handler receives the request's `args` member and returns the reply value (usually a TS `Result`). */
using Handler = std::function<JsonValue(const JsonValue& args)>;

class HandlerTable {
public:
    void add(const std::string& name, Handler handler) { handlers_[name] = std::move(handler); }
    const Handler* find(const std::string& name) const {
        const auto found = handlers_.find(name);
        return found == handlers_.end() ? nullptr : &found->second;
    }

private:
    std::map<std::string, Handler> handlers_;
};

void register_machine_handlers(HandlerTable& table);
void register_content_handlers(HandlerTable& table);
void register_screen_handlers(HandlerTable& table);
void register_runtime_handlers(HandlerTable& table);
void register_entry_handlers(HandlerTable& table);
void register_host_handlers(HandlerTable& table);
/** `registry` argument: the id of a registered registry, an object of component definitions (kept in `owned`), or absent.
 *  The browser build embeds no component library: the page registers the contracts package's COMPONENT_REGISTRY once. */
const ComponentRegistry* registry_argument(const JsonValue& args, std::shared_ptr<ComponentRegistry>& owned);
}
