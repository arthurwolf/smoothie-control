#include "composition_support.hpp"
#include "sc_platform/bulk_memory.hpp"
#include <esp_log.h>
#include "sc_platform/screen_edit.hpp"
#include "sc_platform/frame_admission.hpp"
#include "smoothie_control/screen_pack.hpp"
#include <sc_platform/http_get.hpp>
#include <esp_random.h>
#include <array>

namespace smoothie_control::platform {
using namespace composition_support;
namespace {
std::string screen_ai_request_id() {
    std::array<uint8_t, 16> random{};
    esp_fill_random(random.data(), random.size());
    static constexpr char hex[] = "0123456789abcdef";
    std::string id;
    id.reserve(32);
    for (const auto value : random) {
        id += hex[value >> 4];
        id += hex[value & 15];
    }
    return id;
}

}
bool Application::EditorService::screen_ai_origin_active(const OpenScreenAiEditor& origin) const {
    if (!host_.runtime_ || host_.boot_trial_.active()) return false;
    const auto current = host_.runtime_->get_snapshot();
    return current.session_id == origin.session_id && current.screen_instance_id == origin.screen_instance_id &&
           current.interface_id == origin.interface_id && current.screen_path == origin.path;
}

void Application::EditorService::capture_screen_ai_source(OpenScreenAiEditor origin) {
    if (!screen_ai_origin_active(origin)) return;
    const auto target = interface_content_path(origin.interface_id, origin.path);
    if (!target || !host_.files_) {
        show_screen_ai_failure(sc_error("edit_unavailable", "This screen has no writable local source"));
        return;
    }
    const auto request = host_.key();
    if (!request.request_id) return;
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + 30000);
    const auto limits = host_.runtime_configuration_.limits;
    const auto* registry = host_.runtime_configuration_.registry;
    auto failed = [this, origin, path = *target] {
        host_.enqueue(ScreenAiSourceReady{origin, path, Result<CapturedScreenEdit>::failure(
            sc_error("resource_limit", "Screen edit storage worker allocation failed"))});
    };
    if (!host_.storage_work(operation, [this, origin = std::move(origin), path = *target, operation, limits, registry]() mutable {
        ContentEditService editor(*host_.files_, limits, registry);
        auto captured = editor.capture(path, origin);
        if (operation->expired()) captured = Result<CapturedScreenEdit>::failure(sc_error("timeout", "Screen source capture expired"));
        if (operation->finish_once())
            host_.enqueue(ScreenAiSourceReady{std::move(origin), std::move(path), std::move(captured)});
    }, failed)) failed();
}

void Application::EditorService::accept_screen_ai_source(ScreenAiSourceReady ready) {
    if (!screen_ai_origin_active(ready.origin)) return;
    if (!ready.captured.ok) {
        show_screen_ai_failure(ready.captured.error);
        return;
    }
    auto& captured = ready.captured.value;
    auto& variant = captured.effective_override.source;
    const bool has_override = variant.has_value();
    Bytes effective = variant ? std::move(*variant) : std::move(captured.base);
    std::optional<Bytes> base;
    if (has_override) base.emplace(std::move(captured.base));
    session_.emplace(ScreenAiEditor{std::move(ready.path), std::move(captured.arguments),
        captured.effective_override.stale, has_override, std::move(captured.effective_override.stale_record),
        ScreenAiEditSession(std::move(ready.origin), std::move(effective), std::move(base)), {}, {}, {}, {}, {}, {}, false, {}, {}});
    show_screen_ai_scope();
}

void Application::EditorService::show_screen_ai_scope() {
    auto& editor = *session_;
    if (editor.arguments.empty()) { show_screen_ai_prompt(); return; }
    std::string current = "This version";
    for (const auto& [name, value] : editor.arguments) current += " · " + name + "=" + value;
    DialogDefinition dialog{"screen_ai_scope", editor.stale_override
        ? "This version's saved edit is stale. An all-versions edit updates the shared screen."
        : "Choose which versions to edit. An all-versions edit makes saved version edits stale.",
        {{"current", std::move(current)}, {"all", "All versions"}, {"discard", "Discard"}}, true, {}};
    auto shown = host_.renderer_.show_dialog(std::move(dialog), [this](std::string, JsonValue reply) {
        if (!session_) return;
        const auto choice = dialog_choice(reply);
        if (choice != "current" && choice != "all") { session_.reset(); return; }
        const auto selected = session_->session.select_scope(choice == "all"
            ? ScreenAiEditSession::Scope::all_versions : ScreenAiEditSession::Scope::current_version);
        if (!selected.ok) { host_.diagnostic(selected.error, "screen_ai_edit"); return; }
        show_screen_ai_prompt();
    });
    if (!shown.ok()) { host_.diagnostic(canonical(shown), "screen_ai_edit"); session_.reset(); }
}

