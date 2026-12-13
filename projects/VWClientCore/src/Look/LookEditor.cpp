#include <VWClientCore/Look/LookEditor.hpp>

#include <utility>

namespace vw::client {

void LookEditor::change(avatar::AvatarLook next, bool goes_on) {
    if (next == look_) {
        is_dragging_ = is_dragging_ && goes_on;
        return;
    }
    if (!goes_on || !is_dragging_) {
        steps_.push_back(look_);
        if (steps_.size() > kMostSteps) {
            steps_.erase(steps_.begin());
        }
    }
    is_dragging_ = goes_on;
    look_ = std::move(next);
}

void LookEditor::undo() {
    if (can_undo()) {
        look_ = std::move(steps_.back());
        steps_.pop_back();
    }
    is_dragging_ = false;
}

void LookEditor::reset() {
    avatar::AvatarLook plain;
    plain.set_person(look_.person());
    change(std::move(plain));
}

const avatar::AvatarLook& LookEditor::save() {
    saved_ = first_ = look_;
    is_dragging_ = false;
    return saved_;
}

}  // namespace vw::client
