#pragma once

#include <smoothie_control/contracts.hpp>
#include <chrono>
#include <functional>
#include "operator_control_policy.hpp"

namespace smoothie_control::linux_host {

inline bool core_observation(MachineIntent::Kind kind) {
    using Kind = MachineIntent::Kind;
    return kind == Kind::refresh_status || kind == Kind::query || kind == Kind::job_list;
}
inline constexpr std::uint64_t operator_pause_lifetime_ms = 500;

inline std::chrono::milliseconds remaining_operator_time(
    std::chrono::steady_clock::time_point activation, std::chrono::steady_clock::time_point now) {
    using namespace std::chrono;
    constexpr milliseconds lifetime(operator_pause_lifetime_ms);
    if (activation <= steady_clock::time_point{} || now < activation || now - activation >= lifetime)
        return milliseconds::zero();
    // Round the remaining time down. Rounding elapsed time down extends a grant.
    return duration_cast<milliseconds>(lifetime - (now - activation));
}

inline bool core_control_origin(const Origin& origin) {
    return origin.session_id != 0 &&
           origin.service == Origin::Service::core && !origin.plugin_id &&
           origin.screen_instance_id.value_or(0) != 0 && origin.node_id && !origin.node_id->empty();
}

inline bool operator_activation(const MachineRequestEffect& request,
                                const std::optional<U32>& physical_screen) {
    return request.direct_activation && core_control_origin(request.origin) &&
           request.origin.session_id == request.key.session_id &&
           request.origin.screen_instance_id == physical_screen;
}

// Grants are assigned inside the host. Content can request an operation but
// cannot supply a grant or identify itself as the platform.
class ReadOnlyMachineAccess final : public AuthorizationPort {
public:
    explicit ReadOnlyMachineAccess(U32 session_id) : grant_{session_id, "linux-read-only"} {}

    const HostGrantRef& grant() const { return grant_; }

    Result<AuthorizationDecision> authorize(const HostGrantRef& grant, const Origin& origin,
                                            const MachineIntent& intent, std::uint64_t) override {
        AuthorizationDecision decision;
        if (grant_.session_id == 0 || grant.session_id != grant_.session_id ||
            origin.session_id != grant_.session_id || grant.token != grant_.token)
            return Result<AuthorizationDecision>::success(decision);

        using Kind = MachineIntent::Kind;
        switch (intent.kind) {
        case Kind::connect:
        case Kind::disconnect:
            decision.allowed = origin.service == Origin::Service::platform;
            break;
        default:
            decision.allowed = core_observation(intent.kind) &&
                               (origin.service == Origin::Service::platform ||
                                origin.service == Origin::Service::core);
            break;
        }
        return Result<AuthorizationDecision>::success(decision);
    }

private:
    HostGrantRef grant_;
};

class MachineSessionAccess final : public AuthorizationPort {
public:
    explicit MachineSessionAccess(U32 session_id) : observations_(session_id) {}

    const HostGrantRef& grant() const { return observations_.grant(); }

    std::optional<HostGrantRef> issue_pause(RequestKey key, const Origin& origin,
                                          const MachineIntent& intent, std::uint64_t now,
                                          std::uint64_t lifetime_ms = operator_pause_lifetime_ms,
                                          std::function<bool()> current = {}) {
        if (!approved_pause_intent(intent) || !valid_operator_origin(key, origin) ||
            !valid_window(now, lifetime_ms))
            return std::nullopt;
        if (operator_grant_ && operator_grant_->expires_at > now) return std::nullopt;
        last_issued_ = key.request_id;
        operator_grant_ = OperatorGrant{key, {key.session_id, "linux-pause-" + std::to_string(key.request_id)},
                            *origin.screen_instance_id, *origin.node_id, now, now + lifetime_ms, std::move(current)};
        return operator_grant_->reference;
    }

    std::optional<HostGrantRef> issue_selection(RequestKey key, const Origin& origin,
                                               const std::string& path, std::uint64_t now,
                                               std::function<bool()> current) {
        if (!valid_operator_origin(key, origin) || path.empty() ||
            !valid_window(now, operator_pause_lifetime_ms) || !current || !current() || (operator_grant_ && operator_grant_->expires_at > now))
            return std::nullopt;
        last_issued_ = key.request_id;
        operator_grant_ = OperatorGrant{key, {key.session_id, "linux-select-" + std::to_string(key.request_id)},
                            *origin.screen_instance_id, *origin.node_id, now, now + operator_pause_lifetime_ms,
                            std::move(current), path, MachineIntent::Kind::job_select};
        return operator_grant_->reference;
    }