void Application::EditorService::show_screen_ai_prompt() {
    auto& editor = *session_;
    entry::Config config;
    // This modal has no originating field. Open the touch grid; a physical navigation step switches to scanning.
    config.mode = entry::Mode::grid;
    config.charset = entry::Charset::multiline;
    config.max_length = 32768;
    config.title = "What should change?";
    config.initial = editor.draft;
    auto shown = host_.renderer_.show_text_entry(std::move(config), [this](bool accepted, std::string draft) {
        if (!session_) return;
        session_->draft = std::move(draft);
        if (accepted) confirm_screen_ai_generation();
        else session_.reset();
    });
    if (!shown.ok()) { host_.diagnostic(canonical(shown), "screen_ai_edit"); session_.reset(); }
}

void Application::EditorService::confirm_screen_ai_generation() {
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
    const std::string primary = "Kilo Gateway";
    const std::string fallback;
#else
    const auto primary = screen_ai_endpoint_origin(CONFIG_SC_SCREEN_AI_PRIMARY_URL);
    const auto fallback = screen_ai_endpoint_origin(CONFIG_SC_SCREEN_AI_FALLBACK_URL);
#endif
    if (primary.empty()) { host_.diagnostic(sc_error("edit_unavailable", "Screen generation is not configured"), "screen_ai_edit"); return; }
    DialogDefinition dialog{"screen_ai_consent", "Send this screen, display geometry and instruction to " + primary +
        "? Continue only if they contain no private or secret data.",
        {{"primary", "Send"}, {"back", "Back"}}, true, {}};
    if (!fallback.empty() && fallback != primary) {
        dialog.text += " Optional fallback: " + fallback;
        dialog.choices.insert(dialog.choices.begin() + 1, {"fallback", "Send with fallback"});
    }
    auto shown = host_.renderer_.show_dialog(std::move(dialog), [this](std::string, JsonValue reply) {
        if (!session_) return;
        const auto choice = dialog_choice(reply);
        if (choice == "primary" || choice == "fallback") generate_screen_ai_preview(choice == "fallback");
        else show_screen_ai_prompt();
    });
    if (!shown.ok()) host_.diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::EditorService::generate_screen_ai_preview(bool allow_fallback, bool retry) {
    auto& editor = *session_;
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
    if (!screen_ai_origin_active(editor.session.target())) return;
    allow_fallback = false;
#else
    const std::string primary = CONFIG_SC_SCREEN_AI_PRIMARY_URL;
    const std::string fallback = CONFIG_SC_SCREEN_AI_FALLBACK_URL;
    const auto primary_origin = screen_ai_endpoint_origin(primary);
    const auto fallback_origin = screen_ai_endpoint_origin(fallback);
    if (primary_origin.empty() || !screen_ai_origin_active(editor.session.target())) return;
    allow_fallback = allow_fallback && !fallback_origin.empty() && fallback_origin != primary_origin;
#endif
    editor.allow_fallback = allow_fallback;
    editor.checking_preview = false;
    const auto request = host_.key();
    if (!request.request_id) return;
    auto attempt = retry ? editor.session.retry() : editor.session.generate(editor.draft);
    if (!attempt.ok) { host_.diagnostic(attempt.error, "screen_ai_edit"); show_screen_ai_prompt(); return; }
    const auto sequence = attempt.value.sequence;
    const auto max_source = host_.runtime_configuration_.limits.max_document_bytes;
#if !CONFIG_SC_SCREEN_AI_KILO_DIRECT
    const auto id = screen_ai_request_id();
    auto encoded = encode_screen_ai_request(id, editor.session.target(), attempt.value, max_source, host_.active_viewport_);
    if (!encoded.ok) {
        editor.session.generation_failed(sequence);
        host_.diagnostic(encoded.error, "screen_ai_edit");
        show_screen_ai_prompt();
        return;
    }
#endif
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + 60000);
    editor.generation = request;
    editor.operation = operation;
    auto shown = host_.renderer_.show_dialog({"screen_ai_generating", "Generating and checking preview…",
        {{"cancel", "Cancel generation"}}, true, {}}, [this, request](std::string, JsonValue) {
        if (!session_ || !(session_->generation == request) || !session_->operation) return;
        auto& current = *session_;
        current.operation->cancel();
        current.operation.reset();
        current.generation = {};
        current.session.cancel_generation();
        if (current.preview_frame) show_screen_ai_review(true); else show_screen_ai_prompt();
    });
    if (!shown.ok()) {
        editor.operation.reset();
        editor.session.generation_failed(sequence);
        host_.diagnostic(canonical(shown), "screen_ai_edit");
        return;
    }
    auto failed = [this, request, sequence] {
        host_.enqueue(ScreenAiGenerationReady{request, sequence, Result<Bytes>::failure(
            sc_error("resource_limit", "Generation worker is unavailable"))});
    };
#if CONFIG_SC_SCREEN_AI_KILO_DIRECT
    auto generate = [this, operation, request, sequence, max_source, target = editor.session.target(),
                     attempt = std::move(attempt.value), viewport = host_.active_viewport_,
                     registry = host_.runtime_configuration_.registry] {
        auto generate_candidate = [&]() -> Result<Bytes> {
            auto prompt = build_kilo_screen_edit_prompt(target, attempt, max_source, viewport, registry);
            if (!prompt.ok) return Result<Bytes>::failure(std::move(prompt.error));
            auto body = encode_kilo_screen_edit(prompt.value);
            if (!body.ok) return Result<Bytes>::failure(std::move(body.error));
            auto reply = http_post_kilo_screen_json(body.value, 512 * 1024, *operation);
            if (reply.code == 429 || reply.code == 502 || reply.code == 503 || reply.code == 504 ||
                (!reply.status.ok() && reply.code == 0))
                return Result<Bytes>::failure(sc_error("generation_unavailable", "Kilo Gateway is unavailable"));
            if (!reply.status.ok()) return Result<Bytes>::failure(canonical(reply.status));
            if (reply.code < 200 || reply.code >= 300)
                return Result<Bytes>::failure(sc_error("generation_rejected", "Kilo Gateway declined the request"));
            return decode_kilo_screen_edit(reply.body, max_source);
        };
        auto generated = generate_candidate();
        if (operation->finish_once()) host_.enqueue(ScreenAiGenerationReady{request, sequence, std::move(generated)});
    };
    if (!host_.network_worker_.submit(operation, std::move(generate), failed)) failed();
#else
    if (!host_.network_worker_.submit(operation, [this, primary, fallback, allow_fallback, operation, request, sequence,
                                            id, max_source, body = std::move(encoded.value)] {
        unsigned retry_after_ms = 0;
        const auto send = [&](const std::string& url) -> Result<Bytes> {
            const auto now = now_ms();
            if (operation->cancelled() || now >= operation->deadline)
                return Result<Bytes>::failure(sc_error("cancelled", "Screen generation ended"));
            const auto timeout = static_cast<unsigned>(std::min<uint64_t>(30000, operation->deadline - now));
            const auto reply = http_post_json(url, body, 2 * 1024 * 1024, timeout, *operation);
            if (operation->cancelled() || operation->expired())
                return Result<Bytes>::failure(sc_error("cancelled", "Screen generation ended"));
            if (reply.code == 429 || reply.code == 502 || reply.code == 503 || reply.code == 504) {
                retry_after_ms = reply.retry_after_ms;
                return Result<Bytes>::failure(sc_error("generation_unavailable", "Screen generation is unavailable"));
            }
            if (!reply.status.ok()) {
                const auto& code = reply.status.code;
                const bool invalid = code == "resource_limit" || code == "http_url_invalid" ||
                                     code == "http_request_limit" || code == "http_response_too_large";
                const bool unavailable = reply.code == 0 && !invalid;
                return Result<Bytes>::failure(sc_error(unavailable ? "generation_unavailable" : "generation_invalid", "Screen generation request failed"));
            }
            if (reply.code < 200 || reply.code >= 300)
                return Result<Bytes>::failure(sc_error("generation_rejected", "Screen generation request was declined"));
            return decode_screen_ai_reply(reply.body, id, max_source);
        };
        auto generated = send(primary);
        if (!generated.ok && generated.error.code == "generation_unavailable" && allow_fallback) {
            const auto retry_at = std::min(operation->deadline, now_ms() + retry_after_ms);
            while (!operation->cancelled() && now_ms() < retry_at)
                vTaskDelay(std::max<TickType_t>(1, pdMS_TO_TICKS(20)));
            if (!operation->cancelled() && !operation->expired()) generated = send(fallback);
        }
        if (operation->finish_once()) host_.enqueue(ScreenAiGenerationReady{request, sequence, std::move(generated)});
    }, failed)) failed();
#endif
}

