#include <VWClientCore/Scene/ThingBlock.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace vw::client {
namespace {

using avatar::Vector3;

constexpr float kHidden = -std::numeric_limits<float>::infinity();

/// As it stands in its cell.
SceneInstance as_instance(const SceneThing& thing) {
    return {thing.place, thing.record, thing.turn, thing.size, thing.color};
}

}  // namespace

bool ThingBlock::holds(std::span<const SceneThing> things) const {
    if (things.size() != count_) {
        return false;
    }
    for (std::size_t i = 0; i < count_; ++i) {
        const auto& thing = things[i];
        if (models_[i] != thing.model || !(instances_[i] == as_instance(thing))) {
            return false;
        }
    }
    return true;
}

void ThingBlock::empty() {
    count_ = 0;
    ++owner_;
}

void ThingBlock::fill(std::span<const SceneThing> things, const SceneModels& models,
                      std::uint32_t number) {
    filled_ = number;
    count_ = std::min(things.size(), kThings);
    reach_.fill(kHidden);
    for (std::size_t i = 0; i < count_; ++i) {
        const auto& thing = things[i];
        const auto& model = models.at(thing.model);
        const auto sides = model.high - model.low;
        const auto middle = (model.high + model.low) * 0.5F;
        const auto& size = thing.size;
        const Vector3 box{sides.x * size.x, sides.y * size.y, sides.z * size.z};
        const auto at = thing.place + thing.turn.turn(
                                          {middle.x * size.x, middle.y * size.y, middle.z * size.z});
        x_[i] = at.x;
        y_[i] = at.y;
        z_[i] = at.z;
        radius_[i] = std::hypot(box.x, box.y, box.z) / 2.0F;
        reach_[i] = radius_[i];
        longest_side_[i] = std::max({box.x, box.y, box.z});
        scale_[i] = std::max({size.x, size.y, size.z});
        models_[i] = thing.model;
        instances_[i] = as_instance(thing);
    }
    choice_.forget();
    fit_around_all();
    place_all();
}

void ThingBlock::stand_at(const SceneStand& cell) {
    if (cell.place == cell_.place && cell.turn == cell_.turn) {
        return;
    }
    cell_ = cell;
    place_all();
}

void ThingBlock::place_all() {
    ++stood_;
    const bool is_turned = !(cell_.turn == avatar::Rotation{});
    for (std::size_t i = 0; i < count_; ++i) {
        auto& placed = placed_[i];
        placed = instances_[i];
        placed.place = is_turned ? cell_.place_of(placed.place) : placed.place + cell_.place;
        if (is_turned) {
            placed.turn = cell_.turn * placed.turn;
        }
    }
}

void ThingBlock::fit_around_all() {
    constexpr auto kFar = std::numeric_limits<float>::max();
    Vector3 low{kFar, kFar, kFar};
    Vector3 high{-kFar, -kFar, -kFar};
    for (std::size_t i = 0; i < count_; ++i) {
        low = {std::min(low.x, x_[i]), std::min(low.y, y_[i]), std::min(low.z, z_[i])};
        high = {std::max(high.x, x_[i]), std::max(high.y, y_[i]), std::max(high.z, z_[i])};
    }
    middle_ = (low + high) * 0.5F;
    whole_ = 0.0F;
    for (std::size_t i = 0; i < count_; ++i) {
        const auto metres = std::hypot(x_[i] - middle_.x, y_[i] - middle_.y, z_[i] - middle_.z);
        whole_ = std::max(whole_, metres + radius_[i]);
    }
}

void ThingBlock::hide(std::size_t place, bool is_hidden, std::uint32_t number) {
    if (is_hidden != this->is_hidden(place)) {
        reach_[place] = is_hidden ? kHidden : radius_[place];
        filled_ = number;
        choice_.expire();
    }
}

void ThingBlock::mark_seen(const CellSight& sight, Marks& seen) const {
    const auto look = sight;
    for (std::size_t i = 0; i < kThings; ++i) {
        seen[i] = look.depth(x_[i], y_[i], z_[i]) + radius_[i] >= 0.0F ? 1 : 0;
    }
}

const ThingChoice& ThingBlock::choice(const CellSight& sight, const SceneModels& models) {
    const ThingChoice::Viewer viewer{sight.viewer, sight.pixels};
    if (choice_.is_good(viewer)) {
        return choice_;
    }
    choice_.begin(viewer);
    for (std::size_t i = 0; i < count_; ++i) {
        if (!is_hidden(i)) {
            const auto metres = std::hypot(x_[i] - viewer.place.x, y_[i] - viewer.place.y, z_[i] - viewer.place.z);
            choice_.take(static_cast<std::uint8_t>(i),
                         {models_[i], metres, radius_[i], longest_side_[i], scale_[i]}, models);
        }
    }
    choice_.finish();
    return choice_;
}

bool ThingBlock::is_near(const CellSight& sight, float metres) const {
    const auto way = middle_ - sight.viewer;
    const auto furthest = whole_ + metres;
    return way.x * way.x + way.y * way.y + way.z * way.z <= furthest * furthest;
}

}  // namespace vw::client