    std::optional<HostGrantRef> issue_cancel(RequestKey key, const Origin& origin,
                                           const MachineIntent& intent, std::uint64_t now,
                                           std::uint64_t lifetime_ms, std::function<bool()> current) {
        if (!approved_cancel_intent(intent) || !valid_operator_origin(key, origin) ||
            !valid_window(now, lifetime_ms) || !current || !current() ||
            (operator_grant_ && operator_grant_->expires_at > now)) return std::nullopt;
        last_issued_ = key.request_id;
        operator_grant_ = OperatorGrant{key, {key.session_id, "linux-cancel-" + std::to_string(key.request_id)},
            *origin.screen_instance_id, *origin.node_id, now, now + lifetime_ms, std::move(current),
            intent.path, MachineIntent::Kind::job_cancel};
        return operator_grant_->reference;
    }

    std::optional<HostGrantRef> issue_stop(RequestKey key, const Origin& origin,
                                         const MachineIntent& intent, std::uint64_t now,
                                         std::uint64_t lifetime_ms = operator_pause_lifetime_ms,
                                         std::function<bool()> current = {}) {
        if (!approved_stop_intent(intent) || !valid_operator_origin(key, origin) ||
            !valid_window(now, lifetime_ms))
            return std::nullopt;
        // A stop supersedes a still-live ordinary operator grant.
        last_issued_ = key.request_id;
        operator_grant_ = OperatorGrant{key, {key.session_id, "linux-stop-" + std::to_string(key.request_id)},
            *origin.screen_instance_id, *origin.node_id, now, now + lifetime_ms, std::move(current),
            std::nullopt, MachineIntent::Kind::stop};
        return operator_grant_->reference;
    }

    void revoke(RequestKey key) {
        if (operator_grant_ && operator_grant_->key == key) operator_grant_.reset();
    }

    void revoke_all() { operator_grant_.reset(); }

    Result<AuthorizationDecision> authorize(const HostGrantRef& reference, const Origin& origin,
                                            const MachineIntent& intent, std::uint64_t now) override {
        if (operator_grant_ && now >= operator_grant_->issued_at && now < operator_grant_->expires_at &&
            reference.session_id == operator_grant_->reference.session_id &&
            reference.token == operator_grant_->reference.token &&
            origin.session_id == reference.session_id && origin.service == Origin::Service::core &&
            origin.screen_instance_id == operator_grant_->screen && origin.node_id == operator_grant_->node &&
            !origin.plugin_id &&
            intent.kind == operator_grant_->kind &&
            (operator_grant_->reviewed_path ?
                operator_parameters_match(intent, *operator_grant_->reviewed_path) :
                (approved_pause_intent(intent) || approved_stop_intent(intent))) &&
            (!operator_grant_->current || operator_grant_->current()))
            return Result<AuthorizationDecision>::success({true, {}, operator_grant_->expires_at});
        return observations_.authorize(reference, origin, intent, now);
    }

private:
    bool valid_operator_origin(RequestKey key, const Origin& origin) const {
        return key.session_id == grant().session_id && key.request_id > last_issued_ &&
            origin.session_id == key.session_id && core_control_origin(origin);
    }

    static bool valid_window(std::uint64_t now, std::uint64_t lifetime_ms) {
        // Match the portable service's exact integer timestamp range.
        return lifetime_ms > 0 && lifetime_ms <= operator_pause_lifetime_ms &&
            now <= 9007199254740991ULL - lifetime_ms;
    }
    struct OperatorGrant {
        RequestKey key;
        HostGrantRef reference;
        U32 screen;
        std::string node;
        std::uint64_t issued_at;
        std::uint64_t expires_at;
        std::function<bool()> current;
        std::optional<std::string> reviewed_path = std::nullopt;
        MachineIntent::Kind kind = MachineIntent::Kind::job_pause;
    };
    ReadOnlyMachineAccess observations_;
    U32 last_issued_ = 0;
    std::optional<OperatorGrant> operator_grant_;
};

} // namespace smoothie_control::linux_host
