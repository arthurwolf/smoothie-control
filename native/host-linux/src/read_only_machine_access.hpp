#pragma once

#include <smoothie_control/contracts.hpp>
#include <functional>
#include "operator_control_policy.hpp"

namespace smoothie_control::linux_host {

inline bool core_observation(MachineIntent::Kind kind) {
    using Kind = MachineIntent::Kind;
    return kind == Kind::refresh_status || kind == Kind::query || kind == Kind::job_list;
}
inline constexpr std::uint64_t operator_pause_lifetime_ms = 500;

inline bool operator_activation(const MachineRequestEffect& request,
                                const std::optional<U32>& physical_screen) {
    return physical_screen && request.direct_activation &&
           request.origin.service == Origin::Service::core &&
           request.key.session_id != 0 && request.origin.session_id == request.key.session_id &&
           request.origin.screen_instance_id == physical_screen &&
           request.origin.node_id && !request.origin.node_id->empty();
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
        if (!approved_pause_intent(intent) || key.session_id == 0 || key.session_id != grant().session_id ||
            key.request_id <= last_issued_ || origin.session_id != grant().session_id ||
            origin.service != Origin::Service::core || !origin.screen_instance_id ||
            !origin.node_id || origin.node_id->empty() || origin.plugin_id ||
            lifetime_ms == 0 || lifetime_ms > operator_pause_lifetime_ms)
            return std::nullopt;
        if (operator_grant_ && operator_grant_->expires_at > now) return std::nullopt;
        last_issued_ = key.request_id;
        operator_grant_ = OperatorGrant{key, {key.session_id, "linux-pause-" + std::to_string(key.request_id)},
                            *origin.screen_instance_id, *origin.node_id, now + lifetime_ms, std::move(current)};
        return operator_grant_->reference;
    }

    std::optional<HostGrantRef> issue_selection(RequestKey key, const Origin& origin,
                                               const std::string& path, std::uint64_t now,
                                               std::function<bool()> current) {
        if (key.session_id == 0 || key.session_id != grant().session_id ||
            key.request_id <= last_issued_ || origin.session_id != grant().session_id ||
            origin.service != Origin::Service::core || !origin.screen_instance_id ||
            !origin.node_id || origin.node_id->empty() || origin.plugin_id || path.empty() ||
            !current || !current() || (operator_grant_ && operator_grant_->expires_at > now))
            return std::nullopt;
        last_issued_ = key.request_id;
        operator_grant_ = OperatorGrant{key, {key.session_id, "linux-select-" + std::to_string(key.request_id)},
                            *origin.screen_instance_id, *origin.node_id, now + operator_pause_lifetime_ms,
                            std::move(current), path};
        return operator_grant_->reference;
    }

    void revoke(RequestKey key) {
        if (operator_grant_ && operator_grant_->key == key) operator_grant_.reset();
    }

    void revoke_all() { operator_grant_.reset(); }

    Result<AuthorizationDecision> authorize(const HostGrantRef& reference, const Origin& origin,
                                            const MachineIntent& intent, std::uint64_t now) override {
        if (operator_grant_ && reference.session_id == operator_grant_->reference.session_id &&
            reference.token == operator_grant_->reference.token &&
            origin.session_id == reference.session_id && origin.service == Origin::Service::core &&
            origin.screen_instance_id == operator_grant_->screen && origin.node_id == operator_grant_->node &&
            !origin.plugin_id &&
            (operator_grant_->selection_path ? intent.kind == MachineIntent::Kind::job_select &&
                intent.path == *operator_grant_->selection_path : approved_pause_intent(intent)) &&
            (!operator_grant_->current || operator_grant_->current()))
            return Result<AuthorizationDecision>::success({true, {}, operator_grant_->expires_at});
        return observations_.authorize(reference, origin, intent, now);
    }

private:
    struct OperatorGrant {
        RequestKey key;
        HostGrantRef reference;
        U32 screen;
        std::string node;
        std::uint64_t expires_at;
        std::function<bool()> current;
        std::optional<std::string> selection_path = std::nullopt;
    };
    ReadOnlyMachineAccess observations_;
    U32 last_issued_ = 0;
    std::optional<OperatorGrant> operator_grant_;
};

} // namespace smoothie_control::linux_host
