#include <VWServer/Interest/InterestGrid.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace vw::server {

InterestGrid::InterestGrid(float view_distance_metres)
    : rings_(static_cast<std::int64_t>(std::ceil(
          view_distance_metres / static_cast<float>(InterestCell::kSizeMetres)))) {}

void InterestGrid::rebuild(const SessionTable& sessions) {
    std::vector<std::pair<InterestCell, const PlayerSession*>> placed;
    placed.reserve(sessions.size());
    for (const auto& [peer, session] : sessions) {
        placed.emplace_back(InterestCell::containing(session.avatar().position()), &session);
    }
    std::ranges::stable_sort(placed, {}, &std::pair<InterestCell, const PlayerSession*>::first);

    members_.clear();
    members_.reserve(placed.size());
    groups_.clear();
    for (const auto& [cell, session] : placed) {
        members_.push_back(session);
        if (groups_.empty() || groups_.back().cell != cell) {
            groups_.push_back({cell, {&members_.back(), 0}});
        }
        auto& group = groups_.back();
        group.members = {group.members.data(), group.members.size() + 1};
    }
}

std::vector<const PlayerSession*> InterestGrid::around(const InterestCell& centre,
                                                       std::size_t enough) const {
    std::vector<std::pair<std::int64_t, const Group*>> near;
    for_each_around(
        centre, rings_, groups_.end(),
        [&](const InterestCell& cell) {
            return std::ranges::lower_bound(groups_, cell, {}, &Group::cell);
        },
        [](const auto& group) { return group->cell; },
        [&](const Group& group) { near.emplace_back(group.cell.rings_to(centre), &group); });
    std::ranges::stable_sort(near, {}, &std::pair<std::int64_t, const Group*>::first);

    std::vector<const PlayerSession*> found;
    auto last_ring = std::int64_t{0};
    for (const auto& [ring, group] : near) {
        if (ring != last_ring && found.size() >= enough) {
            break;
        }
        last_ring = ring;
        found.insert(found.end(), group->members.begin(), group->members.end());
    }
    return found;
}

}  // namespace vw::server
