#include <VWServer/Presence/PresenceView.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>

namespace vw::server {
namespace {

constexpr PlayerId kNobody{};

bool is_within(const PlayerSession& a, const PlayerSession& b, float metres) {
    return length(offset_between(a.avatar().position(), b.avatar().position())) <= metres;
}

}  // namespace

std::vector<PresenceView::Change> PresenceView::update(
    const PlayerSession& viewer, std::span<const PlayerSession* const> around,
    std::span<const PlayerSession* const> by_slot, std::size_t limit) {
    if (owner_ != viewer.player()) {
        owner_ = viewer.player();
        known_.clear();
        known_look_ = 0;
    }
    known_.resize(std::max(known_.size(), by_slot.size()), kNobody);
    std::vector<Change> changes;
    forget_the_gone(viewer, by_slot, limit, changes);
    const auto looks = new_looks(by_slot);
    meet_the_near(viewer, around, limit, changes);
    changes.insert(changes.end(), looks.begin(), looks.end());
    return changes;
}

void PresenceView::forget_the_gone(const PlayerSession& viewer,
                                   std::span<const PlayerSession* const> by_slot,
                                   std::size_t limit, std::vector<Change>& changes) {
    for (std::size_t slot = 0; slot < known_.size() && changes.size() < limit; ++slot) {
        if (known_[slot] == kNobody) {
            continue;
        }
        const auto* there = slot < by_slot.size() ? by_slot[slot] : nullptr;
        if (there == nullptr || there->player() != known_[slot] ||
            !is_within(viewer, *there, view_distance_ * kForgetBeyondViews)) {
            changes.push_back({known_[slot], nullptr});
            known_[slot] = kNobody;
        }
    }
}

std::vector<PresenceView::Change> PresenceView::new_looks(
    std::span<const PlayerSession* const> by_slot) {
    std::vector<Change> changes;
    auto newest = known_look_;
    for (std::size_t slot = 0; slot < by_slot.size(); ++slot) {
        const auto* there = by_slot[slot];
        if (there != nullptr && there->player() == known_[slot] &&
            there->look_number() > known_look_) {
            changes.push_back({there->player(), there, true});
            newest = std::max(newest, there->look_number());
        }
    }
    known_look_ = newest;
    return changes;
}

void PresenceView::meet_the_near(const PlayerSession& viewer,
                                 std::span<const PlayerSession* const> around, std::size_t limit,
                                 std::vector<Change>& changes) {
    std::vector<const PlayerSession*> strangers;
    for (const auto* other : around) {
        // A slot still taken by someone who left has to wait for the news of that.
        if (other->player() != viewer.player() && known_[other->slot()] == kNobody &&
            is_within(viewer, *other, view_distance_)) {
            strangers.push_back(other);
        }
    }
    const auto count = std::min(limit - changes.size(), strangers.size());
    const auto end = strangers.begin() + static_cast<std::ptrdiff_t>(count);
    // Whoever keeps coming and going cannot hold up the news of those who stay.
    std::ranges::partial_sort(strangers, end, {}, &PlayerSession::player);
    std::for_each(strangers.begin(), end, [&](const PlayerSession* other) {
        changes.push_back({other->player(), other});
        known_[other->slot()] = other->player();
        known_look_ = std::max(known_look_, other->look_number());
    });
}

}  // namespace vw::server
