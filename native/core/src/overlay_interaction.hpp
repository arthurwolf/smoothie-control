#pragma once
#include "internal.hpp"

namespace smoothie_control::detail {

// A press belongs to one contact and one hit region until release or cancellation.
struct OverlayInput {
    std::optional<I32> pointer;
    int pressed = -1;
    int focus = 0;

    void cancel() {
        pointer.reset();
        pressed = -1;
    }

    struct Transition {
        int action = -1;
        bool moved = false;
        bool back = false;
    };

    Transition handle(const InputEvent& event, int hit, int count) {
        using K = InputEvent::Kind;
        switch (event.kind) {
        case K::pointer_down:
            if (!pointer && hit >= 0) {
                pressed = hit;
                pointer = event.id;
            }
            break;
        case K::pointer_cancel:
            if (pointer == event.id) cancel();
            break;
        case K::pointer_up:
            if (pointer == event.id) {
                const int selected = pressed == hit ? hit : -1;
                cancel();
                return {selected, false, false};
            }
            break;
        case K::focus_next:
        case K::focus_previous:
        case K::focus_move:
            if (count > 0) focus = (focus + (event.kind == K::focus_previous ? count - 1 : 1)) % count;
            return {-1, true, false};
        case K::back:
            cancel();
            return {-1, false, true};
        case K::key:
            if (!event.pressed || (event.key != "Enter" && event.key != " ")) break;
            [[fallthrough]];
        case K::activate:
            if (!event.repeat) return {focus, false, false};
            break;
        default: break;
        }
        return {};
    }
};

// Both the unlock acknowledgement and a newer Idle sample must arrive.
// Either can arrive first. A changed context invalidates both.
class HomeAfterUnlock {
    enum class Phase { inactive, confirming, awaiting_reply, acknowledged };
    Phase phase_ = Phase::inactive;
    std::uint64_t deadline_ = 0, since_ = 0;
    bool idle_ = false;
public:
    void cancel() { *this = {}; }
    bool confirming() const { return phase_ == Phase::confirming; }
    bool waiting() const { return phase_ == Phase::awaiting_reply || phase_ == Phase::acknowledged; }

    bool confirm(std::uint64_t now) {
        if (confirming() && now <= deadline_) return true;
        phase_ = Phase::confirming;
        deadline_ = now + 8000;
        return false;
    }

    void submitted(std::uint64_t now, std::uint64_t timestamp) {
        phase_ = Phase::awaiting_reply;
        deadline_ = now + 30000;
        since_ = timestamp;
        idle_ = false;
    }

    void reply(bool acknowledged, std::uint64_t now) {
        if (phase_ == Phase::awaiting_reply && acknowledged && now <= deadline_)
            phase_ = Phase::acknowledged;
        else cancel();
    }

    bool observe(bool connected, const MachineSnapshot& snapshot, std::uint64_t now) {
        if (!connected || now > deadline_ || (idle_ && snapshot.machine_state != "Idle")) cancel();
        if (!waiting() || snapshot.machine_state != "Idle" || snapshot.timestamp <= since_) return false;
        idle_ = true;
        return true;
    }

    bool take_ready(bool connected, bool idle, std::uint64_t now) {
        if (!connected || !idle || phase_ != Phase::acknowledged || !idle_ || now > deadline_) return false;
        cancel();
        return true;
    }
};

struct AlarmInteraction {
    OverlayInput input;
    bool active = false;
    bool confirming = false;
    std::uint64_t confirm_until = 0;
    std::string reason, state;
    std::vector<std::pair<std::string,std::string>> identity;
    HomeAfterUnlock home;

    void cancel_confirmation() {
        confirming = false;
        home.cancel();
        input.cancel();
    }
};

struct HomeInteraction {
    OverlayInput input;
    std::vector<std::pair<std::string,std::string>> axes;
    bool select = false;

    void open() { input = {}; select = true; }
    void close() { input.cancel(); select = false; }
 std::vector<Rect> draw(RenderFrame& frame) const {
  const double w=frame.viewport.width,h=frame.viewport.height,side=std::min(w,h)*0.7071067811865476;
  const double pw=(frame.viewport.shape==Viewport::Shape::round?side:w)*0.9,ph=(frame.viewport.shape==Viewport::Shape::round?side:h)*0.9;
  const Rect full{0,0,w,h},panel{(w-pw)/2,(h-ph)/2,pw,ph};
  auto add=[&](std::string id,PrimitiveKind kind,Rect bounds,std::string text,std::string color){RenderNode n;n.id=std::move(id);n.kind=kind;n.bounds=bounds;n.clip=full;n.text=std::move(text);n.style.background=std::move(color);n.style.foreground="#ffffff";frame.nodes.push_back(std::move(n));};
  add("~home.backdrop",PrimitiveKind::container,full,"","#1b2028");add("~home.panel",PrimitiveKind::container,panel,"","#303942");
  const double pad=std::min(12.0,ph/16),header=ph*0.25;add("~home.title",PrimitiveKind::text,{panel.x+pad,panel.y+pad,pw-2*pad,header-pad},axes.empty()?"No configured axes. Cancel to return.":"Select one axis to home. Check its travel is clear.","#303942");
  const std::size_t count=axes.size()+1,rows=(count+1)/2;const double bw=(pw-3*pad)/2,bh=std::max(0.0,(ph-header-(rows+1)*pad)/rows);std::vector<Rect> result;
  for(std::size_t i=0;i<count;++i){Rect r{panel.x+pad+(i%2)*(bw+pad),panel.y+header+pad+(i/2)*(bh+pad),bw,bh};result.push_back(r);add(i==axes.size()?"~home.cancel":"~home.axis."+axes[i].first,PrimitiveKind::button,r,i==axes.size()?"Cancel":"Home "+axes[i].first,"#52677a");frame.nodes.back().interaction.focused=int(i)==input.focus;}
  frame.dirty_regions.clear();frame.dirty_regions.push_back(full);return result;
 }
};
} // namespace smoothie_control::detail