void Application::EditorService::accept_screen_ai_generation(ScreenAiGenerationReady ready) {
    if (!session_ || !(session_->generation == ready.request) ||
        !screen_ai_origin_active(session_->session.target())) return;
    auto& editor = *session_;
    editor.operation.reset();
    if (!ready.generated.ok) {
        if (host_.renderer_.screen_ai_dialog_visible()) host_.renderer_.cancel_dialog();
        if (editor.session.generation_failed(ready.sequence)) {
            show_screen_ai_failure(ready.generated.error);
        }
        return;
    }
    const auto request = ready.request;
    const auto sequence = ready.sequence;
    const auto limits = host_.runtime_configuration_.limits;
    const auto viewport = host_.runtime_configuration_.viewport;
    const auto* registry = host_.runtime_configuration_.registry;
    const bool compare_shared_base = !editor.arguments.empty() && editor.session.scope() == ScreenAiEditSession::Scope::all_versions;
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + screen_ai_storage_budget_ms);
    editor.operation = operation;
    editor.checking_preview = true;
    auto failed = [this, request, sequence] {
        host_.enqueue(ScreenAiPreviewReady{request, sequence, {}, Result<ScreenEditPreview>::failure(
            sc_error("resource_limit", "Preview storage worker is unavailable"))});
    };
    if (!host_.storage_work(operation, [this, request, sequence, path = editor.path, original = editor.session.original(),
                                   candidate = std::move(ready.generated.value), operation, limits, viewport, registry, compare_shared_base]() mutable {
        ContentEditService content(*host_.files_, limits, registry);
        auto preview = content.preview(path, original, candidate, viewport, *operation, compare_shared_base);
        if (operation->finish_once())
            host_.enqueue(ScreenAiPreviewReady{request, sequence, std::move(candidate), std::move(preview)});
    }, failed)) failed();
}

