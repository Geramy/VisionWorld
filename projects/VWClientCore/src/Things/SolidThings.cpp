#include <VWClientCore/Things/SolidThings.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <algorithm>
#include <utility>

namespace vw::client {
namespace {

[[nodiscard]] physics::Catalogue catalogue() {
    physics::Catalogue all;
    loose::PlacedShapes::add_to(all);
    return all;
}

[[nodiscard]] bool is_same(const wire::WorldPosition& a, const wire::WorldPosition& b) {
    const auto& at = a.local();
    const auto& to = b.local();
    return a.sector_x() == b.sector_x() && a.sector_z() == b.sector_z() && at.x() == to.x() &&
           at.y() == to.y() && at.z() == to.z();
}

[[nodiscard]] std::vector<ThingId> hidden_in(const std::vector<things::Thing>& things,
                                             const std::vector<ThingId>& hidden) {
    std::vector<ThingId> here;
    for (const auto id : hidden) {
        if (std::ranges::binary_search(things, id, {}, &things::Thing::id)) {
            here.push_back(id);
        }
    }
    return here;
}

}  // namespace

SolidThings::SolidThings()
    : world_(std::make_unique<physics::WorldState>(catalogue(), physics::Settings{})),
      in_the_way_(*world_) {}

void SolidThings::follow(const ThingsMoment& things, const wire::WorldPosition& origin) {
    if (!is_same(origin, origin_)) {
        origin_ = origin;
        std::ranges::for_each(squares_, [this](auto& one) { clear(one.second); });
        squares_.clear();
    }
    std::erase_if(squares_, [&](auto& one) {
        const bool is_gone = !things.squares.contains(one.first);
        if (is_gone) {
            clear(one.second);
        }
        return is_gone;
    });
    left_ = kMostInAFrame;
    hulls_before_ = shapes_.hulls();
    is_complete_ = true;
    for (const auto& [key, newest] : things.squares) {
        auto& square = squares_[key];
        auto hidden = hidden_in(*newest, things.hidden);
        if (square.things != newest || square.hidden != hidden) {
            square.things = newest;
            square.hidden = std::move(hidden);
            clean(square);
            square.is_complete = false;
        }
        square.is_complete = square.is_complete || fill(key, square);
        is_complete_ = is_complete_ && square.is_complete;
    }
}

void SolidThings::clear(Square& square) {
    for (const auto& [id, solid] : square.solid) {
        remove(solid);
    }
    square.solid.clear();
}

void SolidThings::clean(Square& square) {
    std::erase_if(square.solid, [&](const auto& one) {
        const auto& [id, solid] = one;
        const auto now = std::ranges::lower_bound(*square.things, id, {}, &things::Thing::id);
        if (now != square.things->end() && *now == solid.thing &&
            !std::ranges::binary_search(square.hidden, id)) {
            return false;
        }
        remove(solid);
        return true;
    });
}

bool SolidThings::fill(const things::ThingSquare& key, Square& square) {
    for (const auto& thing : *square.things) {
        if (square.solid.contains(thing.id) ||
            std::ranges::binary_search(square.hidden, thing.id)) {
            continue;
        }
        if (left_ == 0 || shapes_.hulls() - hulls_before_ >= kMostHullsInAFrame) {
            return false;
        }
        --left_;
        square.solid.emplace(thing.id, Solid{thing, put(key.city, thing)});
    }
    return true;
}

std::optional<physics::BodyId> SolidThings::put(const land::CityPlace& city,
                                                const things::Thing& thing) {
    const auto solid = shapes_.solid(*world_, thing.form);
    if (!solid) {
        return std::nullopt;
    }
    if (free_.empty()) {
        free_.push_back(physics::BodyId{numbers_++});
    }
    const auto turn = thing.pose.turn.rotation();
    const auto place = offset_between(origin_, things::CityFrame{city}.world(thing.pose.place));
    const physics::BodyCard card{.body = free_.back(),
                                 .kind = loose::PlacedShapes::kBuilt,
                                 .tag = static_cast<std::uint64_t>(thing.id)};
    if (world_->put(solid->at(card, ThingsInTheWay::in_physics(place),
                              {turn.x, turn.y, turn.z, turn.w})) != physics::Refusal::None) {
        return std::nullopt;
    }
    free_.pop_back();
    return card.body;
}

void SolidThings::remove(const Solid& solid) {
    if (solid.body) {
        world_->remove(*solid.body);
        free_.push_back(*solid.body);
    }
}

}  // namespace vw::client
