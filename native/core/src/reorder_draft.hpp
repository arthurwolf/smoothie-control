#pragma once
#include "gesture_context.hpp"

namespace smoothie_control::detail {

// A session write or a Back event may replace the underlying JSON. Never retain
// references into the session while applying the edit to its original screen.
class ReorderDraft {
    double origin_;
    std::string node_;
    std::vector<std::string> ids_;
    Object labels_;
    std::size_t selected_ = 0;

    ReorderDraft(double origin, std::string node) : origin_(origin), node_(std::move(node)) {}

public:
    ReorderDraft(U32 origin, const ReorderCollection& collection)
        : ReorderDraft(double(origin), collection.node->id) {
        for (const auto& item : collection.items) {
            ids_.push_back(item.key);
            labels_[item.key] = item.text + " (from " + std::to_string(ids_.size()) + ")";
        }
    }

    static std::optional<ReorderDraft> restore(const JsonValue* saved) {
        const auto* record = saved ? object(*saved) : nullptr;
        if (!record) return {};
        const auto* origin = field(*record,"origin_id");
        const auto* order = field(*record,"ids");
        const auto* names = field(*record,"labels");
        if (!origin || !order || !names) return {};
        const auto* instance = std::get_if<double>(&origin->data);
        const auto* ids = array(*order);
        const auto* labels = object(*names);
        const auto node = string(field(*record,"node_id"));
        if (!instance || node.empty() || !labels || !ids || ids->size()<2) return {};
        ReorderDraft draft(*instance,node);
        for (const auto& value : *ids) {
            const auto* id = std::get_if<std::string>(&value.data);
            if (!id || id->empty()) return {};
            const auto* label = field(*labels,*id);
            if (!label || !std::holds_alternative<std::string>(label->data) ||
                !draft.labels_.emplace(*id,*label).second) return {};
            draft.ids_.push_back(*id);
        }
        if (!draft.select(string(field(*record,"selected")))) return {};
        return draft;
    }

    bool belongs_to(U32 instance) const { return double(instance)==origin_; }

    bool select(const std::string& id) {
        const auto found = std::find(ids_.begin(),ids_.end(),id);
        if (found==ids_.end()) return false;
        selected_ = std::size_t(found-ids_.begin());
        return true;
    }

    bool move(bool up) {
        if (up ? selected_==0 : selected_+1==ids_.size()) return false;
        const auto next = up ? selected_-1 : selected_+1;
        std::swap(ids_[selected_],ids_[next]);
        selected_ = next;
        return true;
    }

    Object state() const {
        Array ids;
        for (const auto& id : ids_) ids.emplace_back(id);
        return {{"origin_id",origin_},{"node_id",node_},{"ids",std::move(ids)},{"labels",labels_},
                {"selected",ids_[selected_]},{"selected_index",double(selected_)}};
    }

    Array rows() const {
        Array result;
        for (std::size_t i=0; i<ids_.size(); ++i) {
            GestureAction select;
            select.kind = GestureAction::Kind::reorder;
            select.reorder_operation = GestureAction::ReorderOperation::select;
            select.reorder_id = ids_[i];
            const auto text = std::to_string(i+1)+". "+(i==selected_?"● ":"")+string(field(labels_,ids_[i]));
            result.emplace_back(Object{{"key",ids_[i]},{"text",text},{"value",encode_gesture_action(select)}});
        }
        return result;
    }

    ScreenCustomization edit(const std::string& screen) const {
        ScreenCustomization value;
        value.screen_id = screen;
        value.node_id = node_;
        value.change.kind = ScreenCustomization::Kind::reorder;
        value.change.ids = ids_;
        return value;
    }
};
}
