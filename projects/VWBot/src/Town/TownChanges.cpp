#include <VWBot/Town/TownChanges.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <map>

namespace vw::bot {
namespace {

/// Two computers work out the same town up to rounding.
constexpr std::int32_t kSteps = 3;
constexpr std::int32_t kTurnSteps = 6;

bool is_near(std::int32_t a, std::int32_t b, std::int32_t most) {
    return std::abs(a - b) <= most;
}

bool is_same(const TownPiece& piece, const things::Thing& thing) {
    const auto& a = piece.form;
    const auto& b = thing.form;
    const auto& place = piece.pose.place;
    const auto& there = thing.pose.place;
    const auto& turn = piece.pose.turn;
    const auto& turned = thing.pose.turn;
    return a.shape == b.shape && a.material == b.material && a.color == b.color && a.model == b.model &&
           is_near(a.size.x, b.size.x, kSteps) && is_near(a.size.y, b.size.y, kSteps) &&
           is_near(a.size.z, b.size.z, kSteps) && is_near(place.x, there.x, kSteps) &&
           is_near(place.y, there.y, kSteps) && is_near(place.z, there.z, kSteps) &&
           is_near(turn.x, turned.x, kTurnSteps) && is_near(turn.y, turned.y, kTurnSteps) &&
           is_near(turn.z, turned.z, kTurnSteps) && is_near(turn.w, turned.w, kTurnSteps);
}

}  // namespace

TownChanges TownChanges::between(const TownPieces& planned, std::span<const things::Thing> standing) {
    std::multimap<std::int32_t, const things::Thing*> by_x;
    for (const auto& thing : standing) {
        by_x.emplace(thing.pose.place.x, &thing);
    }
    TownChanges changes;
    for (const auto& piece : planned) {
        const auto first = by_x.lower_bound(piece.pose.place.x - kSteps);
        const auto end = by_x.upper_bound(piece.pose.place.x + kSteps);
        const auto found = std::find_if(first, end, [&](const auto& entry) { return is_same(piece, *entry.second); });
        if (found == end) {
            changes.missing.push_back(piece);
        } else {
            by_x.erase(found);
            ++changes.right;
        }
    }
    for (const auto& [x, thing] : by_x) {
        changes.extra.push_back(thing->id);
    }
    return changes;
}

}  // namespace vw::bot