Result<RenderFrame> Application::EditorService::render_screen_ai_review(const Bytes& pack,
        const std::map<std::string,std::string>& arguments) {
    auto config = host_.runtime_configuration_;
    config.viewport = host_.active_viewport_;
    const MachineSnapshot disconnected;
    const auto& machine = host_.runtime_context_.machine();
    auto result = render_screen_edit_preview(pack, config, arguments, machine ? *machine : disconnected);
    if (result.ok) {
        if (const auto refused = frame_admission::refusal(result.value))
            return Result<RenderFrame>::failure(sc_error(refused->code, refused->message));
    }
    return result;
}

void Application::EditorService::accept_screen_ai_preview(ScreenAiPreviewReady ready) {
    if (!session_ || !(session_->generation == ready.request) ||
        !screen_ai_origin_active(session_->session.target())) return;
    auto& editor = *session_;
    editor.operation.reset();
    if (host_.renderer_.screen_ai_dialog_visible()) host_.renderer_.cancel_dialog();
    if (!ready.preview.ok) {
        if (editor.session.generation_failed(ready.sequence)) {
            show_screen_ai_failure(ready.preview.error);
        }
        return;
    }
    auto rendered = render_screen_ai_review(ready.preview.value.pack, editor.arguments);
    if (!rendered.ok) {
        if (editor.session.generation_failed(ready.sequence)) {
            show_screen_ai_failure(rendered.error);
        }
        return;
    }
    std::optional<RenderFrame> baseline;
    std::map<std::string,ScreenParameter> review_parameters;
    if (!ready.preview.value.baseline_pack.empty()) {
        const auto& pack = ready.preview.value.baseline_pack;
        auto definition = decode_screen_pack(pack.data(), pack.size(), host_.runtime_configuration_.limits);
        if (!definition.ok) {
            if (editor.session.generation_failed(ready.sequence)) show_screen_ai_failure(definition.error);
            return;
        }
        review_parameters = definition.value->parameters;
        auto comparison = render_screen_ai_review(pack, editor.arguments);
        if (!comparison.ok) {
            if (editor.session.generation_failed(ready.sequence)) show_screen_ai_failure(comparison.error);
            return;
        }
        baseline = std::move(comparison.value);
    }
    if (!editor.session.accept_preview(ready.sequence, std::move(ready.candidate))) return;
    editor.preview = std::move(ready.preview.value);
    editor.preview_frame = std::move(rendered.value);
    editor.baseline_frame = std::move(baseline);
    editor.review_parameters = std::move(review_parameters);
    editor.review_arguments = editor.arguments;
    show_screen_ai_review(true);
}

