#pragma once

#include <VWShared/Avatar/AvatarLook.hpp>

#include <cstddef>
#include <utility>
#include <vector>

namespace vw::client {

/// A look that somebody is changing, with the way back.
class LookEditor {
public:
    explicit LookEditor(avatar::AvatarLook saved) : LookEditor(saved, saved) {}
    /// `look` is proposed to someone who has never chosen.
    LookEditor(avatar::AvatarLook saved, avatar::AvatarLook look)
        : saved_(std::move(saved)), first_(look), look_(std::move(look)) {}

    [[nodiscard]] const avatar::AvatarLook& look() const { return look_; }
    [[nodiscard]] bool can_undo() const { return !steps_.empty(); }
    /// Whether there is something to save.
    [[nodiscard]] bool is_changed() const { return look_ != saved_; }

    /// `goes_on` is for something that is dragged: all of it becomes one step to undo.
    void change(avatar::AvatarLook next, bool goes_on = false);
    void undo();
    /// The same person as they came with the app.
    void reset();
    /// Back to how it was before the first change, or since the last save().
    void cancel() { *this = LookEditor{saved_, first_}; }
    /// Returns what is to be kept.
    const avatar::AvatarLook& save();

private:
    static constexpr std::size_t kMostSteps = 100;

    avatar::AvatarLook saved_;
    avatar::AvatarLook first_;
    avatar::AvatarLook look_;
    /// What it was before each change, the latest last.
    std::vector<avatar::AvatarLook> steps_;
    bool is_dragging_ = false;
};

}  // namespace vw::client
