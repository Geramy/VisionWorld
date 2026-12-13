#include <VWClientCore/Things/BuildHistory.hpp>

namespace vw::client {

void BuildHistory::hear(std::uint32_t number, const Change& change) {
    if (!undoing_ || undoing_->number != number) {
        done_.push_back(change);
        if (done_.size() > kMost) {
            done_.pop_front();
        }
        return;
    }
    // One that was taken away comes back as a new thing. What was done to it before can still
    // be undone.
    const auto id = change.thing();
    for (auto& earlier : done_) {
        for (auto* side : {&earlier.before, &earlier.after}) {
            if (*side && (*side)->id == undoing_->thing) {
                (*side)->id = id;
            }
        }
    }
    undoing_.reset();
}

void BuildHistory::undo_newest(std::uint32_t number) {
    undoing_ = Undoing{.number = number, .thing = newest()->thing()};
    forget_newest();
}

BuildHistory::Change BuildHistory::opposite(const Change& change) {
    Change opposite{.before = change.after, .after = change.before, .city = change.city};
    if (!opposite.before) {
        opposite.after->id = {};
    }
    return opposite;
}

}  // namespace vw::client
