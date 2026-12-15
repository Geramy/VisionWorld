#include <VWServer/Interest/InterestGrid.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace vw::server {

InterestGrid::InterestGrid(float view_distance_metres) : rings_(rings_for(view_distance_metres)) {}

std::int64_t InterestGrid::rings_for(float metres) {
    return static_cast<std::int64_t>(std::ceil(metres / static_cast<float>(InterestCell::kSizeMetres)));
}

void InterestGrid::rebuild(const SessionTable& sessions) {
    arrivals_.clear();
    for (auto& placed : placed_) {
        placed.is_new = false;
        placed.has_jumped = false;
    }
    sessions.each_avatar([&](const PlayerSession& session) {
        if (session.slot() >= placed_.size()) {
            placed_.resize(session.slot() + 1);
        }
        auto& placed = placed_[session.slot()];
        const auto cell = InterestCell::containing(session.avatar().position());
        if (placed.player != session.player() || placed.cell != cell) {
            const auto has_jumped = placed.player != session.player() || placed.cell.rings_to(cell) > 1;
            placed = {session.player(), cell, &session, true, has_jumped};
            arrivals_.push_back(&session);
        }
    });
    // Whoever only left makes them fewer.
    if (!arrivals_.empty() || sessions.avatar_count() != members_.size()) {
        sort(sessions);
    }
}

void InterestGrid::sort(const SessionTable& sessions) {
    for (auto& placed : placed_) {
        placed.session = nullptr;
    }
    members_.clear();
    members_.reserve(sessions.avatar_count());
    sessions.each_avatar([&](const PlayerSession& session) {
        placed_[session.slot()].session = &session;
        members_.push_back(&session);
    });
    std::ranges::stable_sort(members_, {}, [this](const auto* session) { return cell_of(*session); });
    groups_.clear();
    for (const auto& member : members_) {
        if (groups_.empty() || groups_.back().cell != cell_of(*member)) {
            groups_.push_back({cell_of(*member), {&member, 0}});
        }
        auto& group = groups_.back();
        group.members = {group.members.data(), group.members.size() + 1};
    }
    for (auto& group : groups_) {
        visit_around(group.cell, rings_, [&](const Group& other) { group.count_around += other.members.size(); });
    }
}

std::vector<const PlayerSession*> InterestGrid::around(const InterestCell& centre,
                                                       std::size_t enough) const {
    std::vector<std::pair<std::int64_t, const Group*>> near;
    visit_around(centre, rings_, [&](const Group& group) { near.emplace_back(group.cell.rings_to(centre), &group); });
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

std::vector<const PlayerSession*> InterestGrid::within(const InterestCell& centre, std::int64_t rings) const {
    std::vector<const PlayerSession*> found;
    visit_around(centre, rings, [&](const Group& group) {
        found.insert(found.end(), group.members.begin(), group.members.end());
    });
    return found;
}

}  // namespace vw::server