void Application::EditorService::show_screen_ai_failure(const ScError& error) {
    host_.diagnostic(error, "screen_ai_edit");
    const auto back = [this] {
        if (!session_) return;
        if (session_->preview_frame) show_screen_ai_review(true);
        else show_screen_ai_prompt();
    };
    const char* message = "A preview could not be generated or displayed. Your instruction is still available.";
    if (!session_)
        message = error.code == "edit_stale" ? "The screen source changed. Reopen the screen and try again." :
            "The editor could not open this screen's local source.";
    else if (error.code == "generation_unavailable")
        message = "Screen generation is unavailable. You can try again.";
    else if (error.code == "preview_timeout")
        message = "The preview took too long to check. Your instruction is still available.";
    else if (error.code == "generation_rejected")
        message = "The generation service declined this request.";
    else if (error.code == "screen_edit_policy")
        message = "The generated screen changed behavior outside the permitted edits.";
    const auto shown = host_.renderer_.show_dialog({"screen_ai_failure", message, {{"back", "Back"}}, true, {}},
        [back](std::string, JsonValue) { back(); });
    if (!shown.ok()) back();
}

void Application::EditorService::show_screen_ai_review(bool candidate) {
    auto& editor = *session_;
    const bool can_apply = editor.session.can_apply();
    DialogDefinition dialog{"screen_ai_review", candidate ? (can_apply ? "Preview" : "Preview: no changes to save") : "Original",
        {{"compare", candidate ? "Show original" : "Show preview"}, {"refine", "Refine"},
         {"retry", "Try again"}, {"discard", "Discard"}}, true, {}};
    if (can_apply) dialog.choices.insert(dialog.choices.begin(), {"apply", "Apply changes"});
    if (!editor.review_parameters.empty()) dialog.choices.push_back({"parameters", "Preview parameters"});
    auto shown = host_.renderer_.show_screen_edit_review(std::move(dialog), candidate ? editor.preview_frame : editor.baseline_frame,
        [this, candidate](std::string, JsonValue reply) {
            if (!session_) return;
            const auto choice = dialog_choice(reply);
            if (choice == "apply") save_screen_ai_edit(false);
            else if (choice == "compare") show_screen_ai_review(!candidate);
            else if (choice == "refine") show_screen_ai_prompt();
            else if (choice == "retry") generate_screen_ai_preview(session_->allow_fallback, true);
            else if (choice == "parameters") show_screen_ai_review_parameters(candidate);
            else session_.reset();
        });
    if (!shown.ok()) host_.diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::EditorService::show_screen_ai_review_parameters(bool candidate, std::optional<std::string> name) {
    auto& editor = *session_;
    DialogDefinition dialog{"screen_ai_review_parameters", name ? "Preview " + *name : "Preview parameters", {}, true, {}};
    if (name) {
        for (const auto& value : editor.review_parameters.at(*name).values)
            dialog.choices.push_back({std::to_string(dialog.choices.size()), value});
    } else {
        for (const auto& [key, parameter] : editor.review_parameters) {
            (void)parameter;
            dialog.choices.push_back({key, key + ": " + editor.review_arguments.at(key)});
        }
    }
    std::vector<std::string> values;
    if (name) values = editor.review_parameters.at(*name).values;
    auto shown = host_.renderer_.show_dialog(std::move(dialog),
        [this, candidate, name = std::move(name), values = std::move(values)](std::string, JsonValue reply) {
            if (!session_) return;
            auto& active = *session_;
            const auto choice = dialog_choice(reply);
            if (!name && active.review_parameters.count(choice)) {
                show_screen_ai_review_parameters(candidate, choice);
                return;
            }
            for (std::size_t index = 0; name && index < values.size(); ++index) {
                if (choice != std::to_string(index)) continue;
                auto arguments = active.review_arguments;
                arguments[*name] = values[index];
                auto preview = render_screen_ai_review(active.preview->pack, arguments);
                auto baseline = render_screen_ai_review(active.preview->baseline_pack, arguments);
                if (preview.ok && baseline.ok) {
                    active.review_arguments = std::move(arguments);
                    active.preview_frame = std::move(preview.value);
                    active.baseline_frame = std::move(baseline.value);
                } else {
                    const auto& error = preview.ok ? baseline.error : preview.error;
                    show_screen_ai_failure(error);
                    return;
                }
                break;
            }
            show_screen_ai_review(candidate);
        });
    if (!shown.ok()) host_.diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::EditorService::save_screen_ai_edit(bool undo) {
    auto& editor = *session_;
    if (editor.operation || !screen_ai_origin_active(editor.session.target())) return;
    if (!editor.preview || !editor.session.can_apply() || (undo && editor.edit_id.empty())) return;
    const auto request = host_.key();
    if (!request.request_id) return;
    auto operation = std::make_shared<Operation>(operation_id(request), now_ms() + screen_ai_storage_budget_ms);
    auto shown = host_.renderer_.show_dialog({"screen_ai_saving", undo ? "Undoing screen edit…" : "Saving screen edit…",
        {{"wait", "Please wait"}}, false, {}}, [](std::string, JsonValue) {});
    if (!shown.ok()) { host_.diagnostic(canonical(shown), "screen_ai_edit"); return; }
    editor.operation = operation;
    editor.generation = request;
    if (!undo) editor.edit_id = screen_ai_request_id();
    const auto config = host_.runtime_configuration_;
    auto failed = [this, request, undo] {
        host_.enqueue(ScreenAiSaveReady{request, undo, Status::failure("resource_limit", "Screen edit storage worker is unavailable")});
    };
    if (!host_.storage_work(operation, [this, request, operation, undo, path = editor.path, args = editor.arguments,
        base = editor.session.base(), original = editor.session.original(), candidate = *editor.session.candidate(),
        all = editor.session.scope() == ScreenAiEditSession::Scope::all_versions,
        has_override = editor.has_override, stale_record = editor.stale_record, edit_id = editor.edit_id,
        limits = config.limits, registry = config.registry,
        snapshots = undo ? std::vector<std::pair<ContentPath, Bytes>>() : editor.preview->dependencies]() mutable {
        ContentEditService content(*host_.files_, limits, registry);
        std::vector<ContentWriteExpectation> dependencies;
        for (const auto& [dependency, bytes] : snapshots) dependencies.push_back({dependency, &bytes});
        Status status;
        if (all) {
            status = undo ? content.undo_base(path, edit_id, *operation)
                          : content.publish_base(path, base, candidate, edit_id, std::move(dependencies), *operation);
        } else if (stale_record) {
            status = content.swap_stale_override(path, base, *stale_record, candidate, args, undo, std::move(dependencies), *operation);
        } else if (undo) {
            status = has_override ? content.replace_override(path, base, candidate, original, args, {}, *operation)
                                  : content.undo_created_override(path, base, candidate, args, *operation);
        } else {
            status = has_override ? content.replace_override(path, base, original, candidate, args, std::move(dependencies), *operation)
                                  : content.create_override(path, base, candidate, args, std::move(dependencies), *operation);
        }
        if (operation->finish_once()) host_.enqueue(ScreenAiSaveReady{request, undo, std::move(status)});
    }, failed)) failed();
}

void Application::EditorService::accept_screen_ai_save(ScreenAiSaveReady ready) {
    if (!session_ || !(session_->generation == ready.request)) return;
    auto& editor = *session_;
    editor.operation.reset();
    if (!ready.status.ok()) {
        if (host_.renderer_.screen_ai_dialog_visible()) host_.renderer_.cancel_dialog();
        host_.diagnostic(canonical(ready.status), "screen_ai_edit");
        const auto back = [this, undo = ready.undo] {
            if (!session_) return;
            if (undo) show_screen_ai_saved(); else show_screen_ai_review(true);
        };
        const auto message = ready.undo
            ? "The previous screen could not be restored. Check storage and reopen the screen before trying again."
            : "The preview could not be saved. Return to review and check storage or reopen the screen if its source changed.";
        const auto shown = host_.renderer_.show_dialog({"screen_ai_save_failed", message, {{"back", "Back"}}, true, {}},
            [back](std::string, JsonValue) { back(); });
        if (!shown.ok()) back();
        return;
    }
    const auto& origin = editor.session.target();
    editor.reload_undo = ready.undo;
    host_.event(CoreEvent{now_ms(), CoreReloadEditedScreen{origin.session_id, origin.screen_instance_id, ready.request}});
}

void Application::EditorService::accept_screen_ai_reload(RequestCompleted completion) {
    auto& editor = *session_;
    const bool undo = *editor.reload_undo;
    editor.reload_undo.reset();
    if (host_.renderer_.screen_ai_dialog_visible()) host_.renderer_.cancel_dialog();
    if (!completion.result.ok) host_.diagnostic(completion.result.error, "screen_ai_edit");
    if (!undo) {
        show_screen_ai_saved(completion.result.ok);
        return;
    }
    session_.reset();
    if (!completion.result.ok) {
        const auto shown = host_.renderer_.show_dialog({"screen_ai_reload_failed",
            "Undo was saved. Reopen this screen to display the restored version.",
            {{"done", "Done"}}, true, {}}, [](std::string, JsonValue) {});
        if (!shown.ok()) host_.diagnostic(canonical(shown), "screen_ai_edit");
    }
}

void Application::EditorService::show_screen_ai_saved(bool reloaded) {
    const auto shown = host_.renderer_.show_dialog({reloaded ? "screen_ai_saved" : "screen_ai_reload_failed",
        reloaded ? "Screen edit saved." :
        "Edit saved. Reopen this screen to display the saved version.",
        {{"done", "Done"}, {"undo", "Undo screen edit"}}, true, {}},
        [this](std::string, JsonValue reply) {
            if (!session_) return;
            if (dialog_choice(reply) == "undo") save_screen_ai_edit(true);
            else session_.reset();
        });
    if (!shown.ok()) host_.diagnostic(canonical(shown), "screen_ai_edit");
}

void Application::EditorService::synchronize(const RuntimeSnapshot& current) {
    if (session_) {
        const auto& origin = session_->session.target();
        if (current.session_id != origin.session_id || current.screen_instance_id != origin.screen_instance_id ||
            current.interface_id != origin.interface_id || current.screen_path != origin.path) {
            if (session_->operation) session_->operation->cancel();
            host_.renderer_.cancel_host_text_entry();
            session_.reset();
            if (host_.renderer_.screen_ai_dialog_visible()) host_.renderer_.cancel_dialog();
        }
    }
}

void Application::EditorService::expire() {
    if (session_ && session_->operation && session_->operation->expired() &&
        host_.renderer_.screen_ai_dialog_id() == "screen_ai_generating") {
        auto& editor = *session_;
        editor.operation->cancel();
        editor.operation.reset();
        editor.generation = {};
        editor.session.cancel_generation();
        host_.renderer_.cancel_dialog();
        show_screen_ai_failure(editor.checking_preview
            ? sc_error("preview_timeout", "Screen preview validation timed out")
            : sc_error("generation_unavailable", "Screen generation timed out"));
    }
}

void Application::EditorService::append_status(std::string& line) const {
    line+=" screen_ai_editor="+std::to_string(session_.has_value());
    line += " screen_ai_network=" + std::to_string(!host_.network_.status().ip.empty());
    if (session_)
        line += " screen_ai_stale_override=" + std::to_string(session_->stale_override);
    const auto editor_dialog = host_.renderer_.screen_ai_dialog_id();
    line += " screen_ai_dialog=";
    line += editor_dialog.empty() ? std::string_view("none") : editor_dialog;
    if (editor_dialog == "screen_ai_generating" && session_)
        line += session_->checking_preview ? " screen_ai_phase=validation" : " screen_ai_phase=provider";
}

}
