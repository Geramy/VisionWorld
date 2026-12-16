#include <VWClientCore/Things/SolidThings.hpp>

#include <VWClientCore/World/FrameTurn.hpp>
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

void SolidThings::follow(const ThingsMoment& things, const Scene& scene) {
    in_the_way_.see_from(scene);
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
    const auto mesh_rev = shapes_.meshes() ? shapes_.meshes()->revision() : 0U;
    const bool meshes_arrived = mesh_rev != last_mesh_revision_;
    last_mesh_revision_ = mesh_rev;
    const auto mask_rev = anims_ != nullptr ? anims_->mask_revision() : 0U;
    const bool masks_changed = mask_rev != last_mask_revision_;
    last_mask_revision_ = mask_rev;
    for (const auto& [key, newest] : things.squares) {
        auto& square = squares_[key];
        auto hidden = hidden_in(*newest, things.hidden);
        if (square.things != newest || square.hidden != hidden || meshes_arrived || masks_changed) {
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
    const auto& bank = shapes_.meshes();
    std::erase_if(square.solid, [&](const auto& one) {
        const auto& [id, solid] = one;
        const auto now = std::ranges::lower_bound(*square.things, id, {}, &things::Thing::id);
        const bool upgrade_to_mesh =
            !solid.used_mesh && solid.thing.form.model &&
            solid.thing.collision != things::CollisionShape::Box && bank &&
            bank->peek(solid.thing.form.model->file) != nullptr;
        const std::uint64_t mask = anims_ != nullptr ? anims_->disabled_parts_mask(id) : 0U;
        if (!upgrade_to_mesh && solid.disabled_parts == mask &&
            now != square.things->end() && *now == solid.thing &&
            !std::ranges::binary_search(square.hidden, id)) {
            return false;
        }
        remove(solid);
        return true;
    });
}

bool SolidThings::fill(const things::ThingSquare& key, Square& square) {
    for (const auto& thing : *square.things) {
        if (thing.hold != things::Hold::Fixed || square.solid.contains(thing.id) ||
            std::ranges::binary_search(square.hidden, thing.id)) {
            continue;
        }
        if (left_ == 0 || shapes_.hulls() - hulls_before_ >= kMostHullsInAFrame) {
            return false;
        }
        --left_;
        bool used_mesh = false;
        const std::uint64_t mask = anims_ != nullptr ? anims_->disabled_parts_mask(thing.id) : 0U;
        auto body = put(key.city, thing, used_mesh, mask);
        square.solid.emplace(thing.id, Solid{thing, body, used_mesh, mask});
    }
    return true;
}

std::optional<physics::BodyId> SolidThings::put(const land::CityPlace& city,
                                                const things::Thing& thing, bool& used_mesh,
                                                std::uint64_t disabled_parts) {
    const auto solid = shapes_.solid(*world_, thing.form, thing.collision, disabled_parts);
    if (!solid) {
        return std::nullopt;
    }
    used_mesh = world_->find_mesh(solid->kind.shape) != nullptr;
    if (free_.empty()) {
        free_.push_back(physics::BodyId{numbers_++});
    }
    const things::CityFrame frame{city};
    const auto [x, y, z, w] = thing.pose.turn.rotation();
    const auto turn = FrameTurn::of(frame.axes()) * physics::Turn{x, y, z, w};
    const physics::BodyCard card{.body = free_.back(),
                                 .kind = loose::PlacedShapes::kBuilt,
                                 .tag = static_cast<std::uint64_t>(thing.id)};
    const auto place = place_of(frame.world(thing.pose.place));
    if (world_->put(solid->at(card, place, turn.normalized())) != physics::Refusal::None) {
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
