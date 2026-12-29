#pragma once

#include <smoothie_control/contracts.hpp>

namespace smoothie_control::linux_host {

// The controller page follows the latest submission, not the latest callback.
// Pause, Stop and Cancel keep independent outcomes across unrelated reads.
class PiRequestFeedback {
    using Object = JsonValue::Object;
    std::optional<RequestKey> latest_, configuration_;
    bool uncertain_ = false;
    struct Operation {
        MachineIntent::Kind kind;
        const char* field;
        std::optional<RequestKey> pending{};
        bool uncertain = false;
    };
    Operation operations_[3] = {
        {MachineIntent::Kind::job_pause, "pause_request_result"},
        {MachineIntent::Kind::stop, "stop_request_result"},
        {MachineIntent::Kind::job_cancel, "cancel_request_result"},
    };

    static Object feedback(const CoreMachineCompleted& event) {
        const auto delivery = event.delivery_state == DeliveryState::not_sent ? "not_sent" :
            event.delivery_state == DeliveryState::acknowledged ? "acknowledged" : "outcome_unknown";
        Object result{{"ok", event.result.ok}, {"delivery", delivery}};
        if (!event.result.ok) {
            result.emplace("code", event.result.error.code);
            result.emplace("message", event.result.error.message);
        }
        return result;
    }

public:
    void submitted(const MachineRequestEffect& request, Object& live) {
        // A periodic axis read or post-unlock refresh must not replace
        // the outcome of an operator request on the controller page.
        if (!request.direct_activation &&
            (request.intent.kind == MachineIntent::Kind::refresh_status ||
             (request.intent.kind == MachineIntent::Kind::query && request.intent.query_kind == "status")))
            return;
        latest_ = request.key;
        uncertain_ = false;
        live["machine_request_result"] = Object{{"ok", false}, {"delivery", "pending"},
                                                {"message", "Awaiting controller"}};
        if (request.intent.kind == MachineIntent::Kind::query && request.intent.query_kind == "machine_config") {
            configuration_ = request.key;
            live["configuration_request_result"] = live.at("machine_request_result");
        }
        for (auto& action : operations_) {
            if (request.intent.kind != action.kind) continue;
            // Another submission cannot prove the previous command failed.
            if (action.pending) action.uncertain = true;
            action.pending = request.key;
            if (action.uncertain)
                live[action.field] = Object{{"ok", false}, {"delivery", "outcome_unknown"}};
            else live[action.field] = live.at("machine_request_result");
        }
    }

    bool completed(const CoreMachineCompleted& event, Object& live) {
        const bool latest = latest_ && *latest_ == event.key;
        Operation* operation = nullptr;
        for (auto& action : operations_)
            if (action.pending && *action.pending == event.key) operation = &action;
        const bool configuration = configuration_ && *configuration_ == event.key;
        if (!latest && !operation && !configuration) return false;
        if (configuration) {
            configuration_.reset();
            live["configuration_request_result"] = feedback(event);
        }
        const bool uncertain = event.delivery_state != DeliveryState::acknowledged &&
                               event.delivery_state != DeliveryState::not_sent;
        if (latest) {
            latest_.reset();
            uncertain_ = uncertain;
            live["machine_request_result"] = feedback(event);
        }
        if (operation) {
            operation->pending.reset();
            // A locally blocked retry cannot resolve an earlier lost reply.
            if (!operation->uncertain || (event.delivery_state == DeliveryState::acknowledged && event.result.ok)) {
                operation->uncertain = uncertain;
                live[operation->field] = feedback(event);
            }
        }
        return true;
    }

    bool canceled(RequestKey key, Object& live) {
        return completed({key, Result<JsonValue>::failure(sc_error("request_retired",
            "Check the controller before retrying")), DeliveryState::outcome_unknown}, live);
    }

    bool leave_configuration(Object& live) {
        configuration_.reset();
        return live.erase("configuration_request_result") != 0;
    }

    void disconnected(Object& live) {
        leave_configuration(live);
        if (latest_) canceled(*latest_, live);
        for (auto& action : operations_) {
            if (action.pending) canceled(*action.pending, live);
            if (!action.uncertain) live.erase(action.field);
        }
        if (!uncertain_) live.erase("machine_request_result");
    }

    void reset(Object& live) {
        *this = {};
        leave_configuration(live);
        live.erase("machine_request_result");
        for (const auto& action : operations_) live.erase(action.field);
    }
};
}
