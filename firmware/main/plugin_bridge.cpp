#include "composition_support.hpp"
#include "sc_platform/bulk_memory.hpp"
#include <esp_log.h>

namespace smoothie_control::platform {
using namespace composition_support;
void Application::plugin_start(const CorePluginRequest &effect) {
    if (auto start = std::get_if<PluginStart>(&effect.request)) {
        if (runtime_) plugin_base_depth_ = runtime_->get_snapshot().stack_depth;
        // Plain-folder interfaces have no file inventory. The loaded interface's package metadata declares its
        // plugins; trust is decided by the SHA-256 of the module bytes actually read (read_plugin), which must
        // match the configured trusted_plugins allowlist. No digest or length is pinned before the read.
        const auto fail = [&](const char *code, const char *message) {
            event(CoreEvent{now_ms(), PluginFinished{effect.key, Result<JsonValue>::failure(sc_error(code, message))}});
        };
        if (metadata_.empty())
            return fail("package_unavailable", "No interface is loaded");
        const auto &revision = metadata_.begin()->first;
        const auto &package = metadata_.begin()->second;
        auto declaration = std::find_if(package.plugins.begin(), package.plugins.end(),
                                        [&](const auto &p) { return p.id == start->plugin_id; });
        if (declaration == package.plugins.end())
            return fail("plugin_undeclared", "Plugin is not declared by the loaded interface");
        auto record = plugin_records_.find(revision + "\n" + start->plugin_id);
        if (record != plugin_records_.end() && record->second.loaded && !record->second.retired) {
            pending_core_plugins_.insert(effect.key);
            event(PluginEvent{now_ms(), PluginRequestEvent{effect.key, effect.request}});
            return;
        }
        if (record != plugin_records_.end() && record->second.pending_start)
            return fail("plugin_busy", "Module is already loading");
        // A retired scope's engine instance was unloaded when its screen was left: drop the dead bookkeeping so
        // repeated starts of the same plugin never reach the retention ceiling.
        for (auto scope = plugin_scopes_.begin(); scope != plugin_scopes_.end();)
            scope = scope->second.retired ? plugin_scopes_.erase(scope) : std::next(scope);
        for (auto rec = plugin_records_.begin(); rec != plugin_records_.end();)
            rec = (rec->second.retired && !rec->second.pending_start) ? plugin_records_.erase(rec) : std::next(rec);
        if (plugin_scopes_.size() >= 64 || plugin_records_.size() >= 64 || load_starts_.size() >= 16)
            return fail("resource_limit", "Retained plugin scope/module ownership ceiling; orderly restart required");
        auto child = key();
        PluginLoad load;
        load.plugin_id = start->plugin_id;
        load.asset = {revision, declaration->wasm_path};
        load.permissions = declaration->permissions;
        load.package_id = package.package_id;
        load.declared_limits = declaration->limits;
        load.delivery_mode = "push";
        load_starts_[child] = effect;
        PluginRecord pending;
        pending.revision = revision;
        pending.plugin_id = start->plugin_id;
        pending.pending_start = effect;
        plugin_records_[revision + "\n" + start->plugin_id] = std::move(pending);
        event(PluginEvent{now_ms(), PluginRequestEvent{child, std::move(load)}});
        return;
    }
    if (auto input = std::get_if<PluginInput>(&effect.request)) {
        if (auto json = std::get_if<JsonValue>(&input->event))
            if (auto object = std::get_if<JsonValue::Object>(&json->data)) {
                auto kind = object->find("kind");
                if (kind != object->end())
                    if (auto text = std::get_if<std::string>(&kind->second.data))
                        if (*text == "retire") {
                            auto scope = plugin_scopes_.find(input->session_id);
                            if (scope != plugin_scopes_.end())
                                event(PluginEvent{now_ms(),
                                                  PluginRequestEvent{key(), PluginUnload{scope->second.plugin_id}}});
                            return;
                        }
            }
    }
    pending_core_plugins_.insert(effect.key);
    event(PluginEvent{now_ms(), PluginRequestEvent{effect.key, effect.request}});
}
void Application::plugin_completed(const RequestCompleted &completed) {
    auto loading = load_starts_.find(completed.key);
    if (loading != load_starts_.end()) {
        auto start = loading->second;
        load_starts_.erase(loading);
        auto intent = std::get_if<PluginStart>(&start.request);
        uint32_t session = 0;
        if (completed.result.ok)
            if (auto object = std::get_if<JsonValue::Object>(&completed.result.value.data)) {
                auto value = object->find("session_id");
                if (value != object->end())
                    if (auto number = std::get_if<double>(&value->second.data))
                        if (*number > 0 && *number <= UINT32_MAX)
                            session = uint32_t(*number);
            }
        if (!completed.result.ok || !intent || !session) {
            if (intent) {
                for (auto i = plugin_records_.begin(); i != plugin_records_.end();) {
                    if (i->second.plugin_id == intent->plugin_id && !i->second.loaded)
                        i = plugin_records_.erase(i);
                    else
                        ++i;
                }
            }
            event(CoreEvent{now_ms(), PluginFinished{start.key, completed.result.ok
                                                                    ? Result<JsonValue>::failure(sc_error(
                                                                          "plugin_session_invalid",
                                                                          "Load completion omitted native session"))
                                                                    : completed.result}});
            return;
        }
        for (auto &item : plugin_records_)
            if (item.second.plugin_id == intent->plugin_id && item.second.pending_start) {
                item.second.loaded = true;
                item.second.session = session;
                item.second.pending_start.reset();
                plugin_scopes_[session] = item.second;
                // A guest belongs to the loaded interface; one that finishes loading after another
                // interface replaced it is refused.
                if (!metadata_.count(item.second.revision)) {
                    event(CoreEvent{
                        now_ms(),
                        PluginFinished{start.key, Result<JsonValue>::failure(sc_error(
                                                      "package_unloaded", "Plugin interface is no longer loaded"))}});
                    return;
                }
                PluginCapabilitySnapshot capability;
                capability.active = true;
                capability.revision = 1;
                auto metadata = metadata_.find(item.second.revision);
                if (metadata != metadata_.end())
                    for (const auto &declaration : metadata->second.plugins)
                        if (declaration.id == item.second.plugin_id)
                            capability.declared = declaration.permissions;
                const auto allowed = [this](const std::string &permission) {
                    if (permission == "scene" || permission == "navigation" || permission == "dialogs" ||
                        permission == "state" || permission == "assets")
                        return true;
                    if (permission == "sound")
                        return configuration_.sound_enabled;
                    if (permission == "machine.observe" || permission == "machine.connection")
                        return machine_permitted_;
                    if (permission == "machine.console")
                        return machine_permitted_ && configuration_.allow_console;
                    if (permission.rfind("machine.", 0) == 0)
                        return machine_permitted_ && configuration_.allow_mutations;
                    return false;
                };
                for (const auto &permission : capability.declared)
                    if (allowed(permission)) {
                        capability.host.push_back(permission);
                        capability.user.push_back(permission);
                        capability.machine.push_back(permission);
                    }
                plugin_grants_[session] = capability.host;
                auto granted = set_plugin_capabilities(*plugins_, session, capability);
                auto context = set_plugin_context(*plugins_, session, {"en", active_theme_id_, active_viewport_});
                if (!granted.ok || !context.ok) {
                    auto error = granted.ok ? context.error : granted.error;
                    diagnostic(error, "plugin_context_admission");
                    event(PluginEvent{now_ms(), PluginRequestEvent{key(), PluginUnload{item.second.plugin_id}}});
                    event(CoreEvent{now_ms(), PluginFinished{start.key, Result<JsonValue>::failure(error)}});
                    return;
                }
                break;
            }
        pending_core_plugins_.insert(start.key);
        event(PluginEvent{now_ms(), PluginRequestEvent{start.key, start.request}});
        return;
    }
    if (pending_core_plugins_.erase(completed.key))
        event(CoreEvent{now_ms(), PluginFinished{completed.key, completed.result}});
}
bool Application::trusted_plugin(const std::string &package, const std::string &plugin,
                                 const std::string &digest) const {
    if (!configuration_valid_ || !configuration_.allow_cooperative_trusted_plugins)
        return false;
    auto record = configuration_.trusted_plugins.find(package + "/" + plugin);
    return record != configuration_.trusted_plugins.end() && record->second == digest;
}
void Application::read_plugin(const ReadPluginAsset &effect) {
    const bool loading = load_starts_.count(effect.key) != 0;
    std::string package_id;
    if (const auto metadata = metadata_.find(effect.asset.interface_id); metadata != metadata_.end())
        package_id = metadata->second.package_id;
    ScError refused;
    auto prepared = package_id.empty() ? std::nullopt : prepare_read(effect.asset.interface_id, effect.asset.path, refused);
    if (!prepared) {
        if (package_id.empty())
            refused = sc_error("asset_inventory_missing", "Plugin asset belongs to no loaded interface");
        auto failure = Result<Bytes>::failure(refused);
        if (loading)
            event(PluginAssetReady{
                {effect.key, std::move(failure), false, false, package_id, PluginAssetCompletion::Delivery::push}});
        else {
            PluginHostResponse response;
            response.key = effect.key;
            response.result = Result<JsonValue>::failure(failure.error);
            event(PluginEvent{now_ms(), PluginRequestEvent{effect.key, std::move(response)}});
        }
        return;
    }
    std::string plugin_id;
    if (loading) {
        auto start = load_starts_.find(effect.key);
        if (start != load_starts_.end())
            if (auto intent = std::get_if<PluginStart>(&start->second.request))
                plugin_id = intent->plugin_id;
    }
    auto op = std::make_shared<Operation>(operation_id(effect.key), now_ms() + 30000);
    // Trust is decided by the digest of the bytes actually read (plan A11): no inventory hash exists.
    auto trust = [this, package_id, plugin_id](const std::string &digest) {
        return !plugin_id.empty() && trusted_plugin(package_id, plugin_id, digest);
    };
    if (!storage_work(op, [this, effect, read = std::move(*prepared), package_id, loading, trust, op] {
            FileInfo inspected;
            auto s = read_interface(read, loading ? effect.max_bytes : CONFIG_SC_ASSET_BYTES, inspected, op.get());
            const bool trusted = s.ok() && loading && trust(inspected.sha256);
            if (loading)
                ESP_LOGW("sc_plugin", "module read %s bytes=%u sha256=%s trusted=%d config_valid=%d cooperative=%d allowlist=%u",
                         s.ok() ? "ok" : "failed", unsigned(inspected.document.size()), inspected.sha256.c_str(), int(trusted),
                         int(configuration_valid_), int(configuration_.allow_cooperative_trusted_plugins),
                         unsigned(configuration_.trusted_plugins.size()));
            if (loading) {
                PluginAssetCompletion completion;
                completion.key = effect.key;
                completion.integrity_verified = s.ok();
                completion.trusted = trusted;
                completion.package_id = package_id;
                completion.result = s.ok() ? Result<Bytes>::success(std::move(inspected.document))
                                           : Result<Bytes>::failure(canonical(s));
                if (op->finish_once())
                    enqueue(PluginAssetReady{std::move(completion)});
            } else {
                PluginHostResponse response;
                response.key = effect.key;
                response.integrity_verified = s.ok();
                response.trusted = false;
                response.package_id = package_id;
                const auto offset = effect.offset.value_or(0);
                if (s.ok() && offset > inspected.document.size())
                    s = Status::failure("asset_offset_invalid", "Guest asset offset");
                if (s.ok()) {
                    const auto count = std::min(effect.max_bytes, inspected.document.size() - offset);
                    if (offset == 0 && count == inspected.document.size())
                        response.bytes = std::move(inspected.document);
                    else
                        response.bytes.emplace(inspected.document.begin() + offset, inspected.document.begin() + offset + count);
                    response.result =
                        Result<JsonValue>::success(JsonValue::Object{{"byte_length", double(inspected.bytes)},
                                                                     {"offset", double(offset)},
                                                                     {"sha256", inspected.sha256}});
                } else
                    response.result = Result<JsonValue>::failure(canonical(s));
                if (op->finish_once())
                    enqueue(PluginEvent{now_ms(), PluginRequestEvent{effect.key, std::move(response)}});
            }
        })) {
        if (loading)
            event(PluginAssetReady{{effect.key,
                                    Result<Bytes>::failure(sc_error("resource_limit", "Plugin storage queue")), false,
                                    false, package_id, PluginAssetCompletion::Delivery::push}});
        else
            host_response(effect.key, Result<JsonValue>::failure(sc_error("resource_limit", "Plugin storage queue")));
    }
}
void Application::route(PluginEffect effect) {
    std::visit(
        Visitor{
            [this](ReadPluginAsset e) { read_plugin(e); },
            [this](ExecuteGuest e) {
                diagnostic(sc_error("engine_contract_violation", "execute_guest escaped Task 04 engine ownership"),
                           "plugin");
                event(PluginEvent{now_ms(), PluginExecutionTrapped{e.key, sc_error("engine_contract_violation",
                                                                                   "Unowned guest execution effect")}});
            },
            [this](TerminateGuest) {
                diagnostic(sc_error("engine_contract_violation", "terminate_guest escaped Task 04 engine ownership"),
                           "plugin");
            },
            [this](SceneChanged e) {
                if (e.key && core_links_.size() >= 128) {
                    host_response(*e.key, Result<JsonValue>::failure(
                                              sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                const auto child = key();
                if (e.key)
                    core_links_[child] = {Service::plugin, *e.key, child, {}, {}, false};
                event(CoreEvent{now_ms(), PluginScene{e.session_id, std::move(e.screen),
                                                      e.key ? std::optional<RequestKey>{child} : std::nullopt,
                                                      e.scene_revision}});
            },
            [this](PluginCoreAction e) {
                if (core_links_.size() >= 128) {
                    host_response(
                        e.key, Result<JsonValue>::failure(sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                const auto child = key();
                core_links_[child] = {Service::plugin, e.key, child, {}, {}, false};
                if (e.action.kind == Action::Kind::show_dialog)
                    plugin_dialogs_[child] = {e.key, std::nullopt, e.action.dialog.id};
                event(CoreEvent{now_ms(), CorePluginAction{child, e.session_id, std::move(e.action)}});
            },
            [this](PluginStateRequest e) {
                if (core_links_.size() >= 128) {
                    host_response(
                        e.key, Result<JsonValue>::failure(sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                const auto child = key();
                core_links_[child] = {Service::plugin, e.key, child, {}, {}, false};
                event(CoreEvent{now_ms(), CorePluginStateRequest{child, e.session_id, e.operation,
                                                                 std::move(e.state_key), std::move(e.value)}});
            },
            [this](MachineRequestEffect e) { machine_request(Service::plugin, e.key, e.intent, e.key.session_id); },
            [this](PluginSoundRequest e) {
                sounds_[e.key] = Service::plugin;
                auto s = audio_.play(e.key, e.asset, e.tone, e.asset ? sound_reader(*e.asset) : Audio::Reader{},
                                     [this, key = e.key](Result<JsonValue> result) {
                                         PluginHostResponse response;
                                         response.key = key;
                                         response.result = std::move(result);
                                         enqueue(PluginEvent{now_ms(), PluginRequestEvent{key, std::move(response)}});
                                     });
                if (!s.ok()) {
                    sounds_.erase(e.key);
                    host_response(e.key, json_result(s));
                }
            },
            [this](DialogRequest e) {
                if (core_links_.size() >= 128) {
                    host_response(
                        e.key, Result<JsonValue>::failure(sc_error("resource_limit", "Core/plugin correlation table")));
                    return;
                }
                auto scope = plugin_scopes_.find(e.key.session_id);
                if (scope == plugin_scopes_.end()) {
                    host_response(e.key,
                                  Result<JsonValue>::failure(sc_error("retired_session", "Unknown modal owner")));
                    return;
                }
                const auto child = key();
                core_links_[child] = {Service::plugin, e.key, child, {}, {}, false};
                plugin_dialogs_[child] = {e.key, std::nullopt, e.dialog.id};
                Action action;
                action.kind = Action::Kind::show_dialog;
                action.dialog = std::move(e.dialog);
                event(CoreEvent{now_ms(), CorePluginAction{child, scope->first, std::move(action)}});
            },
            [this](RetireScope e) {
                authorization_.revoke_owner(Origin::Service::plugin, e.session_id);
                plugin_grants_.erase(e.session_id);
                for (auto link = core_links_.begin(); link != core_links_.end();)
                    if (link->second.parent_key.session_id == e.session_id) {
                        plugin_dialogs_.erase(link->first);
                        link = core_links_.erase(link);
                    } else
                        ++link;
                for (const auto &pending : e.pending_keys)
                    cancel(pending);
                for (auto &link : machine_links_)
                    if (link.second.origin.service == Origin::Service::plugin &&
                        link.second.origin.session_id == e.session_id) {
                        link.second.retired = true;
                        event(MachineEvent{now_ms(), CancelRequest{link.first}});
                    }
                event(CoreEvent{now_ms(), PluginScopeRetired{e.session_id, "plugin_retired"}});
                auto scope = plugin_scopes_.find(e.session_id);
                if (scope != plugin_scopes_.end()) {
                    scope->second.retired = true;
                    for (auto &record : plugin_records_)
                        if (record.second.session == e.session_id)
                            record.second.retired = true;
                    // Scope retirement does not imply the engine has released bytes.
                    // Package pins are retained until orderly engine disposal.
                }
            },
            [this](RequestCompleted e) { plugin_completed(e); },
            [this](smoothie_control::Diagnostic e) { diagnostic(e.error, "plugin"); }},
        std::move(effect));
}
}
